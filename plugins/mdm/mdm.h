/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port/shim of OHM mdm plugin for resourced.
 */

#ifndef MDM_PLUGIN_H
#define MDM_PLUGIN_H

#include "plugin/resourceplugin.h"

#include <QDBusArgument>
#include <QDBusContext>
#include <QDBusMessage>
#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantList>

class QDBusVirtualObject;

class FactStore;
class FactEntry;

class MdmPlugin : public ResourcePlugin, protected QDBusContext {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ohm.mdm")

public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

public:
    uint interfaceVersion() const;
    QDBusArgument getAllArg() const;
    QString getValue(const QString& name, QString* errorName = nullptr, QString* errorMsg = nullptr) const;
    bool setValue(const QString& name, const QString& value, QString* errorName = nullptr, QString* errorMsg = nullptr);

public slots:
    uint InterfaceVersion();
    QDBusArgument GetAll();
    QString Get(const QString& name);
    void Set(const QString& name, const QString& value);

signals:
    void ValueChanged(const QString& name, const QString& value);

private slots:
    void onFactUpdated(FactEntry* entry, const QString& fieldName, const QVariant& value);

private:
    struct Entry {
        QString name;
        QString value;
        QString requestedValue;
    };

    void loadConfig(QObject* context);
    void setupDbus();
    void teardownDbus();
    void loadEntriesFromFacts();
    void restorePersistedValues();
    void saveState();
    void ensureFactEntry(const Entry& e);
    bool isValidToken(const QString& s) const;
    Entry* findEntry(const QString& name);
    const Entry* findEntry(const QString& name) const;
    bool applyRequest(const QString& name, const QString& value, bool save);

    FactStore* m_factStore = nullptr;
    QHash<QString, Entry> m_entries;
    QString m_stateFilePath;
    bool m_dbusRegistered = false;
    QDBusVirtualObject* m_dbusAdaptor = nullptr;
};

#endif // MDM_PLUGIN_H
