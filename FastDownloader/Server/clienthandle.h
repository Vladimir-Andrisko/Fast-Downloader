#ifndef CLIENTHANDLE_H
#define CLIENTHANDLE_H

#include <QThread>
#include <QTcpSocket>

#define MAX_MESSAGE_LENGTH 1024

class ClientHandle : public QThread
{
    Q_OBJECT

public:
    ClientHandle(qintptr socketDescriptor, QObject *parent);

    void run() override;

signals:
    void error(QAbstractSocket::SocketError socketError);

private:
    enum class state {CLIENT_CONNECTED, TRANSFERING, WAIT_ACK};

    void msgHandle(QTcpSocket& socket);
    qintptr socketDescriptor_;
};

#endif // CLIENTHANDLE_H
