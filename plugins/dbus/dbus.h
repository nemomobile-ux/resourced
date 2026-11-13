/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef DBUSPLUGIN_H
#define DBUSPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusConnection>
#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>

class DbusPlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public slots:
    // Compatibility API (Qt-adapted behavior)
    bool addMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature);
    bool delMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature);
    bool addSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature, const QString& sender);
    bool delSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature, const QString& sender);
    bool addWatch(const QString& busType, const QString& name);
    bool delWatch(const QString& busType, const QString& name);

signals:
    void nameOwnerChanged(const QString& busType, const QString& name,
                          const QString& oldOwner, const QString& newOwner);
    void signalReceived(const QString& busType, const QString& path, const QString& interfaceName,
                        const QString& member, const QString& sender, const QVariantList& args);

private slots:
    void onSystemNameOwnerChanged(const QString& name, const QString& oldOwner, const QString& newOwner);
    void onSessionNameOwnerChanged(const QString& name, const QString& oldOwner, const QString& newOwner);
    void onNewSession(const QString& address);

private:
    QDBusConnection connectionFor(const QString& busType) const;
    QString normalizeBusType(const QString& busType) const;
    void setupDynamicSession(const QString& address);
    void teardownDynamicSession();

    struct WatchKey {
        QString busType;
        QString name;
    };

    QMultiHash<QString, QString> m_watches; // busType -> name (counted by multiple inserts)
    QString m_dynamicSessionName;
    bool m_dynamicSessionConnected = false;
};

#endif // DBUSPLUGIN_H
