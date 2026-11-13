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

    QDBusReply<QVariantList> reply = m_resourceManager->call("register",
        1, 0, ++m_reqno, 1u, 0u, 0u, 0u, "plugin/media", "media", 50u);

    if (!reply.isValid()) {
        qWarning() << "media: register failed:" << reply.error().message();
        return;
    }

    QVariantList args = reply.value();
    if (args.size() < 2) {
        qWarning() << "media: invalid register reply";
        return;
    }

    m_clientId = args[1].toUInt();
    qDebug() << "media: registered client id" << m_clientId;

    QDBusMessage acqReply = m_resourceManager->call("acquire", 3, m_clientId, ++m_reqno);
    if (acqReply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: acquire failed:" << acqReply.errorMessage();
    } else {
        qDebug() << "media: acquire requested";
    }
}

void MediaPlugin::releaseResources()
{
    if (!m_resourceManager || !m_resourceManager->isValid() || m_clientId == 0)
        return;

    QDBusMessage reply = m_resourceManager->call("release", 0, m_clientId, ++m_reqno);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: release failed:" << reply.errorMessage();
    } else {
        qDebug() << "media: released resources";
    }

    QDBusMessage unreg = m_resourceManager->call("unregister", 0, m_clientId, ++m_reqno);
    if (unreg.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "media: unregister failed:" << unreg.errorMessage();
    }

    m_clientId = 0;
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