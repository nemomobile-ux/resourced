/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef TIMESTAMPPLUGIN_H
#define TIMESTAMPPLUGIN_H

#include "plugin/resourceplugin.h"

class TimestampPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
    void timestampAdd(const char* step);
};

#endif // TIMESTAMPPLUGIN_H