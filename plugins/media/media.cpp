/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM media plugin (D-Bus/behavior compatibility oriented).
 */

#include "media.h"

#include "factstore/factstore.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDebug>
#include <QHash>

namespace {
const char* kServiceName = "org.maemo.Playback.Manager";
const char* kObjectPath = "/org/maemo/Playback/Manager";
const char* kInterface = "org.maemo.Playback.Manager";

const char* kPolicyPath = "/com/nokia/policy/decision";
const char* kPolicyInterface = "com.nokia.policy";
const char* kInfoSignal = "info";
const char* kStreamInfoSignal = "stream_info";

const char* kFactPrivacy = "com.nokia.policy.privacy_override";
const char* kFactMute = "com.nokia.policy.mute";
const char* kFactBluetooth = "com.nokia.policy.bluetooth_override";
}

QString MediaPlugin::name() const
{
    return QStringLiteral("media");
}

void MediaPlugin::init(QObject* context)
{
    if (context) {
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    }
    if (!m_factStore)
        m_factStore = FactStore::instance();

    setupFactStore();

    QDBusConnection sysBus = QDBusConnection::systemBus();
    m_systemRegistered = registerPlaybackManager(sysBus);

    QDBusConnection sessBus = QDBusConnection::sessionBus();
    if (sessBus.isConnected()) {
        m_sessionRegistered = registerPlaybackManager(sessBus);
    }

    m_resourceManager = new QDBusInterface(QStringLiteral("org.maemo.resource.manager"),
                                           QStringLiteral("/org/maemo/resource/manager"),
                                           QStringLiteral("org.maemo.resource.manager"),
                                           sysBus, this);

    // Listen for policy info and session notifications (OHM handled on system bus).
    sysBus.connect(QString(), QString(), QString::fromLatin1(kPolicyInterface),
                   QString::fromLatin1(kInfoSignal), this,
                   SLOT(onPolicyInfo(QString,QString,QString,QString)));
    sysBus.connect(QString(), QString(), QString::fromLatin1(kPolicyInterface),
                   QStringLiteral("NewSession"), this,
                   SLOT(onNewSession(QString)));

    if (m_resourceManager && m_resourceManager->isValid()) {
        acquireResources();
    } else {
        qWarning() << "media: resource manager interface invalid";
    }

    qDebug() << "media plugin initialized";
}

void MediaPlugin::setupFactStore()
{
    if (!m_factStore)
        return;

    ensureFacts();

    connect(m_factStore, &FactStore::factUpdated, this, &MediaPlugin::onFactUpdated);

    m_privacy = privacyValueFromFact() != 0;
    m_bluetooth = bluetoothValueFromFact();
    m_muted = muteValueFromFact() != 0;
}

void MediaPlugin::ensureFacts()
{
    if (!m_factStore)
        return;

    if (!m_factStore->getEntry(kFactPrivacy)) {
        m_factStore->addFact(kFactPrivacy, {{QStringLiteral("value"), QStringLiteral("default")}});
    }
    if (!m_factStore->getEntry(kFactMute)) {
        m_factStore->addFact(kFactMute, {{QStringLiteral("value"), 0}});
    }
    if (!m_factStore->getEntry(kFactBluetooth)) {
        m_factStore->addFact(kFactBluetooth, {{QStringLiteral("value"), QStringLiteral("default")}});
    }
}

bool MediaPlugin::registerPlaybackManager(QDBusConnection bus)
{
    if (!bus.isConnected())
        return false;

    bool ok = true;
    if (!bus.registerService(QString::fromLatin1(kServiceName))) {
        qWarning() << "media: cannot register service on" << bus.name() << ":" << bus.lastError().message();
        ok = false;
    }
    if (!bus.registerObject(QString::fromLatin1(kObjectPath), this,
                            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "media: cannot register object on" << bus.name() << ":" << bus.lastError().message();
        ok = false;
    }
    if (ok)
        qDebug() << "media: Playback.Manager API registered on" << bus.name();
    return ok;
}

void MediaPlugin::unregisterPlaybackManager(QDBusConnection bus)
{
    if (!bus.isConnected())
        return;
    bus.unregisterObject(QString::fromLatin1(kObjectPath));
    bus.unregisterService(QString::fromLatin1(kServiceName));
}

void MediaPlugin::destroy()
{
    releaseResources();

    delete m_resourceManager;
    m_resourceManager = nullptr;

    disconnectDynamicSessionBus();

    if (m_sessionRegistered)
        unregisterPlaybackManager(QDBusConnection::sessionBus());
    if (m_systemRegistered)
        unregisterPlaybackManager(QDBusConnection::systemBus());

    m_sessionRegistered = false;
    m_systemRegistered = false;

    qDebug() << "media plugin destroyed";
}

void MediaPlugin::acquireGroup(const QString& group)
{
    if (!m_resourceManager || !m_resourceManager->isValid() || group.isEmpty())
        return;
    if (m_groupClients.contains(group))
        return;

    QDBusReply<QVariantList> reply = m_resourceManager->call(QStringLiteral("register"),
        1, 0, ++m_reqno, 1u, 0u, 0u, 0u, QStringLiteral("plugin/media"), group, 50u);

    if (!reply.isValid()) {
        qWarning() << "media: register failed for" << group << reply.error().message();
        return;
    }

    QVariantList args = reply.value();
    if (args.size() < 2) {
        qWarning() << "media: invalid register reply for" << group;
        return;
    }

    uint clientId = args[1].toUInt();
    m_groupClients.insert(group, clientId);
    qDebug() << "media: registered client id" << clientId << "for" << group;

    QDBusMessage acqReply = m_resourceManager->call(QStringLiteral("acquire"), 3, clientId, ++m_reqno);
    if (acqReply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: acquire failed for" << group << acqReply.errorMessage();
    }
}

void MediaPlugin::releaseGroup(const QString& group)
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;
    if (!m_groupClients.contains(group))
        return;

    const uint clientId = m_groupClients.take(group);
    QDBusMessage reply = m_resourceManager->call(QStringLiteral("release"), 0, clientId, ++m_reqno);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: release failed:" << reply.errorMessage();
    }

    QDBusMessage unreg = m_resourceManager->call(QStringLiteral("unregister"), 0, clientId, ++m_reqno);
    if (unreg.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: unregister failed:" << unreg.errorMessage();
    }
}

void MediaPlugin::acquireResources()
{
    // Keep baseline groups used previously.
    acquireGroup(QStringLiteral("ringtone"));
    acquireGroup(QStringLiteral("alarm"));
}

void MediaPlugin::releaseResources()
{
    const QStringList groups = m_groupClients.keys();
    for (const QString& group : groups)
        releaseGroup(group);
}

void MediaPlugin::onPolicyInfo(const QString& type, const QString& media, const QString& group, const QString& state)
{
    if (type != QLatin1String("media"))
        return;

    if (media != QLatin1String("audio_playback") &&
        media != QLatin1String("audio_recording") &&
        media != QLatin1String("video_playback") &&
        media != QLatin1String("video_recording")) {
        qWarning() << "media: malformed policy info media" << media;
        return;
    }

    QString reqState;
    if (state == QLatin1String("active"))
        reqState = QStringLiteral("on");
    else if (state == QLatin1String("inactive"))
        reqState = QStringLiteral("off");
    else {
        qWarning() << "media: malformed policy info state" << state;
        return;
    }

    qDebug() << "media: policy info" << media << group << state;
    if (reqState == QLatin1String("on"))
        acquireGroup(group);
    else
        releaseGroup(group);
}

void MediaPlugin::disconnectDynamicSessionBus()
{
    if (m_dynamicSessionName.isEmpty())
        return;

    QDBusConnection conn(m_dynamicSessionName);
    if (conn.isConnected()) {
        unregisterPlaybackManager(conn);
        QDBusConnection::disconnectFromBus(m_dynamicSessionName);
    }
    m_dynamicSessionName.clear();
    m_dynamicSessionRegistered = false;
}

void MediaPlugin::connectToSessionBusAddress(const QString& address)
{
    disconnectDynamicSessionBus();

    if (address.isEmpty() || address == QLatin1String("<failure>"))
        return;

    const QString name = QStringLiteral("resourced-media-session");
    QDBusConnection conn = QDBusConnection::connectToBus(address, name);
    if (!conn.isConnected()) {
        qWarning() << "media: failed to connect to session bus address" << address << conn.lastError().message();
        QDBusConnection::disconnectFromBus(name);
        return;
    }

    m_dynamicSessionName = name;
    m_dynamicSessionRegistered = registerPlaybackManager(conn);
    if (!m_dynamicSessionRegistered) {
        qWarning() << "media: failed to register Playback.Manager on dynamic session bus";
    } else {
        qDebug() << "media: connected Playback.Manager to session bus" << address;
    }
}

void MediaPlugin::onNewSession(const QString& address)
{
    qDebug() << "media: NewSession notification" << address;
    connectToSessionBusAddress(address);
}

int MediaPlugin::privacyValueFromFact() const
{
    if (!m_factStore) return 0;
    FactEntry* e = m_factStore->getEntry(kFactPrivacy);
    if (!e) return 0;
    const QString v = e->field(QStringLiteral("value")).toString();
    if (v == QLatin1String("public")) return 1;
    return 0; // private/default
}

int MediaPlugin::bluetoothValueFromFact() const
{
    if (!m_factStore) return 0;
    FactEntry* e = m_factStore->getEntry(kFactBluetooth);
    if (!e) return 0;
    const QString v = e->field(QStringLiteral("value")).toString();
    if (v == QLatin1String("default")) return 0;
    if (v == QLatin1String("disconnected")) return -1;
    return 1; // e.g. earpiece
}

int MediaPlugin::muteValueFromFact() const
{
    if (!m_factStore) return 0;
    FactEntry* e = m_factStore->getEntry(kFactMute);
    if (!e) return 0;
    return e->field(QStringLiteral("value")).toInt();
}

QString MediaPlugin::bluetoothResetState() const
{
    // Policy shim: emulate reset_bluetooth_override decision.
    // If a connected Bluetooth audio device appears available, reset to "default";
    // otherwise reset to "disconnected".
    if (m_factStore) {
        // Common OHM/Sailfish fact names (best-effort heuristic).
        for (FactEntry* e : m_factStore->facts(QStringLiteral("com.nokia.policy.connected_bt_device"))) {
            const QString type = e->field(QStringLiteral("type")).toString();
            if (!type.isEmpty())
                return QStringLiteral("default");
            // presence alone suggests a connected BT device
            return QStringLiteral("default");
        }
        for (FactEntry* e : m_factStore->facts(QStringLiteral("com.nokia.policy.audio_device_accessible"))) {
            const QString device = e->field(QStringLiteral("device")).toString();
            const QString type = e->field(QStringLiteral("type")).toString();
            if (device.contains(QStringLiteral("bluetooth"), Qt::CaseInsensitive) ||
                device.contains(QStringLiteral("bthsp"), Qt::CaseInsensitive) ||
                device.contains(QStringLiteral("bthfp"), Qt::CaseInsensitive) ||
                device.contains(QStringLiteral("bta2dp"), Qt::CaseInsensitive) ||
                type.contains(QStringLiteral("bluetooth"), Qt::CaseInsensitive)) {
                return QStringLiteral("default");
            }
        }
    }
    return QStringLiteral("disconnected");
}

bool MediaPlugin::dresPrivacyOverrideRequest(bool value)
{
    // Emulate dres privacy_override_request goal + fact update side effect.
    if (!m_factStore)
        return false;
    ensureFacts();
    FactEntry* e = m_factStore->getEntry(kFactPrivacy);
    if (!e)
        return false;
    e->setField(QStringLiteral("value"), value ? QStringLiteral("public") : QStringLiteral("default"));
    return true;
}

bool MediaPlugin::dresMuteRequest(bool value)
{
    // Emulate dres audio_mute_request goal + fact update side effect.
    if (!m_factStore)
        return false;
    ensureFacts();
    FactEntry* e = m_factStore->getEntry(kFactMute);
    if (!e)
        return false;
    e->setField(QStringLiteral("value"), value ? 1 : 0);
    return true;
}

bool MediaPlugin::dresBluetoothOverrideRequest(bool value)
{
    // Emulate dres bluetooth_override_request / reset_bluetooth_override goals.
    if (!m_factStore)
        return false;
    ensureFacts();
    FactEntry* e = m_factStore->getEntry(kFactBluetooth);
    if (!e)
        return false;

    if (value) {
        e->setField(QStringLiteral("value"), QStringLiteral("earpiece"));
    } else {
        e->setField(QStringLiteral("value"), bluetoothResetState());
    }
    return true;
}

void MediaPlugin::RequestPrivacyOverride(bool value)
{
    qDebug() << "media: RequestPrivacyOverride" << value;
    if (m_factStore) {
        if (!dresPrivacyOverrideRequest(value)) {
            sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
            return;
        }
    } else {
        m_privacy = value;
        emit PrivacyOverride(value);
    }
}

void MediaPlugin::RequestBluetoothOverride(bool value)
{
    qDebug() << "media: RequestBluetoothOverride" << value;
    if (m_factStore) {
        if (!dresBluetoothOverrideRequest(value)) {
            sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
            return;
        }
    } else {
        m_bluetooth = value ? 1 : 0;
        emit BluetoothOverride(m_bluetooth);
    }
}

void MediaPlugin::RequestMute(bool value)
{
    qDebug() << "media: RequestMute" << value;
    if (m_factStore) {
        if (!dresMuteRequest(value)) {
            sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
            return;
        }
    } else {
        m_muted = value;
        emit Mute(value);
    }
}

void MediaPlugin::GetPrivacyOverride()
{
    // OHM: query factstore, queue/signal current value, return method success if query ok.
    if (!m_factStore || !m_factStore->getEntry(kFactPrivacy)) {
        sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
        return;
    }
    emitPrivacy(false);
}

void MediaPlugin::GetBluetoothOverride()
{
    if (!m_factStore || !m_factStore->getEntry(kFactBluetooth)) {
        sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
        return;
    }
    emitBluetooth(false);
}

void MediaPlugin::GetMute()
{
    if (!m_factStore || !m_factStore->getEntry(kFactMute)) {
        sendErrorReply(QStringLiteral("org.maemo.Error.Failed"), QStringLiteral("Policy error"));
        return;
    }
    emitMute(false);
}

void MediaPlugin::emitPrivacy(bool sendNow)
{
    Q_UNUSED(sendNow);
    const bool val = privacyValueFromFact() != 0;
    m_privacy = val;
    emit PrivacyOverride(val);
}

void MediaPlugin::emitBluetooth(bool sendNow)
{
    Q_UNUSED(sendNow);
    const int v = bluetoothValueFromFact();
    m_bluetooth = v;
    emit BluetoothOverride(v);
}

void MediaPlugin::emitMute(bool sendNow)
{
    Q_UNUSED(sendNow);
    const bool val = muteValueFromFact() != 0;
    m_muted = val;
    emit Mute(val);
}

void MediaPlugin::onFactUpdated(FactEntry* entry, const QString& fieldName, const QVariant& value)
{
    Q_UNUSED(fieldName);
    Q_UNUSED(value);
    if (!entry)
        return;

    const QString factName = entry->name();
    if (factName == QLatin1String(kFactPrivacy)) {
        emitPrivacy(true);
    } else if (factName == QLatin1String(kFactBluetooth)) {
        emitBluetooth(true);
    } else if (factName == QLatin1String(kFactMute)) {
        emitMute(true);
    }
}

// Compatibility wrappers
void MediaPlugin::muteRequest(bool muted)
{
    RequestMute(muted);
}

void MediaPlugin::privacyRequest(bool privacy)
{
    RequestPrivacyOverride(privacy);
}

void MediaPlugin::bluetoothRequest(int value)
{
    // Compatibility helper: preserve tri-state where possible.
    if (m_factStore) {
        ensureFacts();
        FactEntry* e = m_factStore->getEntry(kFactBluetooth);
        if (e) {
            QString s = QStringLiteral("default");
            if (value < 0) s = QStringLiteral("disconnected");
            else if (value > 0) s = QStringLiteral("earpiece");
            e->setField(QStringLiteral("value"), s);
        }
    } else {
        m_bluetooth = value;
        emit BluetoothOverride(value);
    }
}

bool MediaPlugin::muteQuery() const
{
    return m_muted;
}

bool MediaPlugin::privacyQuery() const
{
    return m_privacy;
}

int MediaPlugin::bluetoothQuery() const
{
    return m_bluetooth;
}

void MediaPlugin::sendStreamInfo(const QString& oper, const QString& group, const QString& appId,
                                 const QString& prop, const QString& method, const QString& arg)
{
    QDBusMessage msg = QDBusMessage::createSignal(QString::fromLatin1(kPolicyPath),
                                                  QString::fromLatin1(kPolicyInterface),
                                                  QString::fromLatin1(kStreamInfoSignal));
    msg << oper << group << appId << prop << method << arg;

    // OHM sent stream_info on session bus.
    bool sent = false;
    if (!m_dynamicSessionName.isEmpty()) {
        QDBusConnection dyn(m_dynamicSessionName);
        if (dyn.isConnected())
            sent = dyn.send(msg) || sent;
    }

    QDBusConnection sessBus = QDBusConnection::sessionBus();
    if (sessBus.isConnected())
        sent = sessBus.send(msg) || sent;

    if (!sent) {
        // Fallback for resourced-only environments.
        QDBusConnection sysBus = QDBusConnection::systemBus();
        if (!sysBus.send(msg))
            qWarning() << "media: failed to send stream_info signal";
    }
}

void MediaPlugin::registerAudioStream(const QString& group, const QString& appId, const QString& property,
                                      const QString& method, const QString& pattern)
{
    qDebug() << "media: audio stream register:" << group << appId << property << method << pattern;
    emit audioStreamChanged(QStringLiteral("register"), group, appId, property, method, pattern);
    sendStreamInfo(QStringLiteral("register"), group, appId, property, method, pattern);
}

void MediaPlugin::unregisterAudioStream(const QString& group, const QString& appId)
{
    qDebug() << "media: audio stream unregister:" << group << appId;
    const QString prop = QStringLiteral("media.name");
    const QString method = QStringLiteral("<unknown>");
    const QString pattern = QStringLiteral("<unknown>");
    emit audioStreamChanged(QStringLiteral("unregister"), group, appId, prop, method, pattern);
    sendStreamInfo(QStringLiteral("unregister"), group, appId, prop, method, pattern);
}
