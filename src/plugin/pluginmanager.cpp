/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 */

#include "pluginmanager.h"
#include "util/logger.h"

#include <QDir>
#include <QPluginLoader>

PluginManager::PluginManager(const QString& directory, QObject* context, QObject* parent)
    : QObject(parent)
    , m_directory(directory)
    , m_context(context)
{
}

PluginManager::~PluginManager()
{
    unloadPlugins();
}

void PluginManager::loadPlugins()
{
    if (m_directory.isEmpty())
        return;

    QDir dir(m_directory);
    if (!dir.exists()) {
        qCWarning(lcResourceDaemonCoreLog) << "Plugin directory does not exist:" << m_directory;
        return;
    }

    const QStringList entries = dir.entryList(QStringList() << "lib*.so*", QDir::Files | QDir::NoSymLinks);
    for (const QString& entry : entries) {
        QString path = dir.absoluteFilePath(entry);
        PluginHandle* handle = new PluginHandle();
        handle->loader = new QPluginLoader(path, this);
        QObject* instance = handle->loader->instance();
        if (!instance) {
            qCWarning(lcResourceDaemonCoreLog) << "Failed to load plugin" << path << handle->loader->errorString();
            delete handle->loader;
            delete handle;
            continue;
        }

        ResourcePlugin* plugin = qobject_cast<ResourcePlugin*>(instance);
        if (!plugin) {
            qCWarning(lcResourceDaemonCoreLog) << "Plugin is not a ResourcePlugin:" << path;
            handle->loader->unload();
            delete handle->loader;
            delete handle;
            continue;
        }

        handle->plugin = plugin;
        handle->plugin->setParent(this);
        handle->plugin->init(m_context ? m_context : this);

        m_plugins.append(handle);
        m_loaded.append(handle->plugin->name().isEmpty() ? entry : handle->plugin->name());
        qCDebug(lcResourceDaemonCoreLog) << "Loaded plugin" << m_loaded.last();
    }
}

ResourcePlugin* PluginManager::plugin(const QString& name) const
{
    for (PluginHandle* handle : m_plugins) {
        if (!handle || !handle->plugin)
            continue;
        const QString pluginName = handle->plugin->name();
        if (pluginName == name)
            return handle->plugin;
        // Also allow lookup by loaded label (filename fallback)
    }
    return nullptr;
}

void PluginManager::unloadPlugins()
{
    for (PluginHandle* handle : m_plugins) {
        if (handle->plugin) {
            handle->plugin->destroy();
        }
        if (handle->loader) {
            handle->loader->unload();
            delete handle->loader;
        }
        delete handle;
    }
    m_plugins.clear();
    m_loaded.clear();
}