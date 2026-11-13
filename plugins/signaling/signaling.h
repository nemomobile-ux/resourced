/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef SIGNALINGPLUGIN_H
#define SIGNALINGPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusContext>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class SignalingPlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "com.nokia.policy")

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    // External enforcement point registration (compatibility shim)
    void register_enforcement_point(const QString& name, const QStringList& interests);
    void register_enforcement_point(const QString& name);
    void unregister_enforcement_point();

    // Policy compat: delegate emergency call signaling to telephony plugin if present.
    bool emergency_call_active(bool active);

    // Internal shim helpers
    bool registerInternal(const QString& uri, const QString& name, const QStringList& interests);
    bool unregisterInternal(const QString& uri);

private slots:
    void onNameOwnerChanged(const QString& name, const QString& oldOwner, const QString& newOwner);

private:
    struct EnforcementPoint {
        QString uri;
        QString name;
        QStringList interests;
    };

    QObject* m_context = nullptr;
    QHash<QString, EnforcementPoint> m_points; // key: uri/sender
};

#endif // SIGNALINGPLUGIN_H
