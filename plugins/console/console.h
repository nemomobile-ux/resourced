/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef CONSOLEPLUGIN_H
#define CONSOLEPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QHostAddress>
#include <QList>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

class ConsolePlugin : public ResourcePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.nemomobile.resourced.ResourcePlugin/1.0")
    Q_INTERFACES(ResourcePlugin)
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

private:
    void handleNewConnection();
    void handleReadyRead(QTcpSocket* socket);
    void handleDisconnected(QTcpSocket* socket);
    void loadConfig(QObject* context);

    QTcpServer* m_server = nullptr;
    QList<QTcpSocket*> m_clients;
    QHostAddress m_address = QHostAddress::Any;
    quint16 m_port = 7777;
};

#endif // CONSOLEPLUGIN_H
