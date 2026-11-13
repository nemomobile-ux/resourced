/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM dbus plugin.
 * QtDBus provides the actual routing; this plugin keeps a compatibility API.
 */

#include "dbus.h"

#include <QDebug>
#include <QDBusConnection>

QString DbusPlugin::name() const
{
    return QStringLiteral("dbus");
}

void DbusPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "dbus plugin initialized";
}

void DbusPlugin::destroy()
{
    qDebug() << "dbus plugin destroyed";
}

bool DbusPlugin::addMethod(const QString& busType, const QString& path, const QString& interfaceName,
                           const QString& member, const QString& signature)
{
    Q_UNUSED(busType);
    Q_UNUSED(path);
    Q_UNUSED(interfaceName);
    Q_UNUSED(member);
    Q_UNUSED(signature);
    qDebug() << "dbus: addMethod" << busType << path << interfaceName << member << signature;
    return true;
}

bool DbusPlugin::delMethod(const QString& busType, const QString& path, const QString& interfaceName,
                           const QString& member, const QString& signature)
{
    Q_UNUSED(busType);
    Q_UNUSED(path);
    Q_UNUSED(interfaceName);
    Q_UNUSED(member);
    Q_UNUSED(signature);
    qDebug() << "dbus: delMethod" << busType << path << interfaceName << member << signature;
    return true;
}

bool DbusPlugin::addSignal(const QString& busType, const QString& path, const QString& interfaceName,
                           const QString& member, const QString& signature, const QString& sender)
{
    Q_UNUSED(busType);
    Q_UNUSED(path);
    Q_UNUSED(interfaceName);
    Q_UNUSED(member);
    Q_UNUSED(signature);
    Q_UNUSED(sender);
    qDebug() << "dbus: addSignal" << busType << path << interfaceName << member << signature << sender;
    return true;
}

bool DbusPlugin::delSignal(const QString& busType, const QString& path, const QString& interfaceName,
                           const QString& member, const QString& signature, const QString& sender)
{
    Q_UNUSED(busType);
    Q_UNUSED(path);
    Q_UNUSED(interfaceName);
    Q_UNUSED(member);
    Q_UNUSED(signature);
    Q_UNUSED(sender);
    qDebug() << "dbus: delSignal" << busType << path << interfaceName << member << signature << sender;
    return true;
}

bool DbusPlugin::addWatch(const QString& busType, const QString& name)
{
    Q_UNUSED(busType);
    Q_UNUSED(name);
    qDebug() << "dbus: addWatch" << busType << name;
    return true;
}

extern "C" void* createPlugin()
{
    return new DbusPlugin();
}