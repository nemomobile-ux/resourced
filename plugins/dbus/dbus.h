/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DBUSPLUGIN_H
#define DBUSPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>

class DbusPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    bool addMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature);
    bool delMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature);
    bool addSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature, const QString& sender);
    bool delSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature, const QString& sender);
    bool addWatch(const QString& busType, const QString& name);

private:
    void* registerHandler(const QString& busType, const QString& path, const QString& interfaceName,
                          const QString& member, const QString& signature);
};

#endif // DBUSPLUGIN_H
