/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 "resource" plugin compatibility layer for resourced.
 * Provides selected OHM resource-plugin services (timers/fact integration).
 */

#include "resource.h"

#include "core/resourcemanager.h"
#include "factstore/factstore.h"

#include <QDebug>

class ResourceClient;

namespace {
const char* kFactResourceGrant = "com.nokia.policy.resource_grant";
}

QString ResourcePluginCompat::name() const
{
    return QStringLiteral("resource");
}

void ResourcePluginCompat::init(QObject* context)
{
    m_context = context;
    m_manager = qobject_cast<ResourceManager*>(context);

    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    setupFactStore();

    if (context)
        context->setProperty("resourcePlugin", QVariant::fromValue(static_cast<QObject*>(this)));

    if (m_manager) {
        connect(m_manager, &ResourceManager::resourceGranted, this,
                [this](ResourceClient* client, const QString& resource) {
                    syncClientResourceFact(clientIdFromObject(reinterpret_cast<QObject*>(client)), resource, true);
                });
        connect(m_manager, &ResourceManager::resourceReleased, this,
                [this](ResourceClient* client, const QString& resource) {
                    syncClientResourceFact(clientIdFromObject(reinterpret_cast<QObject*>(client)), resource, false);
                });
    }

    qDebug() << "resource plugin initialized (compat layer)";
}

void ResourcePluginCompat::destroy()
{
    for (QTimer* t : m_timers) {
        t->stop();
        t->deleteLater();
    }
    m_timers.clear();
    qDebug() << "resource plugin destroyed";
}

void ResourcePluginCompat::setupFactStore()
{
    // Fact store integration for resource state (compatibility subset).
}

uint ResourcePluginCompat::clientIdFromObject(QObject* client) const
{
    if (!client)
        return 0;
    const QVariant v = client->property("clientID");
    if (v.isValid())
        return v.toUInt();
    return 0;
}

void ResourcePluginCompat::syncClientResourceFact(uint clientId, const QString& resource, bool granted)
{
    if (!m_factStore || resource.isEmpty() || clientId == 0)
        return;

    QVariantMap selector;
    selector.insert(QStringLiteral("client"), static_cast<qulonglong>(clientId));
    selector.insert(QStringLiteral("resource"), resource);

    FactEntry* entry = m_factStore->getEntry(kFactResourceGrant, selector);
    if (granted) {
        if (!entry) {
            QVariantMap fields = selector;
            fields.insert(QStringLiteral("granted"), 1);
            m_factStore->addFact(kFactResourceGrant, fields);
        } else {
            entry->setField(QStringLiteral("granted"), 1);
        }
    } else {
        if (entry)
            m_factStore->removeFact(entry);
    }
}

quintptr ResourcePluginCompat::restimerAdd(uint delayMs)
{
    const quintptr id = m_nextTimerId++;
    QTimer* timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, [this, id]() {
        m_timers.remove(id);
        emit restimerExpired(id);
        sender()->deleteLater();
    });
    m_timers.insert(id, timer);
    timer->start(static_cast<int>(delayMs));
    return id;
}

void ResourcePluginCompat::restimerDel(quintptr timerId)
{
    QTimer* timer = m_timers.take(timerId);
    if (timer) {
        timer->stop();
        timer->deleteLater();
    }
}
