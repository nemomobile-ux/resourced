/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DBUSPLUGIN_H
#define DBUSPLUGIN_H

#include "plugin/resourceplugin.h"

class DbusPlugin : public ResourcePlugin {
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
};

#endif // DBUSPLUGIN_H