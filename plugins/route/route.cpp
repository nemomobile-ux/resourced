/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM route plugin (API-compatible implementation).
 */

#include "route.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMetaType>
#include <QDebug>
#include <QRegularExpression>

namespace {

constexpr uint DBUSIF_INTERFACE_VERSION = 3;

constexpr uint OHM_EXT_ROUTE_TYPE_OUTPUT          = (1u << 0);
constexpr uint OHM_EXT_ROUTE_TYPE_INPUT           = (1u << 1);
constexpr uint OHM_EXT_ROUTE_TYPE_BUILTIN         = (1u << 2);
constexpr uint OHM_EXT_ROUTE_TYPE_WIRED           = (1u << 3);
constexpr uint OHM_EXT_ROUTE_TYPE_WIRELESS        = (1u << 4);
constexpr uint OHM_EXT_ROUTE_TYPE_VOICE           = (1u << 5);
constexpr uint OHM_EXT_ROUTE_TYPE_BLUETOOTH_SCO   = (1u << 6);
constexpr uint OHM_EXT_ROUTE_TYPE_BLUETOOTH_A2DP  = (1u << 7);
constexpr uint OHM_EXT_ROUTE_TYPE_HEADSET         = (1u << 8);
constexpr uint OHM_EXT_ROUTE_TYPE_HEADPHONE       = (1u << 9);
constexpr uint OHM_EXT_ROUTE_TYPE_USB             = (1u << 10);
constexpr uint OHM_EXT_ROUTE_TYPE_UNKNOWN         = (1u << 11);

constexpr uint OHM_EXT_ROUTE_TYPE_AVAILABLE       = (1u << 25);
constexpr uint OHM_EXT_ROUTE_TYPE_PREFERRED       = (1u << 26);
constexpr uint OHM_EXT_ROUTE_TYPE_ACTIVE          = (1u << 27);

}

QDBusArgument &operator<<(QDBusArgument &arg, const RouteFeature &feature)
{
    arg.beginStructure();
    arg << feature.name << feature.allowed << feature.enabled;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, RouteFeature &feature)
{
    arg.beginStructure();
    arg >> feature.name >> feature.allowed >> feature.enabled;
    arg.endStructure();
    return arg;
}

QString RoutePlugin::name() const
{
    return QStringLiteral("route");
}

uint RoutePlugin::parseTypeString(const QString& typeStr) const
{
    uint type = 0;
    const QStringList parts = typeStr.split(QRegularExpression("[|,\\s]+"), Qt::SkipEmptyParts);
    for (const QString& raw : parts) {
        const QString p = raw.trimmed().toLower();
        if (p == QLatin1String("output") || p == QLatin1String("sink")) type |= OHM_EXT_ROUTE_TYPE_OUTPUT;
        else if (p == QLatin1String("input") || p == QLatin1String("source")) type |= OHM_EXT_ROUTE_TYPE_INPUT;
        else if (p == QLatin1String("builtin")) type |= OHM_EXT_ROUTE_TYPE_BUILTIN;
        else if (p == QLatin1String("wired")) type |= OHM_EXT_ROUTE_TYPE_WIRED;
        else if (p == QLatin1String("wireless")) type |= OHM_EXT_ROUTE_TYPE_WIRELESS;
        else if (p == QLatin1String("voice")) type |= OHM_EXT_ROUTE_TYPE_VOICE;
        else if (p == QLatin1String("bluetooth_sco")) type |= OHM_EXT_ROUTE_TYPE_BLUETOOTH_SCO;
        else if (p == QLatin1String("bluetooth_a2dp")) type |= OHM_EXT_ROUTE_TYPE_BLUETOOTH_A2DP;
        else if (p == QLatin1String("headset")) type |= OHM_EXT_ROUTE_TYPE_HEADSET;
        else if (p == QLatin1String("headphone")) type |= OHM_EXT_ROUTE_TYPE_HEADPHONE;
        else if (p == QLatin1String("usb")) type |= OHM_EXT_ROUTE_TYPE_USB;
        else if (p == QLatin1String("unknown")) type |= OHM_EXT_ROUTE_TYPE_UNKNOWN;
    }
    return type;
}

void RoutePlugin::loadDefaults()
{
    m_mappings = {
        {QStringLiteral("speaker"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_BUILTIN,
         QStringLiteral("speaker"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_BUILTIN, true, true, true},
        {QStringLiteral("earpiece"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_BUILTIN | OHM_EXT_ROUTE_TYPE_VOICE,
         QStringLiteral("earpiece"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_BUILTIN | OHM_EXT_ROUTE_TYPE_VOICE, true, false, false},
        {QStringLiteral("headset"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_WIRED | OHM_EXT_ROUTE_TYPE_HEADSET,
         QStringLiteral("headset"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_WIRED | OHM_EXT_ROUTE_TYPE_HEADSET, false, false, false},
        {QStringLiteral("headphone"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_WIRED | OHM_EXT_ROUTE_TYPE_HEADPHONE,
         QStringLiteral("headphone"), OHM_EXT_ROUTE_TYPE_OUTPUT | OHM_EXT_ROUTE_TYPE_WIRED | OHM_EXT_ROUTE_TYPE_HEADPHONE, false, false, false},
        {QStringLiteral("microphone"), OHM_EXT_ROUTE_TYPE_INPUT | OHM_EXT_ROUTE_TYPE_BUILTIN,
         QStringLiteral("microphone"), OHM_EXT_ROUTE_TYPE_INPUT | OHM_EXT_ROUTE_TYPE_BUILTIN, true, true, true},
    };

    m_features = {
        {QStringLiteral("speaker"), 1, 1},
        {QStringLiteral("fmradio"), 1, 0},
        {QStringLiteral("voicecallrecord"), 1, 0},
    };
}

void RoutePlugin::loadConfig(const QString& configFile)
{
    if (configFile.isEmpty())
        return;

    QSettings settings(configFile, QSettings::IniFormat);

    const int deviceCount = settings.beginReadArray(QStringLiteral("RouteDevice"));
    if (deviceCount > 0) {
        m_mappings.clear();
        for (int i = 0; i < deviceCount; ++i) {
            settings.setArrayIndex(i);
            AudioMapping m;
            m.commonName = settings.value(QStringLiteral("name")).toString();
            m.deviceName = settings.value(QStringLiteral("device"), m.commonName).toString();
            const uint type = parseTypeString(settings.value(QStringLiteral("type")).toString());
            m.commonType = type;
            m.deviceType = type;
            m.available = settings.value(QStringLiteral("available"), false).toBool();
            m.preferred = settings.value(QStringLiteral("preferred"), false).toBool();
            m.active = settings.value(QStringLiteral("active"), false).toBool();
            if (!m.commonName.isEmpty())
                m_mappings.append(m);
        }
    }
    settings.endArray();

    const int featureCount = settings.beginReadArray(QStringLiteral("RouteFeature"));
    if (featureCount > 0) {
        m_features.clear();
        for (int i = 0; i < featureCount; ++i) {
            settings.setArrayIndex(i);
            RouteFeature f;
            f.name = settings.value(QStringLiteral("name")).toString();
            f.allowed = settings.value(QStringLiteral("allowed"), 1u).toUInt();
            f.enabled = settings.value(QStringLiteral("enabled"), 0u).toUInt();
            if (!f.name.isEmpty())
                m_features.append(f);
        }
    }
    settings.endArray();
}

void RoutePlugin::init(QObject* context)
{
    qDBusRegisterMetaType<RouteFeature>();

    loadDefaults();

    if (context) {
        const QString configFile = context->property("configFile").toString();
        loadConfig(configFile);
        if (configFile.isEmpty()) {
            loadConfig(QStringLiteral("/etc/resourced/route.conf"));
        }
    } else {
        loadConfig(QStringLiteral("/etc/resourced/route.conf"));
    }

    updateActiveRoutes();

    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.registerService(QStringLiteral("org.nemomobile.Route.Manager"))) {
        qWarning() << "route: cannot register service:" << bus.lastError().message();
    }
    if (!bus.registerObject(QStringLiteral("/org/nemomobile/Route/Manager"), this,
                            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "route: cannot register object:" << bus.lastError().message();
    } else {
        qDebug() << "route plugin initialized";
    }
}

void RoutePlugin::destroy()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.unregisterObject(QStringLiteral("/org/nemomobile/Route/Manager"));
    bus.unregisterService(QStringLiteral("org.nemomobile.Route.Manager"));
    qDebug() << "route plugin destroyed";
}

uint RoutePlugin::InterfaceVersion()
{
    return DBUSIF_INTERFACE_VERSION;
}

QVariantList RoutePlugin::GetAll()
{
    QVariantList out;
    out << m_activeSink << m_activeSinkType << m_activeSource << m_activeSourceType;

    QVariantList features;
    for (const RouteFeature& f : m_features) {
        QVariantList item;
        item << f.name << f.allowed << f.enabled;
        features << QVariant(item);
    }
    out << QVariant(features);
    return out;
}

void RoutePlugin::Enable(const QString& feature)
{
    for (RouteFeature& f : m_features) {
        if (f.name == feature) {
            if (f.allowed == 0) {
                sendErrorReply(QStringLiteral("org.nemomobile.Error.RequestDenied"),
                               QStringLiteral("Operation not allowed at this time"));
                return;
            }
            if (f.enabled != 1) {
                f.enabled = 1;
                emit AudioFeatureChanged(f.name, f.allowed, f.enabled);
            }
            return;
        }
    }
    sendErrorReply(QStringLiteral("org.nemomobile.Error.Unknown"), QStringLiteral("Unknown feature"));
}

void RoutePlugin::Disable(const QString& feature)
{
    for (RouteFeature& f : m_features) {
        if (f.name == feature) {
            if (f.enabled != 0) {
                f.enabled = 0;
                emit AudioFeatureChanged(f.name, f.allowed, f.enabled);
            }
            return;
        }
    }
    sendErrorReply(QStringLiteral("org.nemomobile.Error.Unknown"), QStringLiteral("Unknown feature"));
}

QStringList RoutePlugin::Features()
{
    QStringList out;
    for (const RouteFeature& f : m_features)
        out << f.name;
    return out;
}

QStringList RoutePlugin::FeaturesAllowed()
{
    QStringList out;
    for (const RouteFeature& f : m_features) {
        if (f.allowed)
            out << f.name;
    }
    return out;
}

QStringList RoutePlugin::FeaturesEnabled()
{
    QStringList out;
    for (const RouteFeature& f : m_features) {
        if (f.enabled)
            out << f.name;
    }
    return out;
}

QVariantList RoutePlugin::makeRouteVariant(const AudioMapping& m) const
{
    uint t = m.commonType;
    if (m.available) t |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
    if (m.preferred) t |= OHM_EXT_ROUTE_TYPE_PREFERRED;
    if (m.active)    t |= OHM_EXT_ROUTE_TYPE_ACTIVE;

    QVariantList item;
    item << m.commonName << t;
    return item;
}

QVariantList RoutePlugin::Routes()
{
    QVariantList out;
    for (const AudioMapping& m : m_mappings)
        out << QVariant(makeRouteVariant(m));
    return out;
}

QVariantList RoutePlugin::ActiveRoutes()
{
    QVariantList out;
    out << m_activeSink << m_activeSinkType << m_activeSource << m_activeSourceType;
    return out;
}

QVariantList RoutePlugin::RoutesFiltered(uint filter)
{
    QVariantList out;
    for (const AudioMapping& m : m_mappings) {
        uint t = m.commonType;
        if (m.available) t |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
        if (m.preferred) t |= OHM_EXT_ROUTE_TYPE_PREFERRED;
        if (m.active)    t |= OHM_EXT_ROUTE_TYPE_ACTIVE;
        if ((t & filter) == filter)
            out << QVariant(makeRouteVariant(m));
    }
    return out;
}

const RoutePlugin::AudioMapping* RoutePlugin::findMapping(const QString& name, uint typeMask) const
{
    for (const AudioMapping& m : m_mappings) {
        if (m.commonName == name && (m.commonType & typeMask))
            return &m;
    }
    return nullptr;
}

RoutePlugin::AudioMapping* RoutePlugin::findMapping(const QString& name, uint typeMask)
{
    for (AudioMapping& m : m_mappings) {
        if (m.commonName == name && (m.commonType & typeMask))
            return &m;
    }
    return nullptr;
}

RoutePlugin::AudioMapping* RoutePlugin::findPreferredOutput() const
{
    // Prefer explicitly preferred available output, else active, else first available.
    for (const AudioMapping& m : m_mappings) {
        if ((m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT) && m.preferred && m.available)
            return const_cast<AudioMapping*>(&m);
    }
    for (const AudioMapping& m : m_mappings) {
        if ((m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT) && m.available)
            return const_cast<AudioMapping*>(&m);
    }
    for (const AudioMapping& m : m_mappings) {
        if (m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT)
            return const_cast<AudioMapping*>(&m);
    }
    return nullptr;
}

void RoutePlugin::updateActiveRoutes()
{
    // Choose active output: preferred available, else current active if available, else first available.
    AudioMapping* chosenOut = nullptr;
    for (AudioMapping& m : m_mappings) {
        if ((m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT) && m.preferred && m.available) {
            chosenOut = &m;
            break;
        }
    }
    if (!chosenOut) {
        for (AudioMapping& m : m_mappings) {
            if ((m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT) && m.active && m.available) {
                chosenOut = &m;
                break;
            }
        }
    }
    if (!chosenOut) {
        for (AudioMapping& m : m_mappings) {
            if ((m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT) && m.available) {
                chosenOut = &m;
                break;
            }
        }
    }

    for (AudioMapping& m : m_mappings) {
        if (m.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT)
            m.active = (chosenOut == &m);
    }

    // Input: keep preferred/active available or first available.
    AudioMapping* chosenIn = nullptr;
    for (AudioMapping& m : m_mappings) {
        if ((m.commonType & OHM_EXT_ROUTE_TYPE_INPUT) && m.preferred && m.available) { chosenIn = &m; break; }
    }
    if (!chosenIn) {
        for (AudioMapping& m : m_mappings) {
            if ((m.commonType & OHM_EXT_ROUTE_TYPE_INPUT) && m.active && m.available) { chosenIn = &m; break; }
        }
    }
    if (!chosenIn) {
        for (AudioMapping& m : m_mappings) {
            if ((m.commonType & OHM_EXT_ROUTE_TYPE_INPUT) && m.available) { chosenIn = &m; break; }
        }
    }
    for (AudioMapping& m : m_mappings) {
        if (m.commonType & OHM_EXT_ROUTE_TYPE_INPUT)
            m.active = (chosenIn == &m);
    }

    if (chosenOut) {
        m_activeSink = chosenOut->commonName;
        m_activeSinkType = chosenOut->commonType;
        if (chosenOut->available) m_activeSinkType |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
        if (chosenOut->preferred) m_activeSinkType |= OHM_EXT_ROUTE_TYPE_PREFERRED;
        m_activeSinkType |= OHM_EXT_ROUTE_TYPE_ACTIVE;
    } else {
        m_activeSink = QStringLiteral("unknown");
        m_activeSinkType = OHM_EXT_ROUTE_TYPE_UNKNOWN;
    }

    if (chosenIn) {
        m_activeSource = chosenIn->commonName;
        m_activeSourceType = chosenIn->commonType;
        if (chosenIn->available) m_activeSourceType |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
        if (chosenIn->preferred) m_activeSourceType |= OHM_EXT_ROUTE_TYPE_PREFERRED;
        m_activeSourceType |= OHM_EXT_ROUTE_TYPE_ACTIVE;
    } else {
        m_activeSource = QStringLiteral("unknown");
        m_activeSourceType = OHM_EXT_ROUTE_TYPE_UNKNOWN;
    }
}

void RoutePlugin::Prefer(const QString& route, uint type, uint set)
{
    if (!(type & OHM_EXT_ROUTE_TYPE_OUTPUT)) {
        sendErrorReply(QStringLiteral("org.nemomobile.Error.Failed"), QStringLiteral("Bad type"));
        return;
    }

    AudioMapping* m = findMapping(route, type);
    if (!m) {
        sendErrorReply(QStringLiteral("org.nemomobile.Error.Unknown"), QStringLiteral("Unknown route"));
        return;
    }

    // Clear preferred on other outputs if setting preferred.
    if (set) {
        for (AudioMapping& o : m_mappings) {
            if ((o.commonType & OHM_EXT_ROUTE_TYPE_OUTPUT))
                o.preferred = (&o == m);
        }
    } else {
        m->preferred = false;
    }

    QString oldSink = m_activeSink;
    uint oldSinkType = m_activeSinkType;
    updateActiveRoutes();

    uint t = m->commonType;
    if (m->available) t |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
    if (m->preferred) t |= OHM_EXT_ROUTE_TYPE_PREFERRED;
    if (m->active)    t |= OHM_EXT_ROUTE_TYPE_ACTIVE;
    emit AudioRouteChanged(m->commonName, t);

    if (oldSink != m_activeSink || oldSinkType != m_activeSinkType) {
        // active sink may have changed; emit for new active too
        if (AudioMapping* active = findMapping(m_activeSink, OHM_EXT_ROUTE_TYPE_OUTPUT)) {
            uint at = active->commonType;
            if (active->available) at |= OHM_EXT_ROUTE_TYPE_AVAILABLE;
            if (active->preferred) at |= OHM_EXT_ROUTE_TYPE_PREFERRED;
            at |= OHM_EXT_ROUTE_TYPE_ACTIVE;
            emit AudioRouteChanged(active->commonName, at);
        }
    }
}
