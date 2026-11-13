/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef SIGNALINGPLUGIN_H
#define SIGNALINGPLUGIN_H

#include "plugin/resourceplugin.h"

class SignalingPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
};

#endif // SIGNALINGPLUGIN_H