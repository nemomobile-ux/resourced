/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef CONSOLE_API_H
#define CONSOLE_API_H

#include <QObject>
#include <QString>
#include <QVariant>

class ConsoleApi {
public:
    explicit ConsoleApi(QObject* consolePlugin = nullptr) : m_plugin(consolePlugin) {}

    static QObject* fromContext(QObject* context)
    {
        if (!context)
            return nullptr;
        return context->property("consolePlugin").value<QObject*>();
    }

    void setPlugin(QObject* consolePlugin) { m_plugin = consolePlugin; }
    QObject* plugin() const { return m_plugin; }

    QString executeCommand(const QString& line)
    {
        QString result;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "executeCommand", Qt::DirectConnection,
                                      Q_RETURN_ARG(QString, result), Q_ARG(QString, line));
        }
        return result;
    }

    int write(const QString& text)
    {
        int written = 0;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "writeToClient", Qt::DirectConnection,
                                      Q_RETURN_ARG(int, written), Q_ARG(QString, text));
        }
        return written;
    }

    int openConsole(const QString& endpoint, bool allowMultiple = false)
    {
        int id = -1;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "openConsole", Qt::DirectConnection,
                                      Q_RETURN_ARG(int, id),
                                      Q_ARG(QString, endpoint), Q_ARG(bool, allowMultiple));
        }
        return id;
    }

    int closeConsole(int id)
    {
        int ret = -1;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "closeConsole", Qt::DirectConnection,
                                      Q_RETURN_ARG(int, ret), Q_ARG(int, id));
        }
        return ret;
    }

    int writeConsole(int id, const QString& text)
    {
        int written = -1;
        if (m_plugin) {
            QMetaObject::invokeMethod(m_plugin, "writeConsole", Qt::DirectConnection,
                                      Q_RETURN_ARG(int, written),
                                      Q_ARG(int, id), Q_ARG(QString, text));
        }
        return written;
    }

private:
    QObject* m_plugin = nullptr;
};

#endif // CONSOLE_API_H
