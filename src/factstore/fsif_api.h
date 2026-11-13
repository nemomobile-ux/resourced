/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * OHM fsif-like C++ API for resourced plugins.
 */

#ifndef FSIF_API_H
#define FSIF_API_H

#include "factstore.h"

class FsifApi {
public:
    explicit FsifApi(FactStore* store = FactStore::instance()) : m_store(store) {}

    void setStore(FactStore* store) { m_store = store; }
    FactStore* store() const { return m_store; }

    FactEntry* addFactstoreEntry(const QString& name, const QVariantMap& fields) {
        return m_store ? m_store->addFact(name, fields) : nullptr;
    }

    bool deleteFactstoreEntry(const QString& name, const QVariantMap& selector = {}) {
        return m_store ? m_store->removeFact(name, selector) : false;
    }

    bool destroyFactstoreEntry(FactEntry* entry) {
        return m_store ? m_store->removeFact(entry) : false;
    }

    bool updateFactstoreEntry(const QString& name, const QVariantMap& selector, const QVariantMap& fields) {
        return m_store ? m_store->updateFact(name, selector, fields) : false;
    }

    FactEntry* getEntry(const QString& name, const QVariantMap& selector = {}) const {
        return m_store ? m_store->getEntry(name, selector) : nullptr;
    }

    QList<FactEntry*> getEntriesByName(const QString& name) const {
        return m_store ? m_store->getEntriesByName(name) : QList<FactEntry*>();
    }

    bool getFieldByEntry(FactEntry* entry, const QString& field, QVariant& value) const {
        return m_store ? m_store->getFieldByEntry(entry, field, value) : false;
    }

    bool getFieldByName(const QString& name, const QString& field, QVariant& value) const {
        return m_store ? m_store->getFieldByName(name, field, value) : false;
    }

    void setFieldByEntry(FactEntry* entry, const QString& field, const QVariant& value) {
        if (m_store) m_store->setFieldByEntry(entry, field, value);
    }

    int addFactWatch(const QString& factName, FactStore::FactWatchType type, FactStore::FactWatchCallback cb) {
        return m_store ? m_store->addFactWatch(factName, type, cb) : -1;
    }

    int addFieldWatch(const QString& factName, const QVariantMap& selector, const QString& fieldName, FactStore::FieldWatchCallback cb) {
        return m_store ? m_store->addFieldWatch(factName, selector, fieldName, cb) : -1;
    }

    bool removeWatch(int id) {
        return m_store ? m_store->removeWatch(id) : false;
    }

private:
    FactStore* m_store = nullptr;
};

#endif // FSIF_API_H
