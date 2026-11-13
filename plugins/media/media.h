/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef MEDIAPLUGIN_H
#define MEDIAPLUGIN_H

#include "plugin/resourceplugin.h"

class MediaPlugin : public ResourcePlugin {
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;
};

#endif // MEDIAPLUGIN_H