/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM auth plugin.
 */

#include "auth.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDebug>

AuthPlugin::AuthPlugin()
{
}

QString AuthPlugin::name() const
{
    return QStringLiteral("auth");
}

void AuthPlugin::init(QObject* context)
{
    Q_UNUSED(context);

    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.registerService("org.maemo.auth")) {
        qWarning() << "auth: cannot register service:" << bus.lastError().message();
    }

    if (!bus.registerObject("/org/maemo/auth", this, QDBusConnection::ExportAllSlots)) {
        qWarning() << "auth: cannot register object:" << bus.lastError().message();
    } else {
        qDebug() << "auth plugin initialized";
    }
}

void AuthPlugin::destroy()
{
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.unregisterObject("/org/maemo/auth");
    bus.unregisterService("org.maemo.auth");
    qDebug() << "auth plugin destroyed";
}

int AuthPlugin::request(const QString& idType, const QString& id,
                        const QString& reqType, const QString& req)
{
    qDebug() << "auth: request" << idType << id << reqType << req;

    if (idType.isEmpty() || reqType.isEmpty())
        return 0;

    return checkCredentials(idType, id, reqType, req) ? 1 : 0;
}

int AuthPlugin::pidQuery(const QString& busType, const QString& service)
{
    QDBusConnection bus = (busType == QStringLiteral("session"))
                              ? QDBusConnection::sessionBus()
                              : QDBusConnection::systemBus();

    QDBusConnectionInterface* iface = bus.interface();
    if (!iface)
        return -1;

    QDBusReply<uint> reply = iface->servicePid(service);
    if (!reply.isValid())
        return -1;

    return static_cast<int>(reply.value());
}

bool AuthPlugin::checkCredentials(const QString& idType, const QString& id,
                                  const QString& reqType, const QString& req)
{
    // Basic policy: allow non-empty requests. Real credential checks
    // should be implemented according to system policy.
    Q_UNUSED(idType);
    Q_UNUSED(id);
    Q_UNUSED(reqType);
    Q_UNUSED(req);
    return true;
}

extern "C" void* createPlugin()
{
    return new AuthPlugin();
}