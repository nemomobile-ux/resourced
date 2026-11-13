/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM media plugin (D-Bus/behavior compatibility oriented).
 */

#include "media.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDebug>

namespace {
const char* kServiceName = "org.maemo.Playback.Manager";
const char* kObjectPath = "/org/maemo/Playback/Manager";
const char* kInterface = "org.maemo.Playback.Manager";

const char* kPolicyPath = "/com/nokia/policy/decision";
const char* kPolicyInterface = "com.nokia.policy";
const char* kStreamInfoSignal = "stream_info";
}

QString MediaPlugin::name() const
{
    return QStringLiteral("media");
}

void MediaPlugin::init(QObject* context)
{
    Q_UNUSED(context);

    QDBusConnection sysBus = QDBusConnection::systemBus();

    // Expose OHM-compatible Playback.Manager API on system bus for resourced environment.
    // (OHM used session bus with session notifications; session-bus integration can be added separately.)
    if (!sysBus.registerService(QString::fromLatin1(kServiceName))) {
        qWarning() << "media: cannot register service" << kServiceName << ":" << sysBus.lastError().message();
    }
    if (!sysBus.registerObject(QString::fromLatin1(kObjectPath), this,
                               QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "media: cannot register object" << kObjectPath << ":" << sysBus.lastError().message();
    } else {
        qDebug() << "media plugin initialized (Playback.Manager API)";
    }

    m_resourceManager = new QDBusInterface(QStringLiteral("org.maemo.resource.manager"),
                                           QStringLiteral("/org/maemo/resource/manager"),
                                           QStringLiteral("org.maemo.resource.manager"),
                                           sysBus, this);

    if (!m_resourceManager || !m_resourceManager->isValid()) {
        qWarning() << "media: resource manager interface invalid:" << (m_resourceManager ? m_resourceManager->lastError().message() : QStringLiteral("null"));
    } else {
        acquireResources();
    }
}

void MediaPlugin::destroy()
{
    releaseResources();

    delete m_resourceManager;
    m_resourceManager = nullptr;

    QDBusConnection sysBus = QDBusConnection::systemBus();
    sysBus.unregisterObject(QString::fromLatin1(kObjectPath));
    sysBus.unregisterService(QString::fromLatin1(kServiceName));
    qDebug() << "media plugin destroyed";
}

void MediaPlugin::acquireResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;

    const QStringList groups = {QStringLiteral("ringtone"), QStringLiteral("alarm")};
    for (const QString& group : groups) {
        QDBusReply<QVariantList> reply = m_resourceManager->call(QStringLiteral("register"),
            1, 0, ++m_reqno, 1u, 0u, 0u, 0u, QStringLiteral("plugin/media"), group, 50u);

        if (!reply.isValid()) {
            qWarning() << "media: register failed for" << group << reply.error().message();
            continue;
        }

        QVariantList args = reply.value();
        if (args.size() < 2) {
            qWarning() << "media: invalid register reply for" << group;
            continue;
        }

        uint clientId = args[1].toUInt();
        m_clientIds.append(clientId);
        qDebug() << "media: registered client id" << clientId << "for" << group;

        QDBusMessage acqReply = m_resourceManager->call(QStringLiteral("acquire"), 3, clientId, ++m_reqno);
        if (acqReply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: acquire failed for" << group << acqReply.errorMessage();
        } else {
            qDebug() << "media: acquire requested for" << group;
        }
    }
}

void MediaPlugin::releaseResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;

    for (uint clientId : m_clientIds) {
        QDBusMessage reply = m_resourceManager->call(QStringLiteral("release"), 0, clientId, ++m_reqno);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: release failed:" << reply.errorMessage();
        }

        QDBusMessage unreg = m_resourceManager->call(QStringLiteral("unregister"), 0, clientId, ++m_reqno);
        if (unreg.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: unregister failed:" << unreg.errorMessage();
        }
    }

    m_clientIds.clear();
}

void MediaPlugin::RequestPrivacyOverride(bool value)
{
    m_privacy = value;
    qDebug() << "media: RequestPrivacyOverride" << value;
    emit PrivacyOverride(value);
}

void MediaPlugin::RequestBluetoothOverride(bool value)
{
    m_bluetooth = value;
    qDebug() << "media: RequestBluetoothOverride" << value;
    emit BluetoothOverride(value);
}

void MediaPlugin::RequestMute(bool value)
{
    m_muted = value;
    qDebug() << "media: RequestMute" << value;
    emit Mute(value);
}

void MediaPlugin::GetPrivacyOverride()
{
    // OHM returned success/error based on policy query; reply contains no args.
    // State is available via PrivacyOverride signal/query behavior in clients.
    Q_UNUSED(m_privacy);
}

void MediaPlugin::GetBluetoothOverride()
{
    Q_UNUSED(m_bluetooth);
}

void MediaPlugin::GetMute()
{
    Q_UNUSED(m_muted);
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
    RequestBluetoothOverride(value != 0);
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
    return m_bluetooth ? 1 : 0;
}

void MediaPlugin::sendStreamInfo(const QString& oper, const QString& group, const QString& appId,
                                 const QString& prop, const QString& method, const QString& arg)
{
    QDBusMessage msg = QDBusMessage::createSignal(QString::fromLatin1(kPolicyPath),
                                                  QString::fromLatin1(kPolicyInterface),
                                                  QString::fromLatin1(kStreamInfoSignal));
    msg << oper << group << appId << prop << method << arg;

    QDBusConnection sysBus = QDBusConnection::systemBus();
    if (!sysBus.send(msg))
        qWarning() << "media: failed to send stream_info signal";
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

void MediaPlugin::applyStateSignals(bool sendNow)
{
    Q_UNUSED(sendNow);
    emit PrivacyOverride(m_privacy);
    emit BluetoothOverride(m_bluetooth);
    emit Mute(m_muted);
}
