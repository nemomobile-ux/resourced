/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef AUTHPLUGIN_H
#define AUTHPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusContext>
#include <QObject>
#include <QString>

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
    // D-Bus/internal request API (compatibility for resourced environment)
    int request(const QString& idType, const QString& id,
                const QString& reqType, const QString& req);
    int pidQuery(const QString& busType, const QString& service);

    // OHM-style convenience: returns 1 (granted) or 0 (denied)
    int authRequest(const QString& idType, const QString& id,
                    const QString& reqType, const QString& req);

private:
    void loadConfig(QObject* context);
    bool checkCredentials(const QString& idType, const QString& id,
                          const QString& reqType, const QString& req);

    bool m_allowAll = true;
};

#endif // AUTHPLUGIN_H
