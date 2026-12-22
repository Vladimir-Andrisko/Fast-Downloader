#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSet>
#include "clienthandle.h"
#include "protocol.h"

class Server : public QTcpServer
{
    Q_OBJECT
public:
    explicit Server(QObject *Parent = nullptr);
    ~Server();

    bool StartServer();
    void StopServer();

private slots:

private:
    void incomingConnection(qintptr SocketDescriptor) override;
    QSet<ClientHandle*> ClientThreads;

signals:
};

#endif // SERVER_H