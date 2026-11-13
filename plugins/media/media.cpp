/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port scaffold of the OHM media plugin.
 */

#include "media.h"

#include <QDebug>

QString MediaPlugin::name() const
{
    return QStringLiteral("media");
}

void MediaPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "media plugin initialized (scaffold)";
}

void MediaPlugin::destroy()
{
    qDebug() << "media plugin destroyed";
}

extern "C" void* createPlugin()
{
    return new MediaPlugin();
}