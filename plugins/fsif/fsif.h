/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef FSIFPLUGIN_H
#define FSIFPLUGIN_H

#include "plugin/resourceplugin.h"

class FactStore;

class FsifPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

private:
    FactStore* m_factStore = nullptr;
};

#endif // FSIFPLUGIN_H
