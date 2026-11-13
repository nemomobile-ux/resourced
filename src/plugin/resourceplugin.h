/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 */

#ifndef RESOURCEPLUGIN_H
#define RESOURCEPLUGIN_H

#include <QObject>
#include <QString>

class ResourcePlugin : public QObject {
    Q_OBJECT
public:
    explicit ResourcePlugin(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~ResourcePlugin() = default;

    virtual QString name() const = 0;
    virtual void init(QObject* context) = 0;
    virtual void destroy() = 0;
};

#define ResourcePlugin_iid "org.nemomobile.resourced.ResourcePlugin/1.0"

Q_DECLARE_INTERFACE(ResourcePlugin, ResourcePlugin_iid)

#endif // RESOURCEPLUGIN_H