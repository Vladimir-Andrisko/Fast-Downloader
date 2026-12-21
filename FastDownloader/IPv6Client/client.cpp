#include "client.h"

Client::Client(QObject *parent) : QObject{parent} {
    connect(&tcpSocket, SIGNAL(connected()), this, SLOT(connectionInit()));
    connect(&tcpSocket, &QTcpSocket::errorOccurred, this, &Client::handleError);

}

void Client::connectToServer() {
    clientState = State::CLIENT_CONNECTING;
    tcpSocket.connectToHost(SERVER_IP6_ADDRESS, SERVER_PORT, QIODevice::ReadWrite, QAbstractSocket::IPv6Protocol);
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
        QByteArray msg = decryptBytes(receiveBuffer.left(end));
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
    if (clientState != State::CLIENT_IDLE) return;

    QByteArray msg = QByteArray(LIST) + SEPARATOR + "all" + MSG_END;
    tcpSocket.write(encryptBytes(msg));
}

void Client::listFile(const QString& filename) {
    if (clientState != State::CLIENT_IDLE) return;

    QByteArray msg = QByteArray(LIST) + SEPARATOR + filename.toUtf8() + MSG_END;
    tcpSocket.write(encryptBytes(msg));
}

void Client::download(const QString& filename) {
    if (clientState != State::CLIENT_IDLE) return;


    QByteArray msg = QByteArray(LIST) + SEPARATOR + filename.toUtf8() + MSG_END;
    downloadPending = true;
    tcpSocket.write(encryptBytes(msg));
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
            downloadPending = false;
            emit errorOccurred("Failed to retrieve file information: " + filename);
            return;
        }

        qint64 size = params[3].toLongLong();

        if (downloadPending) {
            downloadPending = false;
            downloadSize = size;
            downloadFileName = filename;

            clientState = State::WAIT_WORKERS;
            createWorkers();
        } else {
            emit signalFileInfo(filename, size);
        }
    }
}

void Client::createWorkers() {
    const qint64 segmentSize = downloadSize / MAX_WORKERS;

    numConnectedWorkers_ = 0;
    numFinnishedWorkers_ = 0;

    QFile file(downloadFileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || !file.resize(downloadSize)) {
        emit errorOccurred("Cannot create output file!\n");
        clientState = State::CLIENT_IDLE;
        return;
    }

    file.close();

    for (int i = 0; i < MAX_WORKERS; i++) {
        qint64 offset = i * segmentSize;

        qint64 size = (i == MAX_WORKERS-1) ? downloadSize - offset : segmentSize;
        Worker* worker = new Worker(downloadFileName, offset, size, this);

        connect(worker, &Worker::workerConnected, this, &Client::acceptWorkerConnected);
        connect(worker, &Worker::workerError, this, &Client::acceptWorkerError);
        connect(worker, &Worker::workerFinnished, this, &Client::acceptWorkerFinnished);
        connect(this, &Client::startDownloading, worker, &Worker::downloadRequested);

        workers_.append(worker);
        worker->start();
    }
}

void Client::acceptWorkerConnected() {
    if (clientState != State::WAIT_WORKERS) return;

    numConnectedWorkers_++;

    if (numConnectedWorkers_ == MAX_WORKERS) {
        workerErrorCount = 0;
        emit startDownloading();
        downloadTimer.start();
        clientState = State::DOWNLOADING;
    }

}

void Client::acceptWorkerError() {
    clientState = State::CLIENT_IDLE;

    workerErrorCount++;

    if (workerErrorCount == 1) {
        emit errorOccurred("Workers failed");
    }
    destroyWorkers();

}

void Client::acceptWorkerFinnished() {
    if (clientState != State::DOWNLOADING) return;

    numFinnishedWorkers_++;

    if (numFinnishedWorkers_ == MAX_WORKERS) {
        destroyWorkers();
        emit signalDownloadFinished();

        qint64 ms = downloadTimer.elapsed();
        qDebug() << "Download time: " << ms << "ms\n";

        double speed = downloadSize * 1000.0 / (MAX_MESSAGE_LENGTH * ms);
        qDebug() << "Average download speed: " << speed << "KiB/s\n";

        clientState = State::CLIENT_IDLE;
    }
}

void Client::destroyWorkers() {
    for (Worker* worker : workers_) {
        worker->quit();
    }

    for (Worker* worker : workers_) {
        worker->wait();
        worker->deleteLater();
    }

    workers_.clear();
}
