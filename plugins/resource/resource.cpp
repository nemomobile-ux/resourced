/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 "resource" plugin compatibility layer for resourced.
 * Provides selected OHM resource-plugin services (timers/fact integration).
 */

#include "resource.h"

#include "factstore/factstore.h"

#include <QDebug>

QString ResourcePluginCompat::name() const
{
    return QStringLiteral("resource");
}

void ResourcePluginCompat::init(QObject* context)
{
    m_context = context;
    if (context)
        m_factStore = qobject_cast<FactStore*>(context->property("factStore").value<QObject*>());
    if (!m_factStore)
        m_factStore = FactStore::instance();

    setupFactStore();

    if (context)
        context->setProperty("resourcePlugin", QVariant::fromValue(static_cast<QObject*>(this)));

    // ResourceManager event integration can be connected here when needed.
    // Keeping this plugin as a compatibility/service layer for resourced.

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
