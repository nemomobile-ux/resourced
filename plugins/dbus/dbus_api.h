/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * OHM-like in-process D-Bus compatibility API for resourced plugins.
 */

#ifndef DBUS_API_H
#define DBUS_API_H

#include <QObject>
#include <QString>
#include <QVariant>

class DbusApi {
public:
    explicit DbusApi(QObject* dbusPlugin = nullptr) : m_plugin(dbusPlugin) {}

    static QObject* fromContext(QObject* context)
    {
        if (!context)
            return nullptr;
        return context->property("dbusPlugin").value<QObject*>();
    }

    void setPlugin(QObject* dbusPlugin) { m_plugin = dbusPlugin; }
    QObject* plugin() const { return m_plugin; }

    bool addWatch(const QString& busType, const QString& name)
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "addWatch", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, name)) && ok;
    }

    bool delWatch(const QString& busType, const QString& name)
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "delWatch", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, name)) && ok;
    }

    bool addSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature = QString(), const QString& sender = QString())
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "addSignal", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, path),
                                                     Q_ARG(QString, interfaceName), Q_ARG(QString, member),
                                                     Q_ARG(QString, signature), Q_ARG(QString, sender)) && ok;
    }

    bool delSignal(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature = QString(), const QString& sender = QString())
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "delSignal", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, path),
                                                     Q_ARG(QString, interfaceName), Q_ARG(QString, member),
                                                     Q_ARG(QString, signature), Q_ARG(QString, sender)) && ok;
    }

    bool addMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature = QString())
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "addMethod", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, path),
                                                     Q_ARG(QString, interfaceName), Q_ARG(QString, member),
                                                     Q_ARG(QString, signature)) && ok;
    }

    bool delMethod(const QString& busType, const QString& path, const QString& interfaceName,
                   const QString& member, const QString& signature = QString())
    {
        bool ok = false;
        return m_plugin && QMetaObject::invokeMethod(m_plugin, "delMethod", Qt::DirectConnection,
                                                     Q_RETURN_ARG(bool, ok),
                                                     Q_ARG(QString, busType), Q_ARG(QString, path),
                                                     Q_ARG(QString, interfaceName), Q_ARG(QString, member),
                                                     Q_ARG(QString, signature)) && ok;
    }

private:
    QObject* m_plugin = nullptr;
};

#endif // DBUS_API_H
