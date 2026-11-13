/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM fsif (FactStore interface) plugin.
 */

#include "fsif.h"

#include "factstore/factstore.h"

#include <QDebug>

QString FsifPlugin::name() const
{
    return QStringLiteral("fsif");
}

void FsifPlugin::init(QObject* context)
{
    QObject* parent = context ? context : this;

    if (FactStore::instance()) {
        m_factStore = FactStore::instance();
    } else {
        m_factStore = new FactStore(parent);
        FactStore::setInstance(m_factStore);
    }

    if (context)
        context->setProperty("factStore", QVariant::fromValue(static_cast<QObject*>(m_factStore)));

    qDebug() << "fsif plugin initialized (fact store ready)";
}

void FsifPlugin::destroy()
{
    if (m_factStore && FactStore::instance() == m_factStore)
        FactStore::setInstance(nullptr);
    m_factStore = nullptr;
    qDebug() << "fsif plugin destroyed";
}
