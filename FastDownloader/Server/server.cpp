#include "server.h"

Server::Server(QObject *parent) : QTcpServer(parent) {

}

Server::~Server() {
    stopServer();
    qDebug() << "Closing server.\n";
}

void Server::incomingConnection(qintptr socketDescriptor) {
    ClientHandle* thread = new ClientHandle(socketDescriptor, this);

    clientThreads.insert(thread);

    connect(thread, &QThread::finished, this, [this, thread](){
        clientThreads.remove(thread);
        thread->deleteLater();
    });

    thread->start();
}

bool Server::startServer() {
    bool status = listen(QHostAddress::Any, PORT);

    // Check if the server did start correctly or not
    if (status == true) {
        qDebug() << "Server started. Server now listening on port " << QString::number(PORT);
    } else {
        qDebug() << "Server Start failure:" << errorString();
    }

    return status;
}

void Server::stopServer() {
    close();

    const auto threads = clientThreads.values();

    for (ClientHandle* thread : threads) {
        thread->quit();
    }

    for (ClientHandle* thread : threads) {
        thread->wait();
    }
}