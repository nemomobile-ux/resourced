/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM media plugin (phase 1: D-Bus override signals).
 */

#include "media.h"

#include <QDBusConnection>
#include <QDBusError>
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
}

void MediaPlugin::destroy()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.unregisterObject("/org/maemo/media");
    bus.unregisterService("org.maemo.media");
    qDebug() << "media plugin destroyed";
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

extern "C" void* createPlugin()
{
    return new MediaPlugin();
}