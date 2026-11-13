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
#include <QSettings>

AuthPlugin::AuthPlugin()
{
}

QString AuthPlugin::name() const
{
    return QStringLiteral("auth");
}

void AuthPlugin::loadConfig(QObject* context)
{
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();
    if (configFile.isEmpty())
        configFile = QStringLiteral("/etc/resourced.conf");

    QSettings settings(configFile, QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("Auth"));
    m_allowAll = settings.value(QStringLiteral("AllowAll"), true).toBool();
    settings.endGroup();
}

void AuthPlugin::init(QObject* context)
{
    loadConfig(context);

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
    return authRequest(idType, id, reqType, req);
}

int AuthPlugin::authRequest(const QString& idType, const QString& id,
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
    // OHM auth performed credential checks via system policy (e.g. SMACK/creds).
    // This compatibility shim supports configurable default policy; integrate
    // with platform credential backends for strict drop-in behavior.
    Q_UNUSED(idType);
    Q_UNUSED(id);
    Q_UNUSED(reqType);
    Q_UNUSED(req);
    return m_allowAll;
}

// Plugin instance is created by Qt's plugin system.