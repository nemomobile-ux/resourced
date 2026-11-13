/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM route plugin.
 */

#include "route.h"

#include <QDebug>

QString RoutePlugin::name() const
{
    return QStringLiteral("route");
}

void RoutePlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "route plugin initialized (scaffold)";
}

void RoutePlugin::destroy()
{
    qDebug() << "route plugin destroyed";
}
