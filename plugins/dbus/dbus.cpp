/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM dbus plugin.
 */

#include "dbus.h"

#include <QDebug>

QString DbusPlugin::name() const
{
    return QStringLiteral("dbus");
}

void DbusPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "dbus plugin initialized (scaffold)";
}

void DbusPlugin::destroy()
{
    qDebug() << "dbus plugin destroyed";
}

extern "C" void* createPlugin()
{
    return new DbusPlugin();
}