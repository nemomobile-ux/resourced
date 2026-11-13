/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 accessories plugin (OHM behavior-compatible shim).
 */

#include "accessories.h"

#include "factstore/factstore.h"

#include <QDebug>
#include <QRegularExpression>
#include <QSettings>

namespace {
const char* kFactDeviceAccessible = "com.nokia.policy.audio_device_accessible";
}

QString AccessoriesPlugin::name() const
{
    return QStringLiteral("accessories");
}

void AccessoriesPlugin::init(QObject* context)
{
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    setupFactStore();
    loadConfig(context);

    qDebug() << "accessories plugin initialized";
}

void AccessoriesPlugin::destroy()
{
    qDebug() << "accessories plugin destroyed";
}

void AccessoriesPlugin::setupFactStore()
{
    // Uses shared fact store for OHM-compatible accessory facts.
}

void AccessoriesPlugin::loadConfig(QObject* context)
{
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();
    if (configFile.isEmpty())
        configFile = QStringLiteral("/etc/resourced.conf");

    QSettings settings(configFile, QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("Accessories"));
    const QStringList devices = settings.value(QStringLiteral("AccessibleDevices")).toStringList();
    settings.endGroup();

    for (const QString& d : devices) {
        const QString dev = d.trimmed();
        if (!dev.isEmpty())
            setDeviceAccessible(dev, true);
    }
}

void AccessoriesPlugin::ensureDeviceFact(const QString& device, bool accessible, const QString& type)
{
    if (!m_factStore || device.isEmpty())
        return;

    FactEntry* existing = m_factStore->getEntry(kFactDeviceAccessible, {{QStringLiteral("device"), device}});
    if (accessible) {
        if (!existing) {
            QVariantMap fields;
            fields.insert(QStringLiteral("device"), device);
            if (!type.isEmpty())
                fields.insert(QStringLiteral("type"), type);
            m_factStore->addFact(kFactDeviceAccessible, fields);
        } else {
            if (!type.isEmpty())
                existing->setField(QStringLiteral("type"), type);
        }
    } else {
        if (existing)
            m_factStore->removeFact(existing);
    }
}

void AccessoriesPlugin::setDeviceAccessible(const QString& device, bool accessible, const QString& type)
{
    if (device.isEmpty())
        return;
    ensureDeviceFact(device, accessible, type);
    qDebug() << "accessories: device" << device << "accessible" << accessible << type;
}

bool AccessoriesPlugin::isDeviceAccessible(const QString& device) const
{
    if (!m_factStore)
        return false;
    return m_factStore->getEntry(kFactDeviceAccessible, {{QStringLiteral("device"), device}}) != nullptr;
}

QStringList AccessoriesPlugin::accessibleDevices() const
{
    QStringList out;
    if (!m_factStore)
        return out;
    for (FactEntry* e : m_factStore->facts(kFactDeviceAccessible)) {
        const QString dev = e->field(QStringLiteral("device")).toString();
        if (!dev.isEmpty())
            out << dev;
    }
    return out;
}
