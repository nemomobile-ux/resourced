/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DBUS_SIGNAL_PLUGIN_H
#define DBUS_SIGNAL_PLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusMessage>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

class FactStore;

class DbusSignalPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

private slots:
    void onDbusSignal(const QDBusMessage& message);

private:
    struct SignalRule {
        QString id;
        QString name;
        QString path;
        QString interface;
        QString signature;
        QString sender;
        QString target;
        QStringList arguments;
    };

    void loadConfig(QObject* context);
    void registerRules();
    void applyRule(const SignalRule& rule, const QDBusMessage& message);

    QObject* m_context = nullptr;
    FactStore* m_factStore = nullptr;
    QVector<SignalRule> m_rules;
};

#endif // DBUS_SIGNAL_PLUGIN_H
