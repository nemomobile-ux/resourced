/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * Qt6 console plugin (OHM behavior-compatible transport/command shim).
 */

#include "console.h"

#include <QDebug>
#include <QHostAddress>
#include <QRegularExpression>
#include <QSettings>
#include <QStringList>

namespace {
const char* kBusyMessage = "Only a single console allowed and is already active.\n";
}

QString ConsolePlugin::name() const
{
    return QStringLiteral("console");
}

void ConsolePlugin::loadConfig(QObject* context)
{
    QString configFile;
    if (context)
        configFile = context->property("configFile").toString();
    if (configFile.isEmpty())
        configFile = QStringLiteral("/etc/resourced.conf");

    QSettings settings(configFile, QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("Console"));
    m_port = static_cast<quint16>(settings.value(QStringLiteral("Port"), 7777).toUInt());
    const QString addr = settings.value(QStringLiteral("Address"), QStringLiteral("0.0.0.0")).toString();
    m_allowMultiple = settings.value(QStringLiteral("AllowMultiple"), false).toBool();
    settings.endGroup();

    if (addr == QLatin1String("127.0.0.1") || addr == QLatin1String("localhost"))
        m_address = QHostAddress::LocalHost;
    else if (addr == QLatin1String("::") || addr == QLatin1String("any"))
        m_address = QHostAddress::Any;
    else {
        QHostAddress parsed(addr);
        m_address = parsed.isNull() ? QHostAddress::Any : parsed;
    }
}

void ConsolePlugin::registerBuiltinCommands()
{
    registerCommand(QStringLiteral("help"), [this](const QString&, const QStringList&) {
        QStringList names = m_commands.keys();
        names.sort();
        return QStringLiteral("commands: %1\n").arg(names.join(QLatin1Char(' ')));
    });

    registerCommand(QStringLiteral("quit"), [](const QString&, const QStringList&) {
        return QStringLiteral("__QUIT__\n");
    });
    registerCommand(QStringLiteral("exit"), m_commands.value(QStringLiteral("quit")));

    registerCommand(QStringLiteral("status"), [](const QString&, const QStringList&) {
        return QStringLiteral("resourced console ready\n");
    });

    registerCommand(QStringLiteral("plugins"), [](const QString&, const QStringList&) {
        // Basic info; could be extended by querying PluginManager from context.
        return QStringLiteral("console active\n");
    });
}

void ConsolePlugin::init(QObject* context)
{
    loadConfig(context);

    if (context)
        context->setProperty("consolePlugin", QVariant::fromValue(static_cast<QObject*>(this)));

    registerBuiltinCommands();

    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, [this]() { handleNewConnection(); });

    if (!m_server->listen(m_address, m_port)) {
        qDebug() << "console: failed to listen on" << m_address.toString() << m_port << ":" << m_server->errorString();
    } else {
        qDebug() << "console: listening on" << m_address.toString() << m_port;
    }
}

void ConsolePlugin::destroy()
{
    for (QTcpSocket* socket : m_clients) {
        socket->disconnectFromHost();
        socket->deleteLater();
    }
    m_clients.clear();
    m_buffers.clear();
    m_commands.clear();

    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }

    qDebug() << "console plugin destroyed";
}

bool ConsolePlugin::registerCommand(const QString& name, CommandHandler handler)
{
    if (name.isEmpty() || !handler)
        return false;
    m_commands.insert(name, handler);
    return true;
}

bool ConsolePlugin::unregisterCommand(const QString& name)
{
    return m_commands.remove(name) > 0;
}

int ConsolePlugin::writeToClient(const QString& text)
{
    int written = 0;
    const QByteArray data = text.toUtf8();
    for (QTcpSocket* s : m_clients) {
        if (s)
            written += s->write(data);
    }
    return written;
}

void ConsolePlugin::handleNewConnection()
{
    if (!m_server)
        return;

    while (m_server->hasPendingConnections()) {
        QTcpSocket* socket = m_server->nextPendingConnection();

        if (!m_allowMultiple && !m_clients.isEmpty()) {
            socket->write(kBusyMessage);
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }

        m_clients.append(socket);
        m_buffers.insert(socket, QByteArray());
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { handleReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() { handleDisconnected(socket); });
        qDebug() << "console: new connection from" << socket->peerAddress().toString();
    }
}

QString ConsolePlugin::executeCommand(const QString& line)
{
    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty())
        return QString();

    const QStringList parts = trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (parts.isEmpty())
        return QString();

    const QString cmd = parts.first();
    const QStringList args = parts.mid(1);

    auto it = m_commands.find(cmd);
    if (it == m_commands.end())
        return QStringLiteral("unknown command\n");
    return it.value()(cmd, args);
}

void ConsolePlugin::processLine(QTcpSocket* socket, const QString& line)
{
    const QString response = executeCommand(line);
    if (response == QLatin1String("__QUIT__\n")) {
        socket->write("bye\n");
        socket->disconnectFromHost();
        return;
    }
    if (!response.isEmpty())
        socket->write(response.toUtf8());
}

void ConsolePlugin::handleReadyRead(QTcpSocket* socket)
{
    if (!socket)
        return;

    QByteArray& buf = m_buffers[socket];
    buf.append(socket->readAll());

    // OHM-like line parsing: split on \r, handle optional \n after \r.
    int start = 0;
    for (int i = 0; i < buf.size(); ++i) {
        if (buf.at(i) == '\r') {
            const QByteArray lineBytes = buf.mid(start, i - start);
            int skip = 1;
            if (i + 1 < buf.size() && buf.at(i + 1) == '\n')
                skip = 2;
            start = i + skip;
            i += skip - 1;
            processLine(socket, QString::fromUtf8(lineBytes));
            if (!m_clients.contains(socket))
                return; // disconnected
        } else if (buf.at(i) == '\n') {
            // Also accept plain \n for convenience.
            const QByteArray lineBytes = buf.mid(start, i - start);
            start = i + 1;
            processLine(socket, QString::fromUtf8(lineBytes));
            if (!m_clients.contains(socket))
                return;
        }
    }

    if (start > 0)
        buf.remove(0, start);
}

void ConsolePlugin::handleDisconnected(QTcpSocket* socket)
{
    if (!socket)
        return;

    m_clients.removeAll(socket);
    m_buffers.remove(socket);
    socket->deleteLater();
    qDebug() << "console: client disconnected";
}
