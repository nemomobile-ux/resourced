/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#include "factstore.h"

FactStore* FactStore::s_instance = nullptr;

FactEntry::FactEntry(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name)
{
}

void FactEntry::setField(const QString& key, const QVariant& value)
{
    const bool changed = !m_fields.contains(key) || m_fields.value(key) != value;
    m_fields.insert(key, value);
    if (changed)
        emit fieldChanged(this, key, value);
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
    if (!s_instance)
        s_instance = this;
}

FactStore* FactStore::instance()
{
    return s_instance;
}

void FactStore::setInstance(FactStore* store)
{
    s_instance = store;
}

FactEntry* FactStore::addFact(const QString& name, const QVariantMap& fields)
{
    FactEntry* entry = new FactEntry(name, this);
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
        entry->setField(it.key(), it.value());
    m_facts.append(entry);
    connect(entry, &FactEntry::fieldChanged, this, [this](FactEntry* e, const QString& key, const QVariant& value) {
        emit factUpdated(e, key, value);
        notifyFieldWatches(e, key, value);
    });
    emit factInserted(entry);
    notifyFactWatches(entry, WatchInsert);
    return entry;
}

bool FactStore::removeFact(FactEntry* entry)
{
    if (!entry)
        return false;
    if (!m_facts.removeOne(entry))
        return false;
    const QString name = entry->name();
    notifyFactWatches(entry, WatchRemove);
    emit factRemoved(name, entry);
    entry->deleteLater();
    return true;
}

bool FactStore::removeFact(const QString& name, const QVariantMap& selector)
{
    FactEntry* entry = getEntry(name, selector);
    if (!entry)
        return false;
    return removeFact(entry);
}

bool FactStore::updateFact(const QString& name, const QVariantMap& selector, const QVariantMap& fields)
{
    FactEntry* entry = getEntry(name, selector);
    if (!entry)
        return false;
    for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
        entry->setField(it.key(), it.value());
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

QList<FactEntry*> FactStore::getEntriesByName(const QString& name) const
{
    return facts(name);
}

bool FactStore::matches(FactEntry* entry, const QVariantMap& selector) const
{
    if (!entry)
        return false;
    for (auto it = selector.constBegin(); it != selector.constEnd(); ++it) {
        if (entry->field(it.key()) != it.value())
            return false;
    }
    return true;
}

FactEntry* FactStore::getEntry(const QString& name, const QVariantMap& selector) const
{
    for (FactEntry* e : m_facts) {
        if (!name.isEmpty() && e->name() != name)
            continue;
        if (matches(e, selector))
            return e;
    }
    return nullptr;
}

bool FactStore::getFieldByName(const QString& name, const QString& field, QVariant& value) const
{
    QList<FactEntry*> list = facts(name);
    if (list.size() != 1)
        return false;
    return getFieldByEntry(list.first(), field, value);
}

bool FactStore::getFieldByEntry(FactEntry* entry, const QString& field, QVariant& value) const
{
    if (!entry || !entry->hasField(field))
        return false;
    value = entry->field(field);
    return true;
}

void FactStore::setFieldByEntry(FactEntry* entry, const QString& field, const QVariant& value)
{
    if (!entry)
        return;
    entry->setField(field, value);
}

int FactStore::addFactWatch(const QString& factName, FactWatchType type, FactWatchCallback callback)
{
    FactWatch w;
    w.id = m_nextWatchId++;
    w.factName = factName;
    w.type = type;
    w.callback = callback;
    m_factWatches.append(w);
    return w.id;
}

int FactStore::addFieldWatch(const QString& factName, const QVariantMap& selector, const QString& fieldName, FieldWatchCallback callback)
{
    FieldWatch w;
    w.id = m_nextWatchId++;
    w.factName = factName;
    w.selector = selector;
    w.fieldName = fieldName;
    w.callback = callback;
    m_fieldWatches.append(w);
    return w.id;
}

bool FactStore::removeWatch(int id)
{
    for (int i = 0; i < m_factWatches.size(); ++i) {
        if (m_factWatches[i].id == id) {
            m_factWatches.removeAt(i);
            return true;
        }
    }
    for (int i = 0; i < m_fieldWatches.size(); ++i) {
        if (m_fieldWatches[i].id == id) {
            m_fieldWatches.removeAt(i);
            return true;
        }
    }
    return false;
}

void FactStore::notifyFactWatches(FactEntry* entry, FactWatchType type)
{
    if (!entry)
        return;
    for (const FactWatch& w : m_factWatches) {
        if (w.type == type && w.factName == entry->name() && w.callback)
            w.callback(entry, entry->name(), type);
    }
}

void FactStore::notifyFieldWatches(FactEntry* entry, const QString& fieldName, const QVariant& value)
{
    if (!entry)
        return;
    for (const FieldWatch& w : m_fieldWatches) {
        if (w.factName != entry->name())
            continue;
        if (!w.fieldName.isEmpty() && w.fieldName != fieldName)
            continue;
        if (!matches(entry, w.selector))
            continue;
        if (w.callback)
            w.callback(entry, entry->name(), fieldName, value);
    }
}
