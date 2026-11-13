/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef RESOURCEPLUGINCOMPAT_H
#define RESOURCEPLUGINCOMPAT_H

#include "plugin/resourceplugin.h"

#include <QHash>
#include <QObject>
#include <QTimer>

class FactStore;
class ResourceManager;
class ResourceClient;

class ResourcePluginCompat : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    // OHM resource plugin compatibility methods (restimer_*)
    quintptr restimerAdd(uint delayMs);
    void restimerDel(quintptr timerId);

signals:
    void restimerExpired(quintptr timerId);

private:
    void setupFactStore();
    void syncClientResourceFact(uint clientId, const QString& resource, bool granted);
    uint clientIdFromObject(QObject* client) const;

    QObject* m_context = nullptr;
    ResourceManager* m_manager = nullptr;
    FactStore* m_factStore = nullptr;
    QHash<quintptr, QTimer*> m_timers;
    quintptr m_nextTimerId = 1;
};

#endif // RESOURCEPLUGINCOMPAT_H
