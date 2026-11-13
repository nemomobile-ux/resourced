/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of OHM dspep plugin for resourced.
 */

#ifndef DSPEP_PLUGIN_H
#define DSPEP_PLUGIN_H

#include "plugin/resourceplugin.h"

#include <QObject>
#include <QString>
#include <QVector>

#include <cstdint>

class FactStore;
class FactEntry;

class DspepPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

private slots:
    void onFactsChanged();

private:
    void loadConfig(QObject* context);
    void initDsp();
    void shutdownDsp();
    void applyUnauthorizedPolicy();
    void syncUsersFromFacts();
    bool setDspUsers(const QVector<uint32_t>& users);

    FactStore* m_factStore = nullptr;

    QString m_pidPath;
    QString m_enablePath;
    QString m_unauthPath;
    QString m_allowUnauthorized; // raw config value
    bool m_allowUnauthorizedEnabled = false;

    int m_dspFd = -1;
};

#endif // DSPEP_PLUGIN_H
