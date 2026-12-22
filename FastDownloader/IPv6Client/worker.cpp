#include "worker.h"

Worker::Worker(const QString& FileName, qint64 Offset, qint64 Size, QObject* Parent) : QThread(Parent) {
    TargetFileName = FileName;
    SegmentOffset = Offset;
    SegmentSize = Size;
}

void Worker::run() {
    QFile File(TargetFileName);

    if (!File.open(QIODevice::ReadWrite) || !File.seek(SegmentOffset)) {
        emit WorkerError();
        return;
    }

    QTcpSocket Socket;

    connect(&Socket, &QTcpSocket::connected, &Socket, [this](){
        WorkerState = State::WorkerReady;
        emit WorkerConnected();
    });

    connect(&Socket, &QTcpSocket::readyRead, &Socket, [this, &Socket, &File](){
        ParseMessage(Socket, File);
    });

    connect(&Socket, &QTcpSocket::errorOccurred, &Socket, [this](QAbstractSocket::SocketError){
        emit WorkerError();
        quit();
    });

    connect(this, &Worker::DownloadRequested, &Socket, [this, &Socket](){
        StartWorking(Socket);
    });

    Socket.connectToHost(ServerIPv6Address, ServerPort, QIODeviceBase::ReadWrite, QAbstractSocket::IPv6Protocol);

    exec();
}

void Worker::StartWorking(QTcpSocket& Socket) {
    if (WorkerState != State::WorkerReady) return;

    QByteArray Message = QByteArray(Get) + Separator + TargetFileName.toUtf8()
                         + Separator + QByteArray::number(SegmentOffset) + Separator
                         + QByteArray::number(SegmentSize) + MessageEnd;

    WorkerState = State::WorkerDownloading;
    Socket.write(EncryptBytes(Message));
}

void Worker::ParseMessage(QTcpSocket& Socket, QFile& File) {
    if (WorkerState != State::WorkerDownloading) return;

    ReceiveBuffer.append(Socket.readAll());

    while (true) {
        if (ExpectedBlockSize == -1) {
            int End = ReceiveBuffer.indexOf('\n');
            if (End == -1) return;

            QByteArray Header = DecryptBytes(ReceiveBuffer.left(End));
            ReceiveBuffer.remove(0, End + 1);

            if (Header == "data\rdone") {
                if (ReceivedSize != SegmentSize || !File.flush()) {
                    emit WorkerError();
                } else {
                    emit WorkerFinished();
                }

                Socket.disconnectFromHost();
                quit();
                return;
            }

            if (Header == "data\rerror") {
                emit WorkerError();
                quit();
                return;
            }

            QList<QByteArray> Params = Header.split('\r');

            bool Valid;
            qint64 BlockSize = Params[1].toLongLong(&Valid);

            if (!Valid) {
                emit WorkerError();
                quit();
                return;
            }

            ExpectedBlockSize = BlockSize;
        }

        if (ReceiveBuffer.size() < ExpectedBlockSize)
            return;

        QByteArray BlockData = DecryptBytes(ReceiveBuffer.left(ExpectedBlockSize));

        if (BlockData.isEmpty() || BlockData.size() > SegmentSize - ReceivedSize || File.write(BlockData) != BlockData.size()) {
            emit WorkerError();
            quit();
            return;
        }

        ReceiveBuffer.remove(0, ExpectedBlockSize);
        ReceivedSize += BlockData.size();
        ExpectedBlockSize = -1;

        if (ReceivedSize < SegmentSize)
            Socket.write(EncryptBytes(QByteArray(Ack) + MessageEnd));
    }
}