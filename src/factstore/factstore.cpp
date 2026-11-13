/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#include "factstore.h"

FactEntry::FactEntry(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name)
{
}

void FactEntry::setField(const QString& key, const QVariant& value)
{
    m_fields.insert(key, value);
}

QVariant FactEntry::field(const QString& key) const
{
    return m_fields.value(key);
}

bool FactEntry::hasField(const QString& key) const
{
    return m_fields.contains(key);
}

FactStore::FactStore(QObject* parent)
    : QObject(parent)
{
}

FactEntry* FactStore::addFact(const QString& name, const QVariantMap& fields)
{
    FactEntry* entry = new FactEntry(name, this);
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
        entry->setField(it.key(), it.value());
    m_facts.append(entry);
    emit factInserted(entry);
    return entry;
}

bool FactStore::removeFact(FactEntry* entry)
{
    if (!entry)
        return false;
    const QString name = entry->name();
    if (!m_facts.removeOne(entry))
        return false;
    entry->deleteLater();
    emit factRemoved(name);
    return true;
}

QList<FactEntry*> FactStore::facts(const QString& name) const
{
    if (name.isEmpty())
        return m_facts;
    QList<FactEntry*> out;
    for (FactEntry* e : m_facts) {
        if (e->name() == name)
            out.append(e);
    }
    return out;
}

bool FactStore::matches(FactEntry* entry, const QVariantMap& selector) const
{
    for (auto it = selector.constBegin(); it != selector.constEnd(); ++it) {
        if (entry->field(it.key()) != it.value())
            return false;
    }
    return true;
}

FactEntry* FactStore::findFact(const QString& name, const QVariantMap& selector) const
{
    for (FactEntry* e : m_facts) {
        if (!name.isEmpty() && e->name() != name)
            continue;
        if (matches(e, selector))
            return e;
    }
    return nullptr;
}
