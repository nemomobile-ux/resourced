/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port/shim of OHM mdm plugin.
 * - Exposes org.freedesktop.ohm.mdm D-Bus API.
 * - Tracks com.nokia.policy.mdm facts in FactStore (name/value).
 * - Persists requested values and restores on startup.
 * - Policy enforcement via dres is replaced by local/fact-store shim.
 */

#include "mdm.h"

#include "factstore/factstore.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QTextStream>

class MdmDbusAdaptor : public QDBusVirtualObject {
public:
    explicit MdmDbusAdaptor(MdmPlugin* plugin) : QDBusVirtualObject(plugin), m_plugin(plugin) {}

    QString introspect(const QString&) const override
    {
        return QStringLiteral(
            "<interface name=\"org.freedesktop.ohm.mdm\">"
            "  <method name=\"InterfaceVersion\">"
            "    <arg name=\"version\" type=\"u\" direction=\"out\"/>"
            "  </method>"
            "  <method name=\"GetAll\">"
            "    <arg name=\"entries\" type=\"a(ss)\" direction=\"out\"/>"
            "  </method>"
            "  <method name=\"Get\">"
            "    <arg name=\"name\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"value\" type=\"s\" direction=\"out\"/>"
            "  </method>"
            "  <method name=\"Set\">"
            "    <arg name=\"name\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"value\" type=\"s\" direction=\"in\"/>"
            "  </method>"
            "  <signal name=\"ValueChanged\">"
            "    <arg name=\"name\" type=\"s\"/>"
            "    <arg name=\"value\" type=\"s\"/>"
            "  </signal>"
            "</interface>");
    }

    bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override
    {
        if (!m_plugin || message.type() != QDBusMessage::MethodCallMessage)
            return false;
        if (message.interface() != QLatin1String("org.freedesktop.ohm.mdm"))
            return false;

        const QString member = message.member();
        const QVariantList args = message.arguments();

        if (member == QLatin1String("InterfaceVersion")) {
            connection.send(message.createReply(QVariantList{QVariant::fromValue(m_plugin->interfaceVersion())}));
            return true;
        }
        if (member == QLatin1String("GetAll")) {
            QDBusMessage reply = message.createReply();
            QVariantList out;
            out << QVariant::fromValue(m_plugin->getAllArg());
            reply.setArguments(out);
            connection.send(reply);
            return true;
        }
        if (member == QLatin1String("Get")) {
            if (args.size() < 1) return false;
            QString errName, errMsg;
            const QString value = m_plugin->getValue(args.value(0).toString(), &errName, &errMsg);
            if (!errName.isEmpty()) {
                connection.send(message.createErrorReply(errName, errMsg));
            } else {
                connection.send(message.createReply(QVariantList{value}));
            }
            return true;
        }
        if (member == QLatin1String("Set")) {
            if (args.size() < 2) return false;
            QString errName, errMsg;
            const bool ok = m_plugin->setValue(args.value(0).toString(), args.value(1).toString(), &errName, &errMsg);
            if (!ok) {
                connection.send(message.createErrorReply(errName, errMsg));
            } else {
                connection.send(message.createReply());
            }
            return true;
        }

        return false;
    }

private:
    MdmPlugin* m_plugin = nullptr;
};

namespace {
const char* kService = "org.freedesktop.ohm.mdm";
const char* kPath = "/org/freedesktop/ohm/mdm";
const char* kFactMdm = "com.nokia.policy.mdm";
const char* kArgName = "name";
const char* kArgValue = "value";
const int kArgLengthMax = 64;
const uint kInterfaceVersion = 1;
}

QString MdmPlugin::name() const
{
    return QStringLiteral("mdm");
}

void MdmPlugin::init(QObject* context)
{
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    loadConfig(context);
    loadEntriesFromFacts();
    restorePersistedValues();
    setupDbus();

    if (m_factStore) {
        connect(m_factStore, &FactStore::factUpdated, this, &MdmPlugin::onFactUpdated);
    }

    qDebug() << "mdm plugin initialized with" << m_entries.size() << "entries";
}

void MdmPlugin::destroy()
{
    teardownDbus();
    saveState();
    qDebug() << "mdm plugin destroyed";
}

void MdmPlugin::loadConfig(QObject* context)
{
    m_stateFilePath = QStringLiteral("/var/lib/resourced/mdm.state");
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();
    if (configFile.isEmpty())
        return;

    QSettings s(configFile, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Mdm"));
    m_stateFilePath = s.value(QStringLiteral("StateFile"), m_stateFilePath).toString();
    s.endGroup();
}

void MdmPlugin::setupDbus()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.registerService(QString::fromLatin1(kService))) {
        qWarning() << "mdm: cannot register service" << kService << ":" << bus.lastError().message();
    }

    if (!m_dbusAdaptor)
        m_dbusAdaptor = new MdmDbusAdaptor(this);
    if (bus.registerVirtualObject(QString::fromLatin1(kPath), m_dbusAdaptor)) {
        m_dbusRegistered = true;
    } else {
        qWarning() << "mdm: cannot register virtual object" << kPath << ":" << bus.lastError().message();
        if (bus.registerObject(QString::fromLatin1(kPath), this,
                               QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
            m_dbusRegistered = true;
        } else {
            m_dbusRegistered = false;
        }
    }

    // Also register this object for signal emission (ValueChanged) if needed.
    // QDBusVirtualObject can't emit signals itself; keep plugin registered on a side path not required,
    // but easier: emit via bus.send from adaptor path is possible; however QtDBus signal emission is
    // typically from registered QObject. We'll keep using QObject signals and rely on Qt's behavior when
    // object is also registered where possible in fallback; in virtual-object mode, emit via explicit message.
}

void MdmPlugin::teardownDbus()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    if (m_dbusRegistered) {
        bus.unregisterObject(QString::fromLatin1(kPath));
        bus.unregisterService(QString::fromLatin1(kService));
        m_dbusRegistered = false;
    }
    if (m_dbusAdaptor) {
        delete m_dbusAdaptor;
        m_dbusAdaptor = nullptr;
    }
}

void MdmPlugin::loadEntriesFromFacts()
{
    if (!m_factStore)
        return;
    const QList<FactEntry*> facts = m_factStore->getEntriesByName(QString::fromLatin1(kFactMdm));
    for (FactEntry* f : facts) {
        if (!f) continue;
        const QString n = f->field(QString::fromLatin1(kArgName)).toString();
        const QString v = f->field(QString::fromLatin1(kArgValue)).toString();
        if (n.isEmpty())
            continue;
        if (!m_entries.contains(n)) {
            Entry e;
            e.name = n;
            e.value = v;
            e.requestedValue = v;
            m_entries.insert(n, e);
            qDebug() << "mdm: init entry" << n << "=" << v;
        } else {
            qWarning() << "mdm: duplicate fact entry dropped" << n;
        }
    }
}

bool MdmPlugin::isValidToken(const QString& s) const
{
    if (s.isEmpty())
        return false;
    for (const QChar c : s) {
        const char ch = c.toLatin1();
        const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9');
        if (!ok)
            return false;
    }
    return true;
}

MdmPlugin::Entry* MdmPlugin::findEntry(const QString& name)
{
    auto it = m_entries.find(name);
    return it == m_entries.end() ? nullptr : &it.value();
}

const MdmPlugin::Entry* MdmPlugin::findEntry(const QString& name) const
{
    auto it = m_entries.find(name);
    return it == m_entries.end() ? nullptr : &it.value();
}

void MdmPlugin::ensureFactEntry(const Entry& e)
{
    if (!m_factStore)
        return;
    QVariantMap selector;
    selector.insert(QString::fromLatin1(kArgName), e.name);
    FactEntry* f = m_factStore->getEntry(QString::fromLatin1(kFactMdm), selector);
    if (!f) {
        m_factStore->addFact(QString::fromLatin1(kFactMdm),
                             {{QString::fromLatin1(kArgName), e.name},
                              {QString::fromLatin1(kArgValue), e.value}});
    } else {
        f->setField(QString::fromLatin1(kArgValue), e.value);
    }
}

void MdmPlugin::restorePersistedValues()
{
    QFileInfo fi(m_stateFilePath);
    if (!fi.exists())
        return;
    QSettings st(m_stateFilePath, QSettings::IniFormat);
    st.beginGroup(QStringLiteral("mdm"));
    const QStringList keys = st.childKeys();
    for (const QString& k : keys) {
        const QString stored = st.value(k).toString();
        Entry* e = findEntry(k);
        if (!e)
            continue;
        if (e->value != stored) {
            qDebug() << "mdm: restoring cached value" << k << "=" << stored;
            applyRequest(k, stored, false);
        }
    }
    st.endGroup();
}

void MdmPlugin::saveState()
{
    if (m_stateFilePath.isEmpty())
        return;
    QDir().mkpath(QFileInfo(m_stateFilePath).absolutePath());
    QSettings st(m_stateFilePath, QSettings::IniFormat);
    st.beginGroup(QStringLiteral("mdm"));
    for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
        // Persist requested (authorized target) value as OHM did.
        st.setValue(it.key(), it.value().requestedValue);
    }
    st.endGroup();
    st.sync();
    QFile::setPermissions(m_stateFilePath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

bool MdmPlugin::applyRequest(const QString& name, const QString& value, bool save)
{
    Entry* e = findEntry(name);
    if (!e)
        return false;

    if (e->requestedValue == value && e->value == value)
        return true;

    e->requestedValue = value;
    // Shim for dres policy decision: accept requested value and apply.
    e->value = value;
    ensureFactEntry(*e);
    if (save)
        saveState();
    QDBusMessage sig = QDBusMessage::createSignal(QString::fromLatin1(kPath),
                                                  QString::fromLatin1(kService),
                                                  QStringLiteral("ValueChanged"));
    sig << e->name << e->value;
    QDBusConnection::systemBus().send(sig);
    emit ValueChanged(e->name, e->value);
    qDebug() << "mdm: value changed:" << e->name << "=" << e->value;
    return true;
}

uint MdmPlugin::interfaceVersion() const
{
    return kInterfaceVersion;
}

QDBusArgument MdmPlugin::getAllArg() const
{
    QDBusArgument array;
    array.beginArray(qMetaTypeId<QDBusArgument>());
    for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
        array.beginStructure();
        array << it.value().name << it.value().value;
        array.endStructure();
    }
    array.endArray();
    return array;
}

QString MdmPlugin::getValue(const QString& name, QString* errorName, QString* errorMsg) const
{
    auto setErr = [&](const QString& n, const QString& m) {
        if (errorName) *errorName = n;
        if (errorMsg) *errorMsg = m;
    };
    if (name.size() > kArgLengthMax) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Failed"), QStringLiteral("Too long message argument")); return QString(); }
    if (!isValidToken(name)) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Failed"), QStringLiteral("Invalid message argument")); return QString(); }
    const Entry* e = findEntry(name);
    if (!e) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Unknown"), QStringLiteral("Unknown mdm entry")); return QString(); }
    return e->value;
}

bool MdmPlugin::setValue(const QString& name, const QString& value, QString* errorName, QString* errorMsg)
{
    auto setErr = [&](const QString& n, const QString& m) {
        if (errorName) *errorName = n;
        if (errorMsg) *errorMsg = m;
    };
    if (name.size() > kArgLengthMax || value.size() > kArgLengthMax) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Failed"), QStringLiteral("Too long message argument")); return false; }
    if (!isValidToken(name) || !isValidToken(value)) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Failed"), QStringLiteral("Invalid message argument")); return false; }
    Entry* e = findEntry(name);
    if (!e) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Unknown"), QStringLiteral("Unknown mdm entry")); return false; }

    qDebug() << "mdm request:" << name << "=" << value;
    if (!applyRequest(name, value, true)) { setErr(QStringLiteral("org.freedesktop.ohm.mdm.Error.Failed"), QStringLiteral("Policy error")); return false; }
    return true;
}

uint MdmPlugin::InterfaceVersion() { return interfaceVersion(); }
QDBusArgument MdmPlugin::GetAll() { return getAllArg(); }
QString MdmPlugin::Get(const QString& name)
{
    QString errName, errMsg;
    const QString v = getValue(name, &errName, &errMsg);
    if (!errName.isEmpty()) sendErrorReply(errName, errMsg);
    return errName.isEmpty() ? v : QString();
}
void MdmPlugin::Set(const QString& name, const QString& value)
{
    QString errName, errMsg;
    if (!setValue(name, value, &errName, &errMsg))
        sendErrorReply(errName, errMsg);
}

void MdmPlugin::onFactUpdated(FactEntry* entry, const QString& fieldName, const QVariant& value)
{
    if (!entry || entry->name() != QString::fromLatin1(kFactMdm))
        return;
    if (!fieldName.isEmpty() && fieldName != QString::fromLatin1(kArgValue))
        return;

    const QString mdmName = entry->field(QString::fromLatin1(kArgName)).toString();
    if (mdmName.isEmpty())
        return;
    Entry* e = findEntry(mdmName);
    if (!e)
        return;

    const QString newValue = value.toString().isEmpty() && fieldName.isEmpty()
        ? entry->field(QString::fromLatin1(kArgValue)).toString()
        : value.toString();

    // OHM: unauthorized changes (not matching requested value) are reverted via policy.
    if (e->requestedValue != newValue) {
        qWarning() << "mdm: unauthorized fact change for" << mdmName << "=" << newValue
                   << "(reverting to requested" << e->requestedValue << ")";
        ensureFactEntry(*e); // push back requested/current enforced value
        return;
    }

    if (e->value == e->requestedValue)
        return;

    e->value = e->requestedValue;
    ensureFactEntry(*e);

    // Emit signal over D-Bus (works for virtual-object path too).
    QDBusMessage sig = QDBusMessage::createSignal(QString::fromLatin1(kPath),
                                                  QString::fromLatin1(kService),
                                                  QStringLiteral("ValueChanged"));
    sig << e->name << e->value;
    QDBusConnection::systemBus().send(sig);
    emit ValueChanged(e->name, e->value);
    qDebug() << "mdm: value changed (from fact):" << e->name << "=" << e->value;
}
