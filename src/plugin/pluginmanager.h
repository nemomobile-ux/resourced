/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 */

#ifndef PLUGINMANAGER_H
#define PLUGINMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QPluginLoader>

#include "resourceplugin.h"

class PluginManager : public QObject {
    Q_OBJECT
public:
    explicit PluginManager(const QString& directory, QObject* context = nullptr, QObject* parent = nullptr);
    ~PluginManager() override;

    void loadPlugins();
    void unloadPlugins();

    QStringList loadedPlugins() const { return m_loaded; }
    ResourcePlugin* plugin(const QString& name) const;

private:
    QString m_directory;
    QObject* m_context = nullptr;
    struct PluginHandle {
        QPluginLoader* loader = nullptr;
        ResourcePlugin* plugin = nullptr;
    };
    QList<PluginHandle*> m_plugins;
    QStringList m_loaded;
};

#endif // PLUGINMANAGER_H