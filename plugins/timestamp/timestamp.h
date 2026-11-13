/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef TIMESTAMPPLUGIN_H
#define TIMESTAMPPLUGIN_H

#include "plugin/resourceplugin.h"

class TimestampPlugin : public ResourcePlugin {
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
    void timestampAdd(const char* step);
};

#endif // TIMESTAMPPLUGIN_H