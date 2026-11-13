/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM signaling plugin.
 */

#include "signaling.h"

#include <QDebug>

QString SignalingPlugin::name() const
{
    return QStringLiteral("signaling");
}

void SignalingPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "signaling plugin initialized (scaffold)";
}

void SignalingPlugin::destroy()
{
    qDebug() << "signaling plugin destroyed";
}

// Plugin instance is created by Qt's plugin system.