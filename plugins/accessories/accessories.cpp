/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM accessories plugin.
 */

#include "accessories.h"

#include <QDebug>

QString AccessoriesPlugin::name() const
{
    return QStringLiteral("accessories");
}

void AccessoriesPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "accessories plugin initialized (scaffold)";
}

void AccessoriesPlugin::destroy()
{
    qDebug() << "accessories plugin destroyed";
}