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
#include <QLibrary>

PluginManager::PluginManager(const QString& directory, QObject* parent)
    : QObject(parent)
    , m_directory(directory)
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
        handle->library.setFileName(path);
        if (!handle->library.load()) {
            qCWarning(lcResourceDaemonCoreLog) << "Failed to load plugin" << path << handle->library.errorString();
            delete handle;
            continue;
        }

        auto createPlugin = reinterpret_cast<void* (*)()>(handle->library.resolve("createPlugin"));
        if (!createPlugin) {
            qCWarning(lcResourceDaemonCoreLog) << "Plugin has no createPlugin():" << path;
            handle->library.unload();
            delete handle;
            continue;
        }

        handle->plugin = static_cast<ResourcePlugin*>(createPlugin());
        if (!handle->plugin) {
            qCWarning(lcResourceDaemonCoreLog) << "Plugin factory returned null:" << path;
            handle->library.unload();
            delete handle;
            continue;
        }

        handle->plugin->setParent(this);
        handle->plugin->init(this);

        m_plugins.append(handle);
        m_loaded.append(handle->plugin->name().isEmpty() ? entry : handle->plugin->name());
        qCDebug(lcResourceDaemonCoreLog) << "Loaded plugin" << m_loaded.last();
    }
}

void PluginManager::unloadPlugins()
{
    for (PluginHandle* handle : m_plugins) {
        if (handle->plugin) {
            handle->plugin->destroy();
            delete handle->plugin;
        }
        handle->library.unload();
        delete handle;
    }
    m_plugins.clear();
    m_loaded.clear();
}