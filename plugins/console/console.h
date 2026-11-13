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

class ConsoleEndpoint : public QObject {
    Q_OBJECT
public:
    using InputHandler = std::function<void(int id, const QString& line)>;
    using OpenedHandler = std::function<void(int id, QTcpSocket* socket)>;
    using ClosedHandler = std::function<void(int id)>;

    ConsoleEndpoint(const QString& endpoint, bool allowMultiple, QObject* parent = nullptr);
    ~ConsoleEndpoint() override;

    bool start();
    void stop();

    int id() const { return m_id; }
    QString endpoint() const { return m_endpoint; }
    int write(const QByteArray& data);

    void setHandlers(OpenedHandler opened, ClosedHandler closed, InputHandler input);

signals:
    void lineReceived(int id, const QString& line);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();

private:
    void processBuffer(QTcpSocket* socket);

    int m_id = -1;
    QString m_endpoint;
    bool m_allowMultiple = false;
    QHostAddress m_address = QHostAddress::Any;
    quint16 m_port = 0;
    QTcpServer* m_server = nullptr;
    QList<QTcpSocket*> m_clients;
    QHash<QTcpSocket*, QByteArray> m_buffers;

    OpenedHandler m_opened;
    ClosedHandler m_closed;
    InputHandler m_input;
};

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

    ConsoleEndpoint* endpointById(int id) const;

public slots:
    QString executeCommand(const QString& line);
    int writeToClient(const QString& text);
    int openConsole(const QString& endpoint, bool allowMultiple = false);
    int closeConsole(int id);
    int writeConsole(int id, const QString& text);

private:
    void loadConfig(QObject* context);
    void registerBuiltinCommands();
    void ensureDefaultEndpoint();

    ConsoleEndpoint* m_defaultEndpoint = nullptr;
    QList<ConsoleEndpoint*> m_endpoints;

    QHostAddress m_address = QHostAddress::Any;
    quint16 m_port = 7777;
    bool m_allowMultiple = false;
    QHash<QString, CommandHandler> m_commands;
};

#endif // CONSOLEPLUGIN_H
