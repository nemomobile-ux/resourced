/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 port of the OHM console plugin (basic TCP console).
 */

#include "console.h"

#include <QDebug>
#include <QHostAddress>

QString ConsolePlugin::name() const
{
    return QStringLiteral("console");
}

void ConsolePlugin::init(QObject* context)
{
    Q_UNUSED(context);

    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, [this]() { handleNewConnection(); });

    if (!m_server->listen(QHostAddress::Any, 7777)) {
        qDebug() << "console: failed to listen on port 7777:" << m_server->errorString();
    } else {
        qDebug() << "console: listening on port 7777";
    }
}

void ConsolePlugin::destroy()
{
    for (QTcpSocket* socket : m_clients) {
        socket->disconnectFromHost();
        socket->deleteLater();
    }
    m_clients.clear();

    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }

    qDebug() << "console plugin destroyed";
}

void ConsolePlugin::handleNewConnection()
{
    if (!m_server)
        return;

    while (m_server->hasPendingConnections()) {
        QTcpSocket* socket = m_server->nextPendingConnection();
        m_clients.append(socket);
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { handleReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() { handleDisconnected(socket); });
        qDebug() << "console: new connection from" << socket->peerAddress().toString();
        socket->write("Console connected.\n");
    }
}

void ConsolePlugin::handleReadyRead(QTcpSocket* socket)
{
    if (!socket)
        return;

    while (socket->canReadLine()) {
        QByteArray line = socket->readLine().trimmed();
        const QString cmd = QString::fromUtf8(line);

        if (cmd.isEmpty())
            continue;

        qDebug() << "console: command:" << cmd;

        if (cmd == QLatin1String("quit") || cmd == QLatin1String("exit")) {
            socket->write("bye\n");
            socket->disconnectFromHost();
            return;
        } else if (cmd == QLatin1String("help")) {
            socket->write("commands: help, quit, plugins\n");
        } else if (cmd == QLatin1String("plugins")) {
            socket->write("console plugin active\n");
        } else {
            socket->write("unknown command\n");
        }
    }
}

void ConsolePlugin::handleDisconnected(QTcpSocket* socket)
{
    if (!socket)
        return;

    m_clients.removeAll(socket);
    socket->deleteLater();
    qDebug() << "console: client disconnected";
}

// Plugin instance is created by Qt's plugin system.