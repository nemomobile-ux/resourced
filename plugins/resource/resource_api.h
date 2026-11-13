/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef RESOURCE_API_H
#define RESOURCE_API_H

#include <QObject>
#include <QString>
#include <QVariant>

class ResourceApi {
public:
    explicit ResourceApi(QObject* resourcePlugin = nullptr) : m_plugin(resourcePlugin) {}

    static QObject* fromContext(QObject* context)
    {
        if (!context)
            return nullptr;
        return context->property("resourcePlugin").value<QObject*>();
    }

    void setPlugin(QObject* plugin) { m_plugin = plugin; }
    QObject* plugin() const { return m_plugin; }

    quintptr restimerAdd(uint delayMs)
    {
        quintptr id = 0;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "restimerAdd", Qt::DirectConnection,
                                      Q_RETURN_ARG(quintptr, id), Q_ARG(uint, delayMs));
        }
        return id;
    }

    void restimerDel(quintptr timerId)
    {
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "restimerDel", Qt::DirectConnection,
                                      Q_ARG(quintptr, timerId));
        }
    }

private:
    QObject* m_plugin = nullptr;
};

#endif // RESOURCE_API_H
