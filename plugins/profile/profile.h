/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef PROFILEPLUGIN_H
#define PROFILEPLUGIN_H

#include "plugin/resourceplugin.h"

class ProfilePlugin : public ResourcePlugin {
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
};

#endif // PROFILEPLUGIN_H