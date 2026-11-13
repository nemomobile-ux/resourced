/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM route plugin.
 */

#ifndef ROUTEPLUGIN_H
#define ROUTEPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusArgument>
#include <QDBusContext>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

struct RouteFeature {
    QString name;
    uint allowed = 0;
    uint enabled = 0;
};

struct RouteDevice {
    QString name;
    uint type = 0;
};

Q_DECLARE_METATYPE(RouteFeature)
Q_DECLARE_METATYPE(RouteDevice)

class RoutePlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "org.nemomobile.Route.Manager")

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    uint InterfaceVersion();
    QVariantList GetAll();
    void Enable(const QString& feature);
    void Disable(const QString& feature);
    QStringList Features();
    QStringList FeaturesAllowed();
    QStringList FeaturesEnabled();
    QVariantList Routes();
    QVariantList ActiveRoutes();
    QVariantList RoutesFiltered(uint filter);
    void Prefer(const QString& route, uint type, uint set);

signals:
    void AudioRouteChanged(const QString& device, uint deviceType);
    void AudioFeatureChanged(const QString& name, uint allowed, uint enabled);

private:
    struct AudioMapping {
        QString commonName;
        uint commonType = 0;
        QString deviceName;
        uint deviceType = 0;
        bool available = false;
        bool preferred = false;
        bool active = false;
    };

    const AudioMapping* findMapping(const QString& name, uint typeMask) const;
    AudioMapping* findMapping(const QString& name, uint typeMask);
    AudioMapping* findPreferredOutput() const;
    void updateActiveRoutes();
    QVariantList makeRouteVariant(const AudioMapping& m) const;
    void loadDefaults();
    void loadConfig(const QString& configFile);
    uint parseTypeString(const QString& typeStr) const;

    QVector<RouteFeature> m_features;
    QVector<AudioMapping> m_mappings;
    QString m_activeSink;
    QString m_activeSource;
    uint m_activeSinkType = 0;
    uint m_activeSourceType = 0;
};

QDBusArgument &operator<<(QDBusArgument &arg, const RouteFeature &feature);
const QDBusArgument &operator>>(const QDBusArgument &arg, RouteFeature &feature);

#endif // ROUTEPLUGIN_H
