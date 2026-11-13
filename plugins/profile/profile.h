/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef PROFILEPLUGIN_H
#define PROFILEPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>
#include <QVariantMap>

class FactStore;
class FactEntry;

class ProfilePlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    QString currentProfile() const;
    bool setProfile(const QString& profile, const QVariantMap& values = QVariantMap());
    bool setProfileValue(const QString& key, const QVariant& value);
    QVariant profileValue(const QString& key) const;

private:
    void setupFactStore();
    void ensureFact();
    void loadState();
    void saveState();
    QString stateFilePath() const;

    FactStore* m_factStore = nullptr;
    QString m_statePath;
    QString m_currentProfile;
};

#endif // PROFILEPLUGIN_H
