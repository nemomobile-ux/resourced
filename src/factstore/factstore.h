/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef FACTSTORE_H
#define FACTSTORE_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVector>

class FactEntry : public QObject {
    Q_OBJECT
public:
    explicit FactEntry(const QString& name, QObject* parent = nullptr);
    QString name() const { return m_name; }

    void setField(const QString& key, const QVariant& value);
    QVariant field(const QString& key) const;
    bool hasField(const QString& key) const;
    QVariantMap fields() const { return m_fields; }

private:
    QString m_name;
    QVariantMap m_fields;
};

class FactStore : public QObject {
    Q_OBJECT
public:
    explicit FactStore(QObject* parent = nullptr);

    FactEntry* addFact(const QString& name, const QVariantMap& fields = {});
    bool removeFact(FactEntry* entry);
    QList<FactEntry*> facts(const QString& name = QString()) const;
    FactEntry* findFact(const QString& name, const QVariantMap& selector = {}) const;

signals:
    void factInserted(FactEntry* entry);
    void factRemoved(const QString& name);
    void factUpdated(FactEntry* entry, const QString& fieldName);

private:
    bool matches(FactEntry* entry, const QVariantMap& selector) const;
    QList<FactEntry*> m_facts;
};

#endif // FACTSTORE_H
