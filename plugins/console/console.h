/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 */

#ifndef CONSOLEPLUGIN_H
#define CONSOLEPLUGIN_H

#include "plugin/resourceplugin.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QList>

class ConsolePlugin : public ResourcePlugin {
public:
    QString name() const override;
    void init(QObject* context) override;
    void destroy() override;

private:
    void handleNewConnection();
    void handleReadyRead(QTcpSocket* socket);
    void handleDisconnected(QTcpSocket* socket);

    QTcpServer* m_server = nullptr;
    QList<QTcpSocket*> m_clients;
};

#endif // CONSOLEPLUGIN_H