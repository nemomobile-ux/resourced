/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DBUS_METHOD_PLUGIN_H
#define DBUS_METHOD_PLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVector>

class FactStore;

class DbusMethodPlugin;

class DbusMethodPathObject : public QDBusVirtualObject {
public:
    DbusMethodPathObject(DbusMethodPlugin* plugin, const QString& path, QObject* parent = nullptr);
    QString introspect(const QString& path) const override;
    bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override;

private:
    DbusMethodPlugin* m_plugin = nullptr;
    QString m_path;
};

class DbusMethodPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

    struct MethodRule {
        QString id;
        QString name;
        QString path;
        QString interface;
        QString signature;
        QString target;
        QStringList arguments;
    };

    bool handleMethodCall(const QDBusMessage& message, const QDBusConnection& connection);

private:
    void loadConfig(QObject* context);
    void registerRules();
    bool applyRule(const MethodRule& rule, const QDBusMessage& message, QVariantList& dresArgsOut);

    QObject* m_context = nullptr;
    FactStore* m_factStore = nullptr;
    QVector<MethodRule> m_rules;
    QList<DbusMethodPathObject*> m_objects;
};

#endif // DBUS_METHOD_PLUGIN_H
