#include "client.h"

Client::Client(QObject *parent) : QObject{parent} {
    connect(&tcpSocket, SIGNAL(connected()), this, SLOT(connectionInit()));
    connect(&tcpSocket, &QTcpSocket::errorOccurred, this, &Client::handleError);

}

void Client::connectToServer() {
    clientState = State::CLIENT_CONNECTING;
    tcpSocket.connectToHost(SERVER_IP_ADDRESS, SERVER_PORT, QIODevice::ReadWrite, QAbstractSocket::IPv4Protocol);
}

void Client::handleError(QAbstractSocket::SocketError err) {
    emit errorOccurred(QString("Socket error %1: %2")
                          .arg(static_cast<int>(err))
                          .arg(tcpSocket.errorString()));

    if (clientState == State::CLIENT_CONNECTING) {
        clientState = State::START;
    }
}

void Client::connectionInit() {
    clientState = State::CLIENT_IDLE;
    emit connected();

    connect(&tcpSocket, &QTcpSocket::readyRead, this, &Client::parseMessage);
}

void Client::parseMessage() {
    receiveBuffer.append(tcpSocket.readAll());

    int end;
    while ((end = receiveBuffer.indexOf('\n')) != -1) {
        QByteArray msg = receiveBuffer.left(end);
        receiveBuffer.remove(0, end + 1);

        switch (clientState) {
        case State::CLIENT_IDLE:
            parseClientConnectedMessages(msg);
            break;
        case State::DOWNLOADING:
            break;
        case State::WAIT_WORKERS:
            break;
        case State::START:
            break;
        case State::CLIENT_CONNECTING:
            break;
        }
    }

}

void Client::listInfo() {
    if (clientState != State::CLIENT_IDLE) {
        return;
    }

    QByteArray msg = QByteArray(LIST) + SEPARATOR + "all" + MSG_END;
    tcpSocket.write(msg);
}

void Client::listFile(const QString& filename) {
    if (clientState != State::CLIENT_IDLE) {
        return;
    }

    QByteArray msg = QByteArray(LIST) + SEPARATOR + filename.toUtf8() + MSG_END;
    tcpSocket.write(msg);
}

void Client::download(const QString& filename) {
    if (clientState != State::CLIENT_IDLE) {
        return;
    }

    QByteArray msg = QByteArray(LIST) + SEPARATOR + filename.toUtf8() + MSG_END;
    downloadPending = true;
    tcpSocket.write(msg);
}

void Client::quit() {
    if (clientState != State::CLIENT_IDLE) {
        return;
    }

}

void Client::parseClientConnectedMessages(const QByteArray& msg) {
    QList<QByteArray> params = msg.split('\r');

    if (params[2] == "all") {
        if (params[1] == QByteArray(1, ERROR)) {
            emit errorOccurred("Failed to retrieve file list.");
            return;
        }

        QStringList files;

        for (int i = 3; i < params.size(); i++) {
            files.append(QString::fromUtf8(params[i]));
        }

        emit signalFileList(files.join("\n"));

    } else {
        QString filename = QString::fromUtf8(params[2]);

        if (params[1] == QByteArray(1, ERROR)) {
            emit errorOccurred("Failed to retrieve file information: " + filename);
            return;
        }

        qint64 size = params[3].toLongLong();

        if (downloadPending) {
            downloadPending = false;
            downloadSize = size;

            // create async madafakas
            clientState = State::WAIT_WORKERS;
        } else {
            emit signalFileInfo(filename, size);
        }
    }
}