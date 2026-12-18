#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSet>
#include "clienthandle.h"

#define PORT 27000

class Server : public QTcpServer
{
    Q_OBJECT
public:
    explicit Server(QObject *parent = nullptr);
    ~Server();

    bool startServer();
    void stopServer();

private slots:

private:
    void incomingConnection(qintptr socketDescriptor) override;
    QSet<ClientHandle*> clientThreads;

signals:
};

#endif // SERVER_H
