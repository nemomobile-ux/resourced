/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef CONSOLEPLUGIN_H
#define CONSOLEPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <functional>

class ConsolePlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    using CommandHandler = std::function<QString(const QString& command, const QStringList& args)>;

    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

    // In-process compatibility API for other plugins
    bool registerCommand(const QString& name, CommandHandler handler);
    bool unregisterCommand(const QString& name);
    int writeToClient(const QString& text);

public slots:
    // Convenience slots
    QString executeCommand(const QString& line);

private:
    void handleNewConnection();
    void handleReadyRead(QTcpSocket* socket);
    void handleDisconnected(QTcpSocket* socket);
    void loadConfig(QObject* context);
    void processLine(QTcpSocket* socket, const QString& line);
    void registerBuiltinCommands();

    QTcpServer* m_server = nullptr;
    QList<QTcpSocket*> m_clients;
    QHostAddress m_address = QHostAddress::Any;
    quint16 m_port = 7777;
    bool m_allowMultiple = false;
    QHash<QTcpSocket*, QByteArray> m_buffers;
    QHash<QString, CommandHandler> m_commands;
};

#endif // CONSOLEPLUGIN_H
