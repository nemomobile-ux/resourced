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

    QByteArray data = socket->readAll();
    qDebug() << "console: input:" << data.trimmed();
    socket->write("OK\n");
}

void ConsolePlugin::handleDisconnected(QTcpSocket* socket)
{
    if (!socket)
        return;

    m_clients.removeAll(socket);
    socket->deleteLater();
    qDebug() << "console: client disconnected";
}

extern "C" void* createPlugin()
{
    return new ConsolePlugin();
}