#include "client.h"

Client::Client(QObject *parent) : QObject{parent} {
    connect(&tcpSocket,SIGNAL(connected()), this, SLOT(connectionInit()));

    // handleError( ); is called if an error occurs when connecting to the server
    // connect(&tcpSocket,SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(handleError(QAbstractSocket::SocketError)));
}

void Client::connectToServer()
{
    // Attempt to connect to server
    tcpSocket.connectToHost(SERVER_IP_ADDRESS, SERVER_PORT, QIODevice::ReadWrite, QAbstractSocket::IPv4Protocol);

}

void Client::connectionInit() {
    qDebug() << "Successfully connected";

    // dataArrived(); is called when the data has arrived from the server
    // connect(&tcpSocket,SIGNAL(readyRead()),this, SLOT(dataArrived()));
}
