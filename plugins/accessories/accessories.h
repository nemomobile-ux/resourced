/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef ACCESSORIESPLUGIN_H
#define ACCESSORIESPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>
#include <QStringList>

class FactStore;
class FactEntry;

class AccessoriesPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    void setDeviceAccessible(const QString& device, bool accessible, const QString& type = QString());
    bool isDeviceAccessible(const QString& device) const;
    QStringList accessibleDevices() const;

private:
    void setupFactStore();
    void ensureDeviceFact(const QString& device, bool accessible, const QString& type);
    void loadConfig(QObject* context);

    FactStore* m_factStore = nullptr;
};

#endif // ACCESSORIESPLUGIN_H
