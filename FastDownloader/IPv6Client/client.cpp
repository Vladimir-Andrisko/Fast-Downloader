#include "client.h"

Client::Client(QObject *Parent) : QObject{Parent} {
    connect(&TcpSocket, SIGNAL(connected()), this, SLOT(ConnectionInit()));
    connect(&TcpSocket, &QTcpSocket::errorOccurred, this, &Client::HandleError);

}

void Client::ConnectToServer() {
    ClientState = State::ClientConnecting;
    TcpSocket.connectToHost(ServerIPv6Address, ServerPort, QIODevice::ReadWrite, QAbstractSocket::IPv6Protocol);
}

void Client::HandleError(QAbstractSocket::SocketError ErrorCode) {
    emit ErrorOccurred(QString("Socket error %1: %2")
                           .arg(static_cast<int>(ErrorCode))
                           .arg(TcpSocket.errorString()));

    if (ClientState == State::ClientConnecting) {
        ClientState = State::Start;
    }
}

void Client::ConnectionInit() {
    ClientState = State::ClientIdle;
    emit Connected();

    connect(&TcpSocket, &QTcpSocket::readyRead, this, &Client::ParseMessage);
}

void Client::ParseMessage() {
    ReceiveBuffer.append(TcpSocket.readAll());

    int End;
    while ((End = ReceiveBuffer.indexOf('\n')) != -1) {
        QByteArray Message = DecryptBytes(ReceiveBuffer.left(End));
        ReceiveBuffer.remove(0, End + 1);

        switch (ClientState) {
        case State::ClientIdle:
            ParseListResponse(Message);
            break;
        case State::Downloading:
            break;
        case State::WaitWorkers:
            break;
        case State::Start:
            break;
        case State::ClientConnecting:
            break;
        }
    }

}

void Client::ListInfo() {
    if (ClientState != State::ClientIdle) return;

    QByteArray Message = QByteArray(List) + Separator + "all" + MessageEnd;
    TcpSocket.write(EncryptBytes(Message));
}

void Client::ListFile(const QString& FileName) {
    if (ClientState != State::ClientIdle) return;

    QByteArray Message = QByteArray(List) + Separator + FileName.toUtf8() + MessageEnd;
    TcpSocket.write(EncryptBytes(Message));
}

void Client::Download(const QString& FileName) {
    if (ClientState != State::ClientIdle) return;


    QByteArray Message = QByteArray(List) + Separator + FileName.toUtf8() + MessageEnd;
    DownloadPending = true;
    TcpSocket.write(EncryptBytes(Message));
}

void Client::Quit() {
    if (ClientState != State::ClientIdle) {
        return;
    }

}

void Client::ParseListResponse(const QByteArray& Message) {
    QList<QByteArray> Params = Message.split('\r');

    if (Params[2] == "all") {
        if (Params[1] == QByteArray(1, Error)) {
            emit ErrorOccurred("Failed to retrieve file list.");
            return;
        }

        QStringList Files;

        for (int Index = 3; Index < Params.size(); Index++) {
            Files.append(QString::fromUtf8(Params[Index]));
        }

        emit SignalFileList(Files.join("\n"));

    } else {
        QString FileName = QString::fromUtf8(Params[2]);

        if (Params[1] == QByteArray(1, Error)) {
            DownloadPending = false;
            emit ErrorOccurred("Failed to retrieve file information: " + FileName);
            return;
        }

        qint64 Size = Params[3].toLongLong();

        if (DownloadPending) {
            DownloadPending = false;
            DownloadSize = Size;
            DownloadFileName = FileName;

            ClientState = State::WaitWorkers;
            CreateWorkers();
        } else {
            emit SignalFileInfo(FileName, Size);
        }
    }
}

void Client::CreateWorkers() {
    const qint64 SegmentSize = DownloadSize / MaxWorkers;

    ConnectedWorkers = 0;
    FinishedWorkers = 0;

    QFile File(DownloadFileName);

    if (!File.open(QIODevice::WriteOnly | QIODevice::Truncate) || !File.resize(DownloadSize)) {
        emit ErrorOccurred("Cannot create output file!\n");
        ClientState = State::ClientIdle;
        return;
    }

    File.close();

    for (int Index = 0; Index < MaxWorkers; Index++) {
        qint64 Offset = Index * SegmentSize;

        qint64 Size = (Index == MaxWorkers-1) ? DownloadSize - Offset : SegmentSize;
        Worker* NewWorker = new Worker(DownloadFileName, Offset, Size, this);

        connect(NewWorker, &Worker::WorkerConnected, this, &Client::OnWorkerConnected);
        connect(NewWorker, &Worker::WorkerError, this, &Client::OnWorkerError);
        connect(NewWorker, &Worker::WorkerFinished, this, &Client::OnWorkerFinished);
        connect(this, &Client::StartDownloading, NewWorker, &Worker::DownloadRequested);

        Workers.append(NewWorker);
        NewWorker->start();
    }
}

void Client::OnWorkerConnected() {
    if (ClientState != State::WaitWorkers) return;

    ConnectedWorkers++;

    if (ConnectedWorkers == MaxWorkers) {
        WorkerErrorCount = 0;
        emit StartDownloading();
        DownloadTimer.start();
        ClientState = State::Downloading;
    }

}

void Client::OnWorkerError() {
    ClientState = State::ClientIdle;

    WorkerErrorCount++;

    if (WorkerErrorCount == 1) {
        emit ErrorOccurred("Workers failed");
    }
    DestroyWorkers();

}

void Client::OnWorkerFinished() {
    if (ClientState != State::Downloading) return;

    FinishedWorkers++;

    if (FinishedWorkers == MaxWorkers) {
        DestroyWorkers();
        emit DownloadFinished();

        qint64 ElapsedMs = DownloadTimer.elapsed();
        qDebug() << "Download time: " << ElapsedMs << "ms\n";

        double Speed = DownloadSize * 1000.0 / (MaxMessageLength * ElapsedMs);
        qDebug() << "Average download speed: " << Speed << "KiB/s\n";

        ClientState = State::ClientIdle;
    }
}

void Client::DestroyWorkers() {
    for (Worker* CurrentWorker : Workers) {
        CurrentWorker->quit();
    }

    for (Worker* CurrentWorker : Workers) {
        CurrentWorker->wait();
        CurrentWorker->deleteLater();
    }

    Workers.clear();
}