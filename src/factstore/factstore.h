/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt fact store inspired by OHM fsif/factstore semantics.
 */

#ifndef FACTSTORE_H
#define FACTSTORE_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QVector>
#include <functional>

class FactEntry : public QObject {
    Q_OBJECT
public:
    explicit FactEntry(const QString& name, QObject* parent = nullptr);

    QString name() const { return m_name; }

    void setField(const QString& key, const QVariant& value);
    QVariant field(const QString& key) const;
    bool hasField(const QString& key) const;
    QVariantMap fields() const { return m_fields; }

signals:
    void fieldChanged(FactEntry* entry, const QString& key, const QVariant& value);

private:
    QString m_name;
    QVariantMap m_fields;
};

class FactStore : public QObject {
    Q_OBJECT
public:
    enum FactWatchType {
        WatchInsert = 1,
        WatchRemove = 2
    };

    using FactWatchCallback = std::function<void(FactEntry* entry, const QString& name, FactWatchType type)>;
    using FieldWatchCallback = std::function<void(FactEntry* entry, const QString& name, const QString& field, const QVariant& value)>;

    explicit FactStore(QObject* parent = nullptr);

    static FactStore* instance();
    static void setInstance(FactStore* store);

    FactEntry* addFact(const QString& name, const QVariantMap& fields = {});
    bool removeFact(FactEntry* entry);
    bool removeFact(const QString& name, const QVariantMap& selector = {});
    bool updateFact(const QString& name, const QVariantMap& selector, const QVariantMap& fields);

    QList<FactEntry*> facts(const QString& name = QString()) const;
    FactEntry* getEntry(const QString& name, const QVariantMap& selector = {}) const;
    QList<FactEntry*> getEntriesByName(const QString& name) const;

    bool getFieldByName(const QString& name, const QString& field, QVariant& value) const;
    bool getFieldByEntry(FactEntry* entry, const QString& field, QVariant& value) const;
    void setFieldByEntry(FactEntry* entry, const QString& field, const QVariant& value);

    int addFactWatch(const QString& factName, FactWatchType type, FactWatchCallback callback);
    int addFieldWatch(const QString& factName, const QVariantMap& selector, const QString& fieldName, FieldWatchCallback callback);
    bool removeWatch(int id);

signals:
    void factInserted(FactEntry* entry);
    void factRemoved(const QString& name, FactEntry* entry);
    void factUpdated(FactEntry* entry, const QString& fieldName, const QVariant& value);

private:
    struct FactWatch {
        int id = 0;
        QString factName;
        FactWatchType type = WatchInsert;
        FactWatchCallback callback;
    };

    struct FieldWatch {
        int id = 0;
        QString factName;
        QVariantMap selector;
        QString fieldName;
        FieldWatchCallback callback;
    };

    bool matches(FactEntry* entry, const QVariantMap& selector) const;
    void notifyFactWatches(FactEntry* entry, FactWatchType type);
    void notifyFieldWatches(FactEntry* entry, const QString& fieldName, const QVariant& value);

    QList<FactEntry*> m_facts;
    QVector<FactWatch> m_factWatches;
    QVector<FieldWatch> m_fieldWatches;
    int m_nextWatchId = 1;

    static FactStore* s_instance;
};

#endif // FACTSTORE_H
