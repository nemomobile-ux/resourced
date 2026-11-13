/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM profile plugin.
 */

#include "profile.h"

#include <QDebug>

QString ProfilePlugin::name() const
{
    return QStringLiteral("profile");
}

void ProfilePlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "profile plugin initialized (scaffold)";
}

void ProfilePlugin::destroy()
{
    qDebug() << "profile plugin destroyed";
}

extern "C" void* createPlugin()
{
    return new ProfilePlugin();
}