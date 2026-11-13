/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef AUTHPLUGIN_H
#define AUTHPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>
#include <QDBusContext>

class AuthPlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "org.maemo.auth")
public:
    AuthPlugin();
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    int request(const QString& idType, const QString& id,
                const QString& reqType, const QString& req);
    int pidQuery(const QString& busType, const QString& service);

private:
    bool checkCredentials(const QString& idType, const QString& id,
                          const QString& reqType, const QString& req);
};

#endif // AUTHPLUGIN_H
