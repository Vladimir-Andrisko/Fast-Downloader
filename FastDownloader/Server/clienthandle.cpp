#include "clienthandle.h"

ClientHandle::ClientHandle(qintptr socketDescriptor, QObject *parent) : QThread(parent) {
    this->socketDescriptor_ = socketDescriptor;
}

void ClientHandle::run() {
    QTcpSocket socket;

    if (!socket.setSocketDescriptor(socketDescriptor_)) {
        emit error(socket.error());
        return;
    }

    qDebug() << "Client "
             << socket.peerAddress().toString()
             << ":" << socket.peerPort()
             << " on thread: "
             << QThread::currentThreadId();

    connect(&socket, &QTcpSocket::readyRead, &socket, [this, &socket](){
        msgHandle(socket);
    });

    connect(&socket, &QTcpSocket::disconnected, &socket, [this, &socket]() {
        qDebug() << "Client: "
                 << socket.peerAddress().toString()
                 << ":" << socket.peerPort()
                 << " disconnected!\n";
        quit();
    });

    exec();
}

void ClientHandle::msgHandle(QTcpSocket& socket) {
    QByteArray buf;


    buf = socket.read(MAX_MESSAGE_LENGTH);


    QString bufString = QString(buf);


    qDebug() << "Message from client: ";
    qDebug() << bufString;


    bufString = bufString.toUpper();
    socket.write(bufString.toUtf8());
}