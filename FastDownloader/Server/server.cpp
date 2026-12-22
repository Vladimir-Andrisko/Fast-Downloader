#include "server.h"

Server::Server(QObject *Parent) : QTcpServer(Parent) {

}

Server::~Server() {
    StopServer();
    qDebug() << "Closing server.\n";
}

void Server::incomingConnection(qintptr SocketDescriptor) {
    ClientHandle* Thread = new ClientHandle(SocketDescriptor, this);

    ClientThreads.insert(Thread);

    connect(Thread, &QThread::finished, this, [this, Thread](){
        ClientThreads.remove(Thread);
        Thread->deleteLater();
    });

    Thread->start();
}

bool Server::StartServer() {
    bool Status = listen(QHostAddress::Any, ServerPort);

    if (Status == true) {
        qDebug() << "Server started. Server now listening on port " << QString::number(ServerPort);
    } else {
        qDebug() << "Server Start failure:" << errorString();
    }

    return Status;
}

void Server::StopServer() {
    close();

    const auto Threads = ClientThreads.values();

    for (ClientHandle* Thread : Threads) {
        Thread->quit();
    }

    for (ClientHandle* Thread : Threads) {
        Thread->wait();
    }
}