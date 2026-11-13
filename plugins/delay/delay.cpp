/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM delay plugin (basic timer scheduling).
 */

#include "delay.h"

#include <QDebug>

QString DelayPlugin::name() const
{
    return QStringLiteral("delay");
}

void DelayPlugin::init(QObject* context)
{
    Q_UNUSED(context);
    qDebug() << "delay plugin initialized";
}

void DelayPlugin::destroy()
{
    for (QTimer* timer : m_timers.values()) {
        timer->stop();
        timer->deleteLater();
    }
    m_timers.clear();
    qDebug() << "delay plugin destroyed";
}

void DelayPlugin::delayExecution(unsigned int delayMs, const QString& id)
{
    if (id.isEmpty())
        return;

    if (m_timers.contains(id)) {
        m_timers[id]->stop();
        m_timers[id]->deleteLater();
        m_timers.remove(id);
    }

    QTimer* timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, [this, id]() {
        qDebug() << "delay: timer fired for" << id;
        m_timers.remove(id);
        emit delayExpired(id);
    });
    m_timers[id] = timer;
    timer->start(static_cast<int>(delayMs));
    qDebug() << "delay: scheduled" << id << "for" << delayMs << "ms";
}

bool DelayPlugin::cancelDelay(const QString& id)
{
    if (!m_timers.contains(id))
        return false;
    m_timers[id]->stop();
    m_timers[id]->deleteLater();
    m_timers.remove(id);
    qDebug() << "delay: cancelled" << id;
    return true;
}

bool DelayPlugin::hasDelay(const QString& id) const
{
    return m_timers.contains(id);
}

// Plugin instance is created by Qt's plugin system.