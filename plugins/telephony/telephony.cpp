/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port/shim of OHM telephony plugin (incremental deepening).
 *
 * Implements call fact export/update compatible with OHM field naming and a
 * simplified C++ policy (inspired by telephony.pl) without Telepathy/dres.
 * D-Bus compatibility surface is provided for key control points; full TP
 * integration remains future work.
 */

#include "telephony.h"

#include "factstore/factstore.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QDebug>
#include <QSettings>
#include <QVariant>

class TelephonyPolicyAdaptor : public QDBusVirtualObject {
public:
    explicit TelephonyPolicyAdaptor(TelephonyPlugin* plugin)
        : QDBusVirtualObject(plugin), m_plugin(plugin) {}

    QString introspect(const QString&) const override
    {
        return QStringLiteral(
            "<interface name=\"com.nokia.policy.telephony\">"
            "  <method name=\"call_request\">"
            "    <arg name=\"path\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"incoming\" type=\"b\" direction=\"in\"/>"
            "    <arg name=\"n\" type=\"i\" direction=\"in\"/>"
            "    <arg name=\"allow\" type=\"b\" direction=\"out\"/>"
            "  </method>"
            "  <method name=\"RequestAccept\">"
            "    <arg name=\"manager\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"path\" type=\"o\" direction=\"in\"/>"
            "  </method>"
            "  <method name=\"RequestAccept\">"
            "    <arg name=\"path\" type=\"s\" direction=\"in\"/>"
            "  </method>"
            "  <method name=\"RequestHold\">"
            "    <arg name=\"owner\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"path\" type=\"o\" direction=\"in\"/>"
            "    <arg name=\"hold\" type=\"b\" direction=\"in\"/>"
            "  </method>"
            "  <method name=\"RequestHold\">"
            "    <arg name=\"path\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"hold\" type=\"b\" direction=\"in\"/>"
            "  </method>"
            "  <method name=\"StartDTMF\">"
            "    <arg name=\"manager\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"path\" type=\"o\" direction=\"in\"/>"
            "    <arg name=\"stream\" type=\"u\" direction=\"in\"/>"
            "    <arg name=\"tone\" type=\"y\" direction=\"in\"/>"
            "  </method>"
            "  <method name=\"StopDTMF\">"
            "    <arg name=\"manager\" type=\"s\" direction=\"in\"/>"
            "    <arg name=\"path\" type=\"o\" direction=\"in\"/>"
            "    <arg name=\"stream\" type=\"u\" direction=\"in\"/>"
            "  </method>"
            "</interface>");
    }

    bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override
    {
        if (!m_plugin || message.type() != QDBusMessage::MethodCallMessage)
            return false;
        if (message.interface() != QLatin1String("com.nokia.policy.telephony"))
            return false;

        const QString member = message.member();
        const QVariantList args = message.arguments();

        if (member == QLatin1String("call_request")) {
            if (args.size() < 3) return false;
            const QString path = args.value(0).toString();
            const bool incoming = args.value(1).toBool();
            const int n = args.value(2).toInt();
            const bool allow = m_plugin->call_request(path, incoming, n);
            connection.send(message.createReply(QVariantList{QVariant(allow)}));
            return true;
        }
        if (member == QLatin1String("RequestAccept")) {
            QString manager;
            QString path;
            if (args.size() == 1) {
                path = args.value(0).toString();
            } else if (args.size() >= 2) {
                manager = args.value(0).toString();
                if (args.value(1).canConvert<QDBusObjectPath>())
                    path = args.value(1).value<QDBusObjectPath>().path();
                if (path.isEmpty())
                    path = args.value(1).toString();
            } else {
                return false;
            }
            m_plugin->RequestAccept(manager, path);
            connection.send(message.createReply());
            return true;
        }
        if (member == QLatin1String("RequestHold")) {
            if (args.size() == 2) {
                const QString path = args.value(0).toString();
                const bool hold = args.value(1).toBool();
                m_plugin->RequestHold(path, hold);
                connection.send(message.createReply());
                return true;
            }
            if (args.size() >= 3) {
                const QString owner = args.value(0).toString();
                QString path;
                if (args.value(1).canConvert<QDBusObjectPath>())
                    path = args.value(1).value<QDBusObjectPath>().path();
                if (path.isEmpty())
                    path = args.value(1).toString();
                const bool hold = args.value(2).toBool();
                m_plugin->RequestHold(owner, path, hold);
                connection.send(message.createReply());
                return true;
            }
            return false;
        }

        if (member == QLatin1String("StartDTMF")) {
            // OHM: (s manager, o path, u stream, y tone) -> method return
            // Stub: accept and acknowledge; TP stream DTMF forwarding not implemented.
            qDebug() << "telephony: StartDTMF (stub)" << args;
            connection.send(message.createReply());
            return true;
        }

        if (member == QLatin1String("StopDTMF")) {
            // OHM: (s manager, o path, u stream) -> method return
            qDebug() << "telephony: StopDTMF (stub)" << args;
            connection.send(message.createReply());
            return true;
        }

        return false;
    }

private:
    TelephonyPlugin* m_plugin = nullptr;
};

namespace {
const char* kFactCall = "com.nokia.policy.call";
const char* kFactEmergency = "com.nokia.policy.emergency_call";
const char* kFactActions = "com.nokia.policy.call_action";

const char* kFieldPath = "path";
const char* kFieldId = "id";
const char* kFieldState = "state";
const char* kFieldDir = "direction";
const char* kFieldOrder = "order";
const char* kFieldParent = "parent";
const char* kFieldEmerg = "emergency";
const char* kFieldConnected = "connected";
const char* kFieldVideo = "video";
const char* kFieldHold = "holdable";
const char* kFieldActive = "active";
} // namespace

QString TelephonyPlugin::name() const
{
    return QStringLiteral("telephony");
}

void TelephonyPlugin::init(QObject* context)
{
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    loadConfig(context);
    ensureEmergencyFact();
    setupDbus();
    setupTelepathyWatchers();

    if (context)
        context->setProperty("telephonyPlugin", QVariant::fromValue(static_cast<QObject*>(this)));

    QDBusConnection sysBus = QDBusConnection::systemBus();
    m_resourceManager = new QDBusInterface(QStringLiteral("org.maemo.resource.manager"),
                                           QStringLiteral("/org/maemo/resource/manager"),
                                           QStringLiteral("org.maemo.resource.manager"),
                                           sysBus, this);
    if (!m_resourceManager || !m_resourceManager->isValid()) {
        qWarning() << "telephony: resource manager interface invalid";
    }

    qDebug() << "telephony plugin initialized (shim+facts/dbus/resources)" << "bt-ui-kludge:" << m_btUiKludge;
}

void TelephonyPlugin::destroy()
{
    releaseCallResources();

    teardownTelepathyWatchers();
    teardownDbus();

    // Remove exported call facts
    for (auto it = m_calls.begin(); it != m_calls.end(); ++it) {
        removeCallFact(it.value());
    }
    m_calls.clear();

    if (m_factStore && m_emergencyFact) {
        m_factStore->removeFact(m_emergencyFact);
        m_emergencyFact = nullptr;
    }

    delete m_resourceManager;
    m_resourceManager = nullptr;

    qDebug() << "telephony plugin destroyed";
}

void TelephonyPlugin::loadConfig(QObject* context)
{
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();
    if (configFile.isEmpty())
        return;

    QSettings s(configFile, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("Telephony"));
    const QString bt = s.value(QStringLiteral("bt-ui-kludge"), QStringLiteral("no")).toString().trimmed().toLower();
    m_btUiKludge = (bt == QLatin1String("yes") || bt == QLatin1String("true") || bt == QLatin1String("enabled") || bt == QLatin1String("1"));
    s.endGroup();
}

void TelephonyPlugin::setupDbus()
{
    QDBusConnection bus = QDBusConnection::systemBus();

    // Try to register service; may already be owned (e.g. by signaling shim).
    if (!bus.registerService(QStringLiteral("com.nokia.policy"))) {
        qDebug() << "telephony: com.nokia.policy service not registered by us:" << bus.lastError().message();
    }

    // Canonical telephony interface dispatch (OHM-compatible signatures).
    if (!m_telephonyAdaptor)
        m_telephonyAdaptor = new TelephonyPolicyAdaptor(this);
    if (bus.registerVirtualObject(QStringLiteral("/com/nokia/policy/telephony"), m_telephonyAdaptor)) {
        m_telephonyObjectRegistered = true;
    } else {
        qWarning() << "telephony: failed to register /com/nokia/policy/telephony adaptor:" << bus.lastError().message();
        // Fallback to direct object export for in-process/Qt-style callers.
        if (bus.registerObject(QStringLiteral("/com/nokia/policy/telephony"), this,
                               QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
            m_telephonyObjectRegistered = true;
        }
    }

    // Best-effort emergency exposure (canonical path often owned by other plugins in resourced).
    // Keep compatibility slot available in-process regardless.
    if (bus.registerObject(QStringLiteral("/com/nokia/policy/emergency"), this,
                           QDBusConnection::ExportAllSlots)) {
        m_policyObjectRegistered = true;
    }
}

void TelephonyPlugin::teardownDbus()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    if (m_telephonyObjectRegistered) {
        bus.unregisterObject(QStringLiteral("/com/nokia/policy/telephony"));
        m_telephonyObjectRegistered = false;
    }
    if (m_policyObjectRegistered) {
        bus.unregisterObject(QStringLiteral("/com/nokia/policy/emergency"));
        m_policyObjectRegistered = false;
    }
    if (m_telephonyAdaptor) {
        delete m_telephonyAdaptor;
        m_telephonyAdaptor = nullptr;
    }
}

void TelephonyPlugin::ensureEmergencyFact()
{
    if (!m_factStore)
        return;
    m_emergencyFact = m_factStore->getEntry(QString::fromLatin1(kFactEmergency));
    if (!m_emergencyFact) {
        m_emergencyFact = m_factStore->addFact(QString::fromLatin1(kFactEmergency),
                                               {{QString::fromLatin1(kFieldActive), 0},
                                                {QStringLiteral("state"), QStringLiteral("off")}});
    } else {
        if (!m_emergencyFact->hasField(QString::fromLatin1(kFieldActive)))
            m_emergencyFact->setField(QString::fromLatin1(kFieldActive), 0);
        if (!m_emergencyFact->hasField(QStringLiteral("state")))
            m_emergencyFact->setField(QStringLiteral("state"), QStringLiteral("off"));
    }
}

QString TelephonyPlugin::stateName(CallState state)
{
    switch (state) {
    case StateUnknown: return QStringLiteral("unknown");
    case StatePeerHungup: return QStringLiteral("peerhungup");
    case StateLocalHungup: return QStringLiteral("localhungup");
    case StateDisconnected: return QStringLiteral("disconnected");
    case StateCreated: return QStringLiteral("created");
    case StateCallout: return QStringLiteral("callout");
    case StateActive: return QStringLiteral("active");
    case StateOnHold: return QStringLiteral("onhold");
    case StateAutohold: return QStringLiteral("autohold");
    case StateConference: return QStringLiteral("conference");
    case StatePostConference: return QStringLiteral("post_conference");
    }
    return QStringLiteral("unknown");
}

TelephonyPlugin::CallState TelephonyPlugin::stateFromName(const QString& name)
{
    const QString n = name.trimmed().toLower();
    if (n == QLatin1String("peerhungup")) return StatePeerHungup;
    if (n == QLatin1String("localhungup")) return StateLocalHungup;
    if (n == QLatin1String("disconnected")) return StateDisconnected;
    if (n == QLatin1String("created")) return StateCreated;
    if (n == QLatin1String("callout")) return StateCallout;
    if (n == QLatin1String("active")) return StateActive;
    if (n == QLatin1String("onhold")) return StateOnHold;
    if (n == QLatin1String("autohold")) return StateAutohold;
    if (n == QLatin1String("conference")) return StateConference;
    if (n == QLatin1String("post_conference")) return StatePostConference;
    return StateUnknown;
}

QString TelephonyPlugin::dirName(CallDir dir)
{
    switch (dir) {
    case DirIncoming: return QStringLiteral("incoming");
    case DirOutgoing: return QStringLiteral("outgoing");
    default: return QStringLiteral("unknown");
    }
}

TelephonyPlugin::CallInfo* TelephonyPlugin::findCallByPath(const QString& path)
{
    auto it = m_calls.find(path);
    return it == m_calls.end() ? nullptr : &it.value();
}

const TelephonyPlugin::CallInfo* TelephonyPlugin::findCallByPath(const QString& path) const
{
    auto it = m_calls.find(path);
    return it == m_calls.end() ? nullptr : &it.value();
}

TelephonyPlugin::CallInfo* TelephonyPlugin::findCallById(int id)
{
    for (auto it = m_calls.begin(); it != m_calls.end(); ++it) {
        if (it.value().id == id)
            return &it.value();
    }
    return nullptr;
}

bool TelephonyPlugin::hasCallInState(CallState state) const
{
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        if (it.value().state == state)
            return true;
    }
    return false;
}

bool TelephonyPlugin::hasAlertingCall() const
{
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        if (it.value().state == StateCreated && it.value().dir == DirIncoming)
            return true;
    }
    return false;
}

bool TelephonyPlugin::hasActiveCall() const
{
    return hasCallInState(StateActive);
}

int TelephonyPlugin::callCount() const
{
    int n = 0;
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        switch (it.value().state) {
        case StateCreated:
        case StateCallout:
        case StateActive:
        case StateOnHold:
        case StateAutohold:
            ++n;
            break;
        default:
            break;
        }
    }
    return n;
}

void TelephonyPlugin::exportCallFact(CallInfo& call)
{
    if (!m_factStore || call.fact)
        return;

    QVariantMap fields;
    fields.insert(QString::fromLatin1(kFieldPath), call.path);
    fields.insert(QString::fromLatin1(kFieldId), QString::number(call.id));
    fields.insert(QString::fromLatin1(kFieldState), stateName(call.state));
    fields.insert(QString::fromLatin1(kFieldDir), dirName(call.dir));
    fields.insert(QString::fromLatin1(kFieldVideo), call.video ? QStringLiteral("yes") : QStringLiteral("no"));
    fields.insert(QString::fromLatin1(kFieldHold), call.holdable ? QStringLiteral("yes") : QStringLiteral("no"));
    if (call.isConferenceParent)
        fields.insert(QString::fromLatin1(kFieldParent), QString::number(call.id));
    else if (call.parentId > 0)
        fields.insert(QString::fromLatin1(kFieldParent), QString::number(call.parentId));
    if (call.emergency)
        fields.insert(QString::fromLatin1(kFieldEmerg), QStringLiteral("yes"));
    if (call.connected)
        fields.insert(QString::fromLatin1(kFieldConnected), QStringLiteral("yes"));
    if (call.order > 0)
        fields.insert(QString::fromLatin1(kFieldOrder), call.order);

    call.fact = m_factStore->addFact(QString::fromLatin1(kFactCall), fields);
}

void TelephonyPlugin::updateCallFact(CallInfo& call, bool updateState, bool updateDir,
                                     bool updateOrder, bool updateEmerg,
                                     bool updateConnected, bool updateParent,
                                     bool updateVideo)
{
    if (!m_factStore) return;
    if (!call.fact) {
        exportCallFact(call);
        return;
    }

    if (updateState) call.fact->setField(QString::fromLatin1(kFieldState), stateName(call.state));
    if (updateDir) call.fact->setField(QString::fromLatin1(kFieldDir), dirName(call.dir));
    if (updateOrder && call.order > 0) call.fact->setField(QString::fromLatin1(kFieldOrder), call.order);
    if (updateEmerg && call.emergency) call.fact->setField(QString::fromLatin1(kFieldEmerg), QStringLiteral("yes"));
    if (updateConnected && call.connected) call.fact->setField(QString::fromLatin1(kFieldConnected), QStringLiteral("yes"));
    if (updateParent) {
        if (call.isConferenceParent)
            call.fact->setField(QString::fromLatin1(kFieldParent), QString::number(call.id));
        else if (call.parentId > 0)
            call.fact->setField(QString::fromLatin1(kFieldParent), QString::number(call.parentId));
    }
    if (updateVideo)
        call.fact->setField(QString::fromLatin1(kFieldVideo), call.video ? QStringLiteral("yes") : QStringLiteral("no"));

    // Always keep stable identity fields in sync
    call.fact->setField(QString::fromLatin1(kFieldPath), call.path);
    call.fact->setField(QString::fromLatin1(kFieldId), QString::number(call.id));
    call.fact->setField(QString::fromLatin1(kFieldHold), call.holdable ? QStringLiteral("yes") : QStringLiteral("no"));
}

void TelephonyPlugin::removeCallFact(CallInfo& call)
{
    if (m_factStore && call.fact) {
        m_factStore->removeFact(call.fact);
        call.fact = nullptr;
    }
}

int TelephonyPlugin::registerCall(const QString& path, const QString& name, const QString& peer,
                                  bool incoming, bool emergency, bool conference, bool holdable)
{
    if (path.isEmpty())
        return -1;
    if (m_calls.contains(path))
        return m_calls[path].id;

    CallInfo call;
    call.id = m_nextCallId++;
    call.path = path;
    call.name = name;
    call.peer = peer;
    call.dir = incoming ? DirIncoming : DirOutgoing;
    call.state = StateCreated;
    call.emergency = emergency;
    call.holdable = holdable;
    call.isConferenceParent = conference;
    if (conference) call.parentId = call.id;

    exportCallFact(call);
    m_calls.insert(path, call);
    updateResourceControl();
    qDebug() << "telephony: registered call" << call.id << path << dirName(call.dir);
    return call.id;
}

void TelephonyPlugin::publishCallAction(int callId, const QString& action)
{
    if (!m_factStore || callId <= 0 || action.isEmpty())
        return;

    // Publish a transient/replaceable action fact for observers (OHM exposed
    // com.nokia.policy.call_action facts produced by policy decisions).
    const QString factName = QString::fromLatin1(kFactActions);
    QVariantMap fields;
    fields.insert(QString::number(callId), action);
    if (FactEntry* e = m_factStore->getEntry(factName)) {
        e->setField(QString::number(callId), action);
    } else {
        m_factStore->addFact(factName, fields);
    }
}

bool TelephonyPlugin::needsAudioResources() const
{
    if (m_emergencyOn)
        return true;
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        const CallInfo& c = it.value();
        switch (c.state) {
        case StateActive:
        case StateOnHold:
        case StateAutohold:
        case StateCallout:
            return true;
        case StateCreated:
            // Outgoing call setup and alerting paths typically need audio routing/resources.
            if (c.dir == DirOutgoing)
                return true;
            break;
        case StatePeerHungup:
            if (c.dir == DirOutgoing || (c.dir == DirIncoming && c.connected))
                return true;
            break;
        default:
            break;
        }
    }
    return false;
}

bool TelephonyPlugin::needsVideoResources() const
{
    for (auto it = m_calls.constBegin(); it != m_calls.constEnd(); ++it) {
        if (it.value().video)
            return true;
    }
    return false;
}

void TelephonyPlugin::updateCallResourceSet(bool withVideo)
{
    if (!m_resourceManager || !m_resourceManager->isValid() || m_callClientId == 0)
        return;
    // update(type,id,reqno,mandatory,optional,share,mask,klass,mode,priority)
    const uint mandatory = withVideo ? 0x7u : 0x5u; // AudioPlayback|VideoPlayback|AudioCapture vs AudioPlayback|AudioCapture
    const uint optional = 0u;
    QDBusMessage reply = m_resourceManager->call(QStringLiteral("update"),
                                                 0, m_callClientId, ++m_resReqno,
                                                 mandatory, optional, 0u, 0u,
                                                 QStringLiteral("call"), QStringLiteral("auto"), 50u);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "telephony: resource update failed:" << reply.errorMessage();
    } else {
        m_callResourcesVideo = withVideo;
    }
}

void TelephonyPlugin::acquireCallResources(bool withVideo)
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;

    const uint mandatory = withVideo ? 0x7u : 0x5u;
    if (m_callClientId == 0) {
        QDBusReply<QVariantList> reply = m_resourceManager->call(QStringLiteral("register"),
            1, 0u, ++m_resReqno, mandatory, 0u, 0u, 0u,
            QStringLiteral("call"), QStringLiteral("auto"), 50u);
        if (!reply.isValid() || reply.value().size() < 2) {
            qWarning() << "telephony: call resource register failed";
            return;
        }
        m_callClientId = reply.value().at(1).toUInt();
        m_callResourcesVideo = withVideo;
    } else if (m_callResourcesVideo != withVideo) {
        updateCallResourceSet(withVideo);
    }

    if (!m_callResourcesAcquired && m_callClientId != 0) {
        QDBusMessage acqReply = m_resourceManager->call(QStringLiteral("acquire"), 3, m_callClientId, ++m_resReqno);
        if (acqReply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "telephony: call resource acquire failed:" << acqReply.errorMessage();
        } else {
            m_callResourcesAcquired = true;
            qDebug() << "telephony: acquired call resources" << (withVideo ? "(audio+video)" : "(audio)");
        }
    }
}

void TelephonyPlugin::releaseCallResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid() || m_callClientId == 0)
        return;

    if (m_callResourcesAcquired) {
        QDBusMessage rel = m_resourceManager->call(QStringLiteral("release"), 0, m_callClientId, ++m_resReqno);
        if (rel.type() == QDBusMessage::ErrorMessage)
            qWarning() << "telephony: call resource release failed:" << rel.errorMessage();
        m_callResourcesAcquired = false;
    }
    QDBusMessage unreg = m_resourceManager->call(QStringLiteral("unregister"), 0, m_callClientId, ++m_resReqno);
    if (unreg.type() == QDBusMessage::ErrorMessage)
        qWarning() << "telephony: call resource unregister failed:" << unreg.errorMessage();
    m_callClientId = 0;
    m_callResourcesVideo = false;
    qDebug() << "telephony: released call resources";
}

void TelephonyPlugin::updateResourceControl()
{
    const bool needAudio = needsAudioResources();
    const bool needVideo = needsVideoResources();
    if (!needAudio) {
        releaseCallResources();
        return;
    }
    acquireCallResources(needVideo);
}

void TelephonyPlugin::applyPolicy(const QString& path, CallState requestedState)
{
    CallInfo* call = findCallByPath(path);
    if (!call)
        return;

    // Simplified C++ approximation of telephony.pl rules (no dres).
    if (requestedState == StateOnHold) {
        publishCallAction(call->id, QStringLiteral("onhold"));
        call->state = StateOnHold;
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        updateResourceControl();
        return;
    }

    if (requestedState == StateDisconnected) {
        publishCallAction(call->id, QStringLiteral("disconnected"));
        call->state = StateDisconnected;
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        removeCallFact(*call);
        m_calls.remove(path);
        updateResourceControl();
        return;
    }

    if (requestedState == StateCreated) {
        if (!hasAlertingCall() && callCount() < 2) {
            publishCallAction(call->id, QStringLiteral("created"));
            call->state = StateCreated;
        } else {
            publishCallAction(call->id, QStringLiteral("disconnected"));
            call->state = StateDisconnected;
        }
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        if (call->state == StateDisconnected) {
            removeCallFact(*call);
            m_calls.remove(path);
        }
        updateResourceControl();
        return;
    }

    if (requestedState == StateActive) {
        if (!hasActiveCall()) {
            publishCallAction(call->id, QStringLiteral("active"));
            call->state = StateActive;
            call->connected = true;
            call->order = 0;
            updateCallFact(*call, true, false, true, false, true);
            emit callStateChanged(path, stateName(call->state));
            updateResourceControl();
            return;
        }
        // Put existing active calls on hold first, then activate requested (OHM policy).
        for (auto it = m_calls.begin(); it != m_calls.end(); ++it) {
            if (it.key() == path) continue;
            if (it.value().state == StateActive) {
                publishCallAction(it.value().id, QStringLiteral("onhold"));
                it.value().order = m_holdOrder++;
                it.value().state = StateOnHold; // autohold in OHM depends on action; keep onhold fact state
                updateCallFact(it.value(), true, false, true, false, false);
                emit callStateChanged(it.key(), stateName(it.value().state));
            }
        }
        publishCallAction(call->id, QStringLiteral("active"));
        call->state = StateActive;
        call->connected = true;
        call->order = 0;
        updateCallFact(*call, true, false, true, false, true);
        emit callStateChanged(path, stateName(call->state));
        updateResourceControl();
        return;
    }

    // Unknown/other -> reject/disconnect
    publishCallAction(call->id, QStringLiteral("disconnected"));
    call->state = StateDisconnected;
    updateCallFact(*call);
    emit callStateChanged(path, stateName(call->state));
    removeCallFact(*call);
    m_calls.remove(path);
    updateResourceControl();
}

bool TelephonyPlugin::call_request(const QString& path, bool incoming, int n)
{
    Q_UNUSED(n);
    if (path.isEmpty())
        return false;

    CallInfo* call = findCallByPath(path);
    if (!call) {
        registerCall(path, QString(), QString(), incoming, false, false, true);
        call = findCallByPath(path);
        if (!call)
            return false;
    } else {
        call->dir = incoming ? DirIncoming : DirOutgoing;
    }

    // OHM policy applies to requested state (created for new call requests).
    applyPolicy(path, StateCreated);
    call = findCallByPath(path);
    if (!call)
        return false;
    // Outgoing calls may be represented as callout in OHM-compatible state naming.
    if (!incoming && call->state == StateCreated) {
        call->state = StateCallout;
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        updateResourceControl();
    }
    return (call->state == StateCreated || call->state == StateCallout);
}

bool TelephonyPlugin::RequestAccept(const QString& path)
{
    CallInfo* call = findCallByPath(path);
    if (!call)
        return false;
    publishCallAction(call->id, QStringLiteral("active"));
    applyPolicy(path, StateActive);
    call = findCallByPath(path);
    return call && call->state == StateActive;
}

bool TelephonyPlugin::RequestAccept(const QString& manager, const QString& path)
{
    Q_UNUSED(manager);
    return RequestAccept(path);
}

bool TelephonyPlugin::RequestHold(const QString& path, bool hold)
{
    CallInfo* call = findCallByPath(path);
    if (!call)
        return false;
    if (hold) {
        call->order = 0;
    }
    publishCallAction(call->id, hold ? QStringLiteral("onhold") : QStringLiteral("active"));
    applyPolicy(path, hold ? StateOnHold : StateActive);
    call = findCallByPath(path);
    return call && ((hold && (call->state == StateOnHold || call->state == StateAutohold)) || (!hold && call->state == StateActive));
}

bool TelephonyPlugin::RequestHold(const QString& owner, const QString& path, bool hold)
{
    Q_UNUSED(owner);
    return RequestHold(path, hold);
}

bool TelephonyPlugin::emergency_call_active(bool active)
{
    m_emergencyOn = active;
    ensureEmergencyFact();
    if (m_emergencyFact) {
        m_emergencyFact->setField(QString::fromLatin1(kFieldActive), active ? 1 : 0);
        m_emergencyFact->setField(QStringLiteral("state"), active ? QStringLiteral("active") : QStringLiteral("off"));
    }
    updateResourceControl();
    qDebug() << "telephony: emergency_call_active" << active;
    return true;
}

bool TelephonyPlugin::updateCallState(const QString& path, const QString& state)
{
    CallInfo* call = findCallByPath(path);
    if (!call)
        return false;
    const CallState st = stateFromName(state);
    if (st == StateDisconnected || st == StatePeerHungup || st == StateLocalHungup) {
        call->state = st;
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        updateResourceControl();
        // On disconnected states, keep fact briefly? OHM deletes on unregister in many cases;
        // provide explicit endCall for removal, but update state fact.
        return true;
    }
    call->state = st;
    if (st == StateActive)
        call->connected = true;
    updateCallFact(*call, true, false, true, false, st == StateActive);
    emit callStateChanged(path, stateName(call->state));
    updateResourceControl();
    return true;
}

bool TelephonyPlugin::endCall(const QString& path, const QString& reason)
{
    Q_UNUSED(reason);
    CallInfo* call = findCallByPath(path);
    if (!call)
        return false;
    removeCallFact(*call);
    m_calls.remove(path);
    updateResourceControl();
    qDebug() << "telephony: ended call" << path;
    return true;
}

void TelephonyPlugin::setupTelepathyWatchers()
{
    // Best-effort groundwork: observe Telepathy channel lifecycle/state signals.
    // Full channel/property/member handling is not implemented yet.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;

    bool ok = false;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Connection"),
                     QStringLiteral("NewChannel"), this, SLOT(onTpNewChannel(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Connection.Interface.Requests"),
                     QStringLiteral("NewChannels"), this, SLOT(onTpNewChannels(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel"),
                     QStringLiteral("Closed"), this, SLOT(onTpChannelClosed(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Group"),
                     QStringLiteral("MembersChanged"), this, SLOT(onTpMembersChanged(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Hold"),
                     QStringLiteral("HoldStateChanged"), this, SLOT(onTpHoldStateChanged(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.CallState"),
                     QStringLiteral("CallStateChanged"), this, SLOT(onTpCallStateChanged(QDBusMessage))) || ok;
    ok = bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.DBus.Properties"),
                     QStringLiteral("PropertiesChanged"), this, SLOT(onTpPropertiesChanged(QDBusMessage))) || ok;
    m_tpWatchersConnected = ok;
    if (ok)
        qDebug() << "telephony: Telepathy session-bus watchers connected (stub+state)";
}

void TelephonyPlugin::teardownTelepathyWatchers()
{
    if (!m_tpWatchersConnected)
        return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Connection"),
                       QStringLiteral("NewChannel"), this, SLOT(onTpNewChannel(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Connection.Interface.Requests"),
                       QStringLiteral("NewChannels"), this, SLOT(onTpNewChannels(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel"),
                       QStringLiteral("Closed"), this, SLOT(onTpChannelClosed(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Group"),
                       QStringLiteral("MembersChanged"), this, SLOT(onTpMembersChanged(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Hold"),
                       QStringLiteral("HoldStateChanged"), this, SLOT(onTpHoldStateChanged(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.CallState"),
                       QStringLiteral("CallStateChanged"), this, SLOT(onTpCallStateChanged(QDBusMessage)));
        bus.disconnect(QString(), QString(), QStringLiteral("org.freedesktop.DBus.Properties"),
                       QStringLiteral("PropertiesChanged"), this, SLOT(onTpPropertiesChanged(QDBusMessage)));
    }
    m_tpWatchersConnected = false;
}

static QString variantToStringish(const QVariant& v)
{
    if (v.canConvert<QDBusVariant>())
        return variantToStringish(v.value<QDBusVariant>().variant());
    if (v.canConvert<QDBusObjectPath>())
        return v.value<QDBusObjectPath>().path();
    return v.toString();
}

void TelephonyPlugin::handleTelepathyChannel(const QString& channelPath, const QString& service, const QVariantMap& properties)
{
    if (channelPath.isEmpty())
        return;

    // Heuristic: only track likely call/media channels.
    const QString channelType = variantToStringish(properties.value(QStringLiteral("org.freedesktop.Telepathy.Channel.ChannelType")));
    const QStringList interfaces = properties.value(QStringLiteral("org.freedesktop.Telepathy.Channel.Interfaces")).toStringList();
    const bool conference = channelType.contains(QLatin1String("Conference"), Qt::CaseInsensitive)
        || interfaces.contains(QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Conference"))
        || interfaces.contains(QStringLiteral("org.freedesktop.Telepathy.Channel.Interface.Conference.DRAFT"));

    if (!channelType.contains(QLatin1String("StreamedMedia")) &&
        !channelType.contains(QLatin1String("Call1")) &&
        !channelType.contains(QLatin1String("Call")) && !conference) {
        // Still allow if path looks like telephony call.
        if (!channelPath.contains(QLatin1String("/Channel")))
            return;
    }

    const bool requested = properties.value(QStringLiteral("org.freedesktop.Telepathy.Channel.Requested"), false).toBool();
    const QString initiator = variantToStringish(properties.value(QStringLiteral("org.freedesktop.Telepathy.Channel.InitiatorID")));
    const QString target = variantToStringish(properties.value(QStringLiteral("org.freedesktop.Telepathy.Channel.TargetID")));
    const bool emergency = properties.contains(QStringLiteral("com.nokia.Telepathy.Channel.Interface.Emergency.InitialEmergencyService")) ||
                           properties.contains(QStringLiteral("com.nokia.Telepathy.Channel.Interface.Emergency.EmergencyService"));

    const bool incoming = !requested; // approximation
    CallInfo* call = findCallByPath(channelPath);
    if (!call) {
        registerCall(channelPath, service, target.isEmpty() ? initiator : target, incoming, emergency, conference, true);
        call = findCallByPath(channelPath);
        if (!call)
            return;
        // Outgoing requested calls are typically in callout/created state.
        if (conference) {
            call->state = StateConference;
        } else if (requested) {
            call->dir = DirOutgoing;
            call->state = StateCallout;
        } else {
            call->dir = DirIncoming;
            call->state = StateCreated;
        }
        if (call->isConferenceParent)
            call->parentId = call->id;
        updateCallFact(*call, true, true, false, call->emergency, false, call->isConferenceParent || call->parentId > 0);
        updateResourceControl();
        emit callStateChanged(channelPath, stateName(call->state));
        qDebug() << "telephony: tracked TP channel" << channelPath << "type" << channelType << "incoming" << incoming << "conference" << conference;
    } else {
        // Refresh known metadata.
        if (!service.isEmpty()) call->name = service;
        if (!target.isEmpty() || !initiator.isEmpty()) call->peer = target.isEmpty() ? initiator : target;
        if (emergency) call->emergency = true;
        if (conference) {
            call->isConferenceParent = true;
            call->parentId = call->id;
            if (call->state != StateDisconnected)
                call->state = StateConference;
        }
        updateCallFact(*call, true, true, false, call->emergency, false, call->isConferenceParent || call->parentId > 0);
    }
}

void TelephonyPlugin::onTpNewChannel(const QDBusMessage& message)
{
    qDebug() << "telephony: TP NewChannel" << message.service() << message.path() << message.arguments();
    const QVariantList args = message.arguments();
    if (args.isEmpty())
        return;

    // NewChannel(o,u,u,u,b): first arg is channel object path.
    QString channelPath;
    if (args.value(0).canConvert<QDBusObjectPath>())
        channelPath = args.value(0).value<QDBusObjectPath>().path();
    else
        channelPath = args.value(0).toString();
    if (channelPath.isEmpty())
        return;

    QVariantMap props;
    // Limited info available in legacy signal; register with defaults.
    handleTelepathyChannel(channelPath, message.service(), props);
}

void TelephonyPlugin::onTpNewChannels(const QDBusMessage& message)
{
    qDebug() << "telephony: TP NewChannels" << message.service() << message.path() << message.arguments();
    const QVariantList args = message.arguments();
    if (args.isEmpty())
        return;

    // NewChannels(a(oa{sv})): parse first arg as QDBusArgument.
    const QVariant& first = args.value(0);
    if (first.canConvert<QDBusArgument>()) {
        const QDBusArgument arr = first.value<QDBusArgument>();
        arr.beginArray();
        while (!arr.atEnd()) {
            QString path;
            QVariantMap props;
            arr.beginStructure();
            QDBusObjectPath objPath;
            arr >> objPath;
            path = objPath.path();
            // Read a{sv} properties manually for robustness.
            arr.beginMap();
            while (!arr.atEnd()) {
                QString key;
                QVariant value;
                arr.beginMapEntry();
                arr >> key >> value;
                arr.endMapEntry();
                props.insert(key, value);
            }
            arr.endMap();
            arr.endStructure();
            handleTelepathyChannel(path, message.service(), props);
        }
        arr.endArray();
        return;
    }

    // Fallback for demarshalled representations.
    if (first.canConvert<QVariantList>()) {
        const QVariantList channels = first.toList();
        for (const QVariant& ch : channels) {
            QString path;
            QVariantMap props;
            if (ch.canConvert<QDBusArgument>()) {
                const QDBusArgument st = ch.value<QDBusArgument>();
                st.beginStructure();
                QDBusObjectPath objPath;
                st >> objPath >> props;
                st.endStructure();
                path = objPath.path();
            }
            if (!path.isEmpty()) {
                handleTelepathyChannel(path, message.service(), props);
                requestChannelProperties(message.service(), path);
            }
        }
    }
}

void TelephonyPlugin::ensureCallKnown(const QString& path, const QString& service)
{
    if (path.isEmpty())
        return;
    if (findCallByPath(path))
        return;
    // Unknown channel seen from state signal; register conservatively and try to enrich.
    registerCall(path, service, QString(), true, false, false, true);
    if (!service.isEmpty())
        requestChannelProperties(service, path);
}

void TelephonyPlugin::requestChannelProperties(const QString& service, const QString& path)
{
    if (service.isEmpty() || path.isEmpty())
        return;
    QDBusInterface props(service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
                         QDBusConnection::sessionBus());
    if (!props.isValid())
        return;

    QDBusPendingCall call = props.asyncCall(QStringLiteral("GetAll"),
                                            QStringLiteral("org.freedesktop.Telepathy.Channel"));
    QDBusPendingCallWatcher* watcher = new QDBusPendingCallWatcher(call, this);
    watcher->setProperty("tpService", service);
    watcher->setProperty("tpPath", path);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &TelephonyPlugin::onChannelPropertiesFetched);
}

void TelephonyPlugin::onChannelPropertiesFetched()
{
    QDBusPendingCallWatcher* watcher = qobject_cast<QDBusPendingCallWatcher*>(sender());
    if (!watcher)
        return;
    const QString service = watcher->property("tpService").toString();
    const QString path = watcher->property("tpPath").toString();
    watcher->deleteLater();

    QDBusPendingReply<QVariantMap> reply = *watcher;
    if (!reply.isValid()) {
        // Try Call1 interface properties as fallback.
        QDBusInterface props(service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
                             QDBusConnection::sessionBus());
        if (props.isValid()) {
            QDBusPendingCall call = props.asyncCall(QStringLiteral("GetAll"),
                                                    QStringLiteral("org.freedesktop.Telepathy.Channel.Type.Call1"));
            QDBusPendingCallWatcher* w2 = new QDBusPendingCallWatcher(call, this);
            w2->setProperty("tpService", service);
            w2->setProperty("tpPath", path);
            w2->setProperty("call1Fallback", true);
            connect(w2, &QDBusPendingCallWatcher::finished, this, [this, w2, service, path]() {
                QDBusPendingReply<QVariantMap> r = *w2;
                w2->deleteLater();
                if (r.isValid())
                    handleTelepathyChannel(path, service, r.value());
            });
        }
        return;
    }

    QVariantMap props = reply.value();
    // Also try to get Interfaces property-derived info not in Channel interface; merge minimal hints.
    handleTelepathyChannel(path, service, props);
}

void TelephonyPlugin::onTpChannelClosed(const QDBusMessage& message)
{
    qDebug() << "telephony: TP Channel Closed" << message.service() << message.path();
    const QString path = message.path();
    CallInfo* call = findCallByPath(path);
    if (call) {
        call->state = StateDisconnected;
        updateCallFact(*call);
        emit callStateChanged(path, stateName(call->state));
        endCall(path, QStringLiteral("closed"));
    }
}

static int variantArraySize(const QVariant& v)
{
    if (v.canConvert<QDBusArgument>()) {
        const QDBusArgument a = v.value<QDBusArgument>();
        // Try to iterate as array of uint32 (au)
        a.beginArray();
        int n = 0;
        while (!a.atEnd()) {
            quint32 tmp = 0;
            a >> tmp;
            ++n;
        }
        a.endArray();
        return n;
    }
    if (v.canConvert<QVariantList>())
        return v.toList().size();
    return 0;
}

void TelephonyPlugin::onTpMembersChanged(const QDBusMessage& message)
{
    const QString path = message.path();
    qDebug() << "telephony: TP MembersChanged" << message.service() << path << message.arguments();
    ensureCallKnown(path, message.service());
    CallInfo* call = findCallByPath(path);
    if (!call)
        return;

    const QVariantList args = message.arguments();
    const int added = args.size() > 0 ? variantArraySize(args[0]) : 0;
    const int removed = args.size() > 1 ? variantArraySize(args[1]) : 0;
    const int localPending = args.size() > 2 ? variantArraySize(args[2]) : 0;
    const int remotePending = args.size() > 3 ? variantArraySize(args[3]) : 0;
    const uint reason = args.size() > 5 ? args[5].toUInt() : 0;

    // Heuristics:
    // - Added/local/remote pending members during setup often indicate progress/connection.
    // - Removed members with certain reasons can indicate hangup/end.
    if ((added > 0 || (localPending == 0 && remotePending == 0 && call->state != StateActive && removed == 0)) &&
        (call->state == StateCreated || call->state == StateCallout)) {
        // Conservative promotion to active when we see member activity.
        if (added > 0 || call->connected) {
            call->state = StateActive;
            call->connected = true;
        }
    } else if (added > 0 && (call->state == StateCreated || call->state == StateCallout || call->state == StateOnHold || call->state == StateAutohold)) {
        call->state = StateActive;
        call->connected = true;
    }

    if (removed > 0 && added == 0) {
        // TP disconnect/member-remove reasons (subset): 8=no answer, 1=offline, 6=error, 2=kicked, 10=denied, 3=busy
        if (reason == 8u || reason == 1u || reason == 6u || reason == 10u) {
            call->state = StatePeerHungup;
        } else if (reason == 3u) {
            // busy - treat as disconnected locally-ish outcome; keep simple
            call->state = StateDisconnected;
        } else if (reason != 0u && call->connected) {
            // Other non-none reasons after connection likely end.
            call->state = StatePeerHungup;
        }
    }

    updateCallFact(*call, true, false, false, false, call->connected);
    emit callStateChanged(path, stateName(call->state));
    updateResourceControl();
}

void TelephonyPlugin::onTpHoldStateChanged(const QDBusMessage& message)
{
    const QString path = message.path();
    qDebug() << "telephony: TP HoldStateChanged (stub)" << message.service() << path << message.arguments();
    ensureCallKnown(path, message.service());
    CallInfo* call = findCallByPath(path);
    if (!call)
        return;

    const QVariantList args = message.arguments();
    // TP hold states: 0=Unheld,1=Held,2=Pending Hold,3=Pending Unhold
    const uint holdState = args.isEmpty() ? 0u : args.value(0).toUInt();
    if (holdState == 1u || holdState == 2u) {
        call->state = StateOnHold;
    } else if (holdState == 0u || holdState == 3u) {
        if (call->connected)
            call->state = StateActive;
        else if (call->dir == DirOutgoing)
            call->state = StateCallout;
        else
            call->state = StateCreated;
    }
    updateCallFact(*call);
    emit callStateChanged(path, stateName(call->state));
    updateResourceControl();
}

void TelephonyPlugin::onTpCallStateChanged(const QDBusMessage& message)
{
    const QString path = message.path();
    qDebug() << "telephony: TP CallStateChanged" << message.service() << path << message.arguments();
    ensureCallKnown(path, message.service());
    CallInfo* call = findCallByPath(path);
    if (!call)
        return;

    const QVariantList args = message.arguments();
    if (args.isEmpty())
        return;

    // Best-effort handling for common forms:
    // - StreamedMedia/legacy flags-style uint: 0x04 held, 0x20 in progress, 0x01 ringing.
    // - Some implementations may pass (state, flags, ...).
    bool changed = false;
    for (const QVariant& arg : args) {
        bool ok = false;
        const uint v = arg.toUInt(&ok);
        if (!ok)
            continue;
        if (v & 0x04u) { // held
            call->state = StateOnHold;
            changed = true;
            break;
        }
        if (v & 0x20u) { // in progress
            if (call->state != StateOnHold && call->state != StateAutohold) {
                call->state = StateActive;
                call->connected = true;
                changed = true;
            }
            break;
        }
        if (v & 0x01u) { // ringing/queued-ish indication
            if (call->state == StateUnknown)
                call->state = StateCreated;
            changed = true;
            break;
        }
    }

    if (changed) {
        updateCallFact(*call, true, false, false, false, call->connected);
        emit callStateChanged(path, stateName(call->state));
        updateResourceControl();
    } else {
        updateCallFact(*call);
    }
}

void TelephonyPlugin::onTpPropertiesChanged(const QDBusMessage& message)
{
    const QString path = message.path();
    const QVariantList args = message.arguments();
    if (args.size() < 2)
        return;

    const QString iface = args.value(0).toString();
    QVariantMap changed;
    if (args.value(1).canConvert<QVariantMap>()) {
        changed = args.value(1).toMap();
    } else if (args.value(1).canConvert<QDBusArgument>()) {
        // Try to demarshal a{sv}
        const QDBusArgument mapArg = args.value(1).value<QDBusArgument>();
        mapArg.beginMap();
        while (!mapArg.atEnd()) {
            QString key;
            QVariant value;
            mapArg.beginMapEntry();
            mapArg >> key >> value;
            mapArg.endMapEntry();
            changed.insert(key, value);
        }
        mapArg.endMap();
    }

    if (changed.isEmpty())
        return;

    // Only react to likely call/channel property changes.
    if (!iface.startsWith(QLatin1String("org.freedesktop.Telepathy.Channel")) &&
        !iface.startsWith(QLatin1String("com.nokia.Telepathy")) &&
        !iface.contains(QLatin1String("Call")))
        return;

    qDebug() << "telephony: TP PropertiesChanged" << iface << path << changed.keys();
    ensureCallKnown(path, message.service());

    if (iface.contains(QLatin1String("Hold")) && changed.contains(QStringLiteral("HoldState"))) {
        const uint holdState = changed.value(QStringLiteral("HoldState")).toUInt();
        CallInfo* call = findCallByPath(path);
        if (call) {
            if (holdState == 1u || holdState == 2u) call->state = StateOnHold;
            else if (call->connected) call->state = StateActive;
            updateCallFact(*call);
            emit callStateChanged(path, stateName(call->state));
            updateResourceControl();
        }
    }
}

QVariantMap TelephonyPlugin::getCall(const QString& path) const
{
    QVariantMap m;
    const CallInfo* c = findCallByPath(path);
    if (!c)
        return m;
    m.insert(QString::fromLatin1(kFieldId), c->id);
    m.insert(QString::fromLatin1(kFieldPath), c->path);
    m.insert(QString::fromLatin1(kFieldState), stateName(c->state));
    m.insert(QString::fromLatin1(kFieldDir), dirName(c->dir));
    m.insert(QString::fromLatin1(kFieldEmerg), c->emergency);
    m.insert(QString::fromLatin1(kFieldConnected), c->connected);
    m.insert(QString::fromLatin1(kFieldHold), c->holdable);
    m.insert(QString::fromLatin1(kFieldVideo), c->video);
    m.insert(QString::fromLatin1(kFieldOrder), c->order);
    return m;
}
