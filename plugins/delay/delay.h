/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DELAYPLUGIN_H
#define DELAYPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QTimer>

class DelayPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    void delayExecution(unsigned int delayMs, const QString& id);
    bool cancelDelay(const QString& id);
    bool hasDelay(const QString& id) const;

signals:
    void delayExpired(const QString& id);

private:
    QMap<QString, QTimer*> m_timers;
};

#endif // DELAYPLUGIN_H
