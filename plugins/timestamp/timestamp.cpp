/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM timestamp plugin.
 */

#include "timestamp.h"

#include "../../src/core/resourcemanager.h"
#include "../../src/core/resourceclient.h"

#include <QDateTime>
#include <QDebug>

QString TimestampPlugin::name() const
{
    return QStringLiteral("timestamp");
}

void TimestampPlugin::init(QObject* context)
{
    if (auto* manager = qobject_cast<ResourceManager*>(context)) {
        connect(manager, &ResourceManager::resourceGranted, this, [](ResourceClient*, const QString& resource) {
            qDebug() << "timestamp: resource granted:" << resource;
        });
        connect(manager, &ResourceManager::resourceReleased, this, [](ResourceClient*, const QString& resource) {
            qDebug() << "timestamp: resource released:" << resource;
        });
    }
    qDebug() << "timestamp plugin initialized";
}

void TimestampPlugin::destroy()
{
    qDebug() << "timestamp plugin destroyed";
}

void TimestampPlugin::timestampAdd(const char* step)
{
    qDebug() << "timestamp:" << (step ? step : "") << QDateTime::currentDateTime().toString(Qt::ISODateWithMs);
}

extern "C" void* createPlugin()
{
    return new TimestampPlugin();
}