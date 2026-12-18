#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

class Server : public QObject
{
    Q_OBJECT
public:
    explicit Server(QObject *parent = nullptr);
    ~Server();

    bool startServer();

private slots:
    // Called automatically when a client attempts to connect
    void acceptTheConnection();

    // Called automatically when data sent by a client is fully available to the server
    void respondToConnection();

    // Called automatically when client has closed the connection
    void connectionAboutToClose();

private:

    // Variable (socket) to store listening tcpserver
    QTcpServer tcpServer;

    // Variable (socket) to store newly established connection with the client
    QTcpSocket* connectionSoc;

signals:
};

#endif // SERVER_H
