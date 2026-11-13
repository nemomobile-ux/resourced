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
static int s_nextConsoleId = 1;
}

ConsoleEndpoint::ConsoleEndpoint(const QString& endpoint, bool allowMultiple, QObject* parent)
    : QObject(parent)
    , m_id(s_nextConsoleId++)
    , m_endpoint(endpoint)
    , m_allowMultiple(allowMultiple)
{
    const int colon = endpoint.lastIndexOf(':');
    QString addr = endpoint.left(colon);
    QString portStr = endpoint.mid(colon + 1);
    if (colon < 0) {
        addr = QStringLiteral("0.0.0.0");
        portStr = endpoint;
    }
    if (addr == QLatin1String("127.0.0.1") || addr == QLatin1String("localhost"))
        m_address = QHostAddress::LocalHost;
    else if (addr == QLatin1String("::") || addr == QLatin1String("any") || addr.isEmpty())
        m_address = QHostAddress::Any;
    else {
        QHostAddress parsed(addr);
        m_address = parsed.isNull() ? QHostAddress::Any : parsed;
    }
    m_port = static_cast<quint16>(portStr.toUInt());
}

ConsoleEndpoint::~ConsoleEndpoint()
{
    stop();
}

bool ConsoleEndpoint::start()
{
    if (m_server)
        return true;
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &ConsoleEndpoint::onNewConnection);
    if (!m_server->listen(m_address, m_port)) {
        qWarning() << "console endpoint failed to listen on" << m_endpoint << ":" << m_server->errorString();
        m_server->deleteLater();
        m_server = nullptr;
        return false;
    }
    qDebug() << "console endpoint listening on" << m_address.toString() << m_port;
    return true;
}

void ConsoleEndpoint::stop()
{
    for (QTcpSocket* socket : m_clients) {
        if (m_closed)
            m_closed(m_id);
        socket->disconnectFromHost();
        socket->deleteLater();
    }
    m_clients.clear();
    m_buffers.clear();

    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }
}

void ConsoleEndpoint::setHandlers(OpenedHandler opened, ClosedHandler closed, InputHandler input)
{
    m_opened = opened;
    m_closed = closed;
    m_input = input;
}

int ConsoleEndpoint::write(const QByteArray& data)
{
    int written = 0;
    for (QTcpSocket* s : m_clients) {
        if (s)
            written += s->write(data);
    }
    return written;
}

void ConsoleEndpoint::onNewConnection()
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
        connect(socket, &QTcpSocket::readyRead, this, &ConsoleEndpoint::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &ConsoleEndpoint::onDisconnected);

        if (m_opened)
            m_opened(m_id, socket);
    }
}

void ConsoleEndpoint::processBuffer(QTcpSocket* socket)
{
    QByteArray& buf = m_buffers[socket];
    int start = 0;
    for (int i = 0; i < buf.size(); ++i) {
        if (buf.at(i) == '\r') {
            const QByteArray lineBytes = buf.mid(start, i - start);
            int skip = 1;
            if (i + 1 < buf.size() && buf.at(i + 1) == '\n')
                skip = 2;
            start = i + skip;
            i += skip - 1;
            const QString line = QString::fromUtf8(lineBytes);
            emit lineReceived(m_id, line);
            if (m_input)
                m_input(m_id, line);
            if (!m_clients.contains(socket))
                return;
        } else if (buf.at(i) == '\n') {
            const QByteArray lineBytes = buf.mid(start, i - start);
            start = i + 1;
            const QString line = QString::fromUtf8(lineBytes);
            emit lineReceived(m_id, line);
            if (m_input)
                m_input(m_id, line);
            if (!m_clients.contains(socket))
                return;
        }
    }
    if (start > 0)
        buf.remove(0, start);
}

void ConsoleEndpoint::onReadyRead()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket)
        return;
    m_buffers[socket].append(socket->readAll());
    processBuffer(socket);
}

void ConsoleEndpoint::onDisconnected()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket)
        return;
    m_clients.removeAll(socket);
    m_buffers.remove(socket);
    if (m_closed)
        m_closed(m_id);
    socket->deleteLater();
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
        return QStringLiteral("console active\n");
    });
}

void ConsolePlugin::ensureDefaultEndpoint()
{
    const QString endpoint = QStringLiteral("%1:%2").arg(m_address.toString()).arg(m_port);
    m_defaultEndpoint = new ConsoleEndpoint(endpoint, m_allowMultiple, this);
    m_defaultEndpoint->setHandlers(nullptr, nullptr, [this](int, const QString& line) {
        // Default endpoint uses built-in command processor via queued write to connected clients.
        // We don't have direct socket ref here; command responses handled by executeCommand path
        // through a separate mechanism below is not wired per-socket. Simpler: handle via signal in future.
        Q_UNUSED(line);
    });
    // Better: connect lineReceived to process and respond per endpoint clients.
    connect(m_defaultEndpoint, &ConsoleEndpoint::lineReceived, this, [this](int, const QString& line) {
        if (!m_defaultEndpoint)
            return;
        const QString response = executeCommand(line);
        if (response == QLatin1String("__QUIT__\n")) {
            m_defaultEndpoint->write("bye\n");
            // disconnect all clients
            // handled by clients on read? easier to stop/start or iterate; keep simple: close endpoint clients via stop/start not ideal
            // For now, just close server side by stopping endpoint connections through write of bye and let client close.
        } else if (!response.isEmpty()) {
            m_defaultEndpoint->write(response.toUtf8());
        }
    });
    if (m_defaultEndpoint->start())
        m_endpoints.append(m_defaultEndpoint);
}

void ConsolePlugin::init(QObject* context)
{
    loadConfig(context);

    if (context)
        context->setProperty("consolePlugin", QVariant::fromValue(static_cast<QObject*>(this)));

    registerBuiltinCommands();
    ensureDefaultEndpoint();

    qDebug() << "console plugin initialized";
}

void ConsolePlugin::destroy()
{
    for (ConsoleEndpoint* ep : m_endpoints) {
        if (ep)
            ep->stop();
    }
    qDeleteAll(m_endpoints);
    m_endpoints.clear();
    m_defaultEndpoint = nullptr;
    m_commands.clear();

    qDebug() << "console plugin destroyed";
}

bool ConsolePlugin::registerCommand(const QString& name, CommandHandler handler)
{
    if (name.isEmpty() || !handler)
        return false;
    m_commands.insert(name, handler);
    if (name == QLatin1String("quit") || name == QLatin1String("exit")) {
        // keep both mapped if either registered
    }
    return true;
}

bool ConsolePlugin::unregisterCommand(const QString& name)
{
    return m_commands.remove(name) > 0;
}

int ConsolePlugin::writeToClient(const QString& text)
{
    int written = 0;
    for (ConsoleEndpoint* ep : m_endpoints) {
        if (ep)
            written += ep->write(text.toUtf8());
    }
    return written;
}

int ConsolePlugin::openConsole(const QString& endpoint, bool allowMultiple)
{
    ConsoleEndpoint* ep = new ConsoleEndpoint(endpoint, allowMultiple, this);
    if (!ep->start()) {
        delete ep;
        return -1;
    }
    m_endpoints.append(ep);
    return ep->id();
}

int ConsolePlugin::closeConsole(int id)
{
    for (int i = 0; i < m_endpoints.size(); ++i) {
        if (m_endpoints[i] && m_endpoints[i]->id() == id) {
            m_endpoints[i]->stop();
            delete m_endpoints.takeAt(i);
            return 0;
        }
    }
    return -1;
}

int ConsolePlugin::writeConsole(int id, const QString& text)
{
    ConsoleEndpoint* ep = endpointById(id);
    if (!ep)
        return -1;
    return ep->write(text.toUtf8());
}

ConsoleEndpoint* ConsolePlugin::endpointById(int id) const
{
    for (ConsoleEndpoint* ep : m_endpoints) {
        if (ep && ep->id() == id)
            return ep;
    }
    return nullptr;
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
