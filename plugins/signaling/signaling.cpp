/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 signaling plugin (OHM behavior-compatible shim).
 */

#include "signaling.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusMessage>
#include <QDebug>

QString SignalingPlugin::name() const
{
    return QStringLiteral("signaling");
}

void SignalingPlugin::init(QObject* context)
{
    Q_UNUSED(context);

    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.registerService(QStringLiteral("com.nokia.policy"))) {
        qWarning() << "signaling: cannot register service com.nokia.policy:" << bus.lastError().message();
    }
    if (!bus.registerObject(QStringLiteral("/com/nokia/policy"), this,
                            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "signaling: cannot register object /com/nokia/policy:" << bus.lastError().message();
    }

    // Watch for client disconnects to auto-unregister enforcement points.
    bus.connect(QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("NameOwnerChanged"),
                this,
                SLOT(onNameOwnerChanged(QString,QString,QString)));

    qDebug() << "signaling plugin initialized";
}

void SignalingPlugin::destroy()
{
    m_points.clear();
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.unregisterObject(QStringLiteral("/com/nokia/policy"));
    bus.unregisterService(QStringLiteral("com.nokia.policy"));
    qDebug() << "signaling plugin destroyed";
}

bool SignalingPlugin::registerInternal(const QString& uri, const QString& name, const QStringList& interests)
{
    if (uri.isEmpty())
        return false;
    EnforcementPoint ep;
    ep.uri = uri;
    ep.name = name;
    ep.interests = interests;
    m_points.insert(uri, ep);
    qDebug() << "signaling: registered enforcement point" << uri << name << interests;
    return true;
}

bool SignalingPlugin::unregisterInternal(const QString& uri)
{
    if (!m_points.contains(uri))
        return false;
    m_points.remove(uri);
    qDebug() << "signaling: unregistered enforcement point" << uri;
    return true;
}

void SignalingPlugin::register_enforcement_point(const QString& name, const QStringList& interests)
{
    const QString uri = message().service();
    if (!registerInternal(uri, name, interests)) {
        sendErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"),
                       QStringLiteral("Enforcement point registration failed"));
    }
}

void SignalingPlugin::register_enforcement_point(const QString& name)
{
    register_enforcement_point(name, QStringList());
}

void SignalingPlugin::unregister_enforcement_point()
{
    const QString uri = message().service();
    if (!unregisterInternal(uri)) {
        sendErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"),
                       QStringLiteral("Enforcement point unregistration failed"));
    }
}

void SignalingPlugin::onNameOwnerChanged(const QString& name, const QString& oldOwner, const QString& newOwner)
{
    Q_UNUSED(oldOwner);
    if (!newOwner.isEmpty())
        return;
    // Service/name disappeared; remove matching enforcement point registration.
    if (m_points.contains(name)) {
        unregisterInternal(name);
    }
}
