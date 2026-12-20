#include "client.h"

Client::Client(QObject *parent) : QObject{parent} {
    connect(&tcpSocket, SIGNAL(connected()), this, SLOT(connectionInit()));

    connect(&tcpSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(handleError(QAbstractSocket::SocketError)));
}

void Client::connectToServer() {
    // Attempt to connect to server
    tcpSocket.connectToHost(SERVER_IP6_ADDRESS, SERVER_PORT, QIODevice::ReadWrite, QAbstractSocket::IPv6Protocol);

}


void Client::connectionInit() {
    qDebug() << "Successfully connected";
    sendMessageToServer("test\n");

    connect(&tcpSocket, SIGNAL(readyRead()), this, SLOT(dataArrived()));
}


void Client::sendMessageToServer(QString msg) {
    // Check if the connection is open. ie, if we are connected to a server
    if (!tcpSocket.isOpen()) {
        qCritical() << "Not connected to a server.";
        return;
    }

    // write() returns number of bytes written to device, or -1 if an error occured
    qint64 written = tcpSocket.write(msg.toUtf8());
    if (written == -1) {
        qCritical() << "Error sending data to server.";
        return;
    }
}

void Client::endConnection() {
    // Close the socket.
    tcpSocket.close();
}


void Client::handleError(QAbstractSocket::SocketError err) {
    // Pop-up to notify an error. tcpSocket.errorString() automatically gets an error message (in english).
    qCritical() << "Error connecting to server: " + tcpSocket.errorString();

    // Formally close the connection
    tcpSocket.close();
}

void Client::dataArrived() {
    // Read the data that we receive
    // Maximum read MAX_MESSAGE_LENGTH (256) bytes
    QByteArray buf = tcpSocket.read(256);

    // Print the server response to the console
    qDebug() << "Server response: " << QString(buf);

}