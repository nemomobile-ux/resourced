/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DELAYPLUGIN_H
#define DELAYPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QTimer>
#include <QMap>
#include <QString>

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

private:
    QMap<QString, QTimer*> m_timers;
};

#endif // DELAYPLUGIN_H
