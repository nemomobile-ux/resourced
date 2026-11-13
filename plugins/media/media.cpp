/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM media plugin (phase 1: D-Bus override signals).
 */

#include "media.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDebug>

QString MediaPlugin::name() const
{
    return QStringLiteral("media");
}

void MediaPlugin::init(QObject* context)
{
    Q_UNUSED(context);

    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.registerService("org.maemo.media")) {
        qWarning() << "media: cannot register service:" << bus.lastError().message();
    }
    if (!bus.registerObject("/org/maemo/media", this, QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "media: cannot register object:" << bus.lastError().message();
    } else {
        qDebug() << "media plugin initialized";
    }

    m_resourceManager = new QDBusInterface("org.maemo.resource.manager",
                                          "/org/maemo/resource/manager",
                                          "org.maemo.resource.manager",
                                          bus, this);

    if (!m_resourceManager || !m_resourceManager->isValid()) {
        qWarning() << "media: resource manager interface invalid:" << (m_resourceManager ? m_resourceManager->lastError().message() : "null");
    } else {
        acquireResources();
    }
}

void MediaPlugin::destroy()
{
    releaseResources();

    delete m_resourceManager;
    m_resourceManager = nullptr;

    QDBusConnection bus = QDBusConnection::systemBus();
    bus.unregisterObject("/org/maemo/media");
    bus.unregisterService("org.maemo.media");
    qDebug() << "media plugin destroyed";
}

void MediaPlugin::acquireResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;

    const QStringList groups = {QStringLiteral("ringtone"), QStringLiteral("alarm")};
    uint id = 1;
    for (const QString& group : groups) {
        QDBusReply<QVariantList> reply = m_resourceManager->call("register",
            1, 0, ++m_reqno, 1u, 0u, 0u, 0u, "plugin/media", group, 50u);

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

        QDBusMessage acqReply = m_resourceManager->call("acquire", 3, clientId, ++m_reqno);
        if (acqReply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: acquire failed for" << group << acqReply.errorMessage();
        } else {
            qDebug() << "media: acquire requested for" << group;
        }

        ++id;
    }
}

void MediaPlugin::releaseResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid())
        return;

    for (uint clientId : m_clientIds) {
        QDBusMessage reply = m_resourceManager->call("release", 0, clientId, ++m_reqno);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: release failed:" << reply.errorMessage();
        }

        QDBusMessage unreg = m_resourceManager->call("unregister", 0, clientId, ++m_reqno);
        if (unreg.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "media: unregister failed:" << unreg.errorMessage();
        }
    }

    m_clientIds.clear();
}

void MediaPlugin::muteRequest(bool muted)
{
    m_muted = muted;
    qDebug() << "media: mute request:" << muted;
    emit muteChanged(muted);
}

void MediaPlugin::privacyRequest(bool privacy)
{
    m_privacy = privacy;
    qDebug() << "media: privacy request:" << privacy;
    emit privacyChanged(privacy);
}

void MediaPlugin::bluetoothRequest(int value)
{
    m_bluetooth = value;
    qDebug() << "media: bluetooth request:" << value;
    emit bluetoothChanged(value);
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

void MediaPlugin::registerAudioStream(const QString& group, const QString& appId, const QString& property,
                                      const QString& method, const QString& pattern)
{
    qDebug() << "media: audio stream register:" << group << appId << property << method << pattern;
    emit audioStreamChanged(QStringLiteral("register"), group, appId, property, method, pattern);
}

void MediaPlugin::unregisterAudioStream(const QString& group, const QString& appId)
{
    qDebug() << "media: audio stream unregister:" << group << appId;
    emit audioStreamChanged(QStringLiteral("unregister"), group, appId, QStringLiteral("media.name"),
                            QStringLiteral("<unknown>"), QStringLiteral("<unknown>"));
}

// Plugin instance is created by Qt's plugin system.