#include "worker.h"

Worker::Worker(const QString& filename, qint64 offset, qint64 size, QObject* parent) : QThread(parent) {
    filename_ = filename;
    offset_ = offset;
    size_ = size;
}

void Worker::run() {
    QFile file(filename_);

    if (!file.open(QIODevice::ReadWrite) || !file.seek(offset_)) {
        emit workerError();
        return;
    }

    QTcpSocket socket;

    connect(&socket, &QTcpSocket::connected, &socket, [this](){
        workerState = State::WORKER_READY;
        emit workerConnected();
    });

    connect(&socket, &QTcpSocket::readyRead, &socket, [this, &socket, &file](){
        parseMessage(socket, file);
    });

    connect(&socket, &QTcpSocket::errorOccurred, &socket, [this](QAbstractSocket::SocketError){
        emit workerError();
        quit();
    });

    connect(this, &Worker::downloadRequested, &socket, [this, &socket](){
        startWorking(socket);
    });

    socket.connectToHost(SERVER_IP6_ADDRESS, SERVER_PORT, QIODeviceBase::ReadWrite, QAbstractSocket::IPv6Protocol);

    exec();
}

void Worker::startWorking(QTcpSocket& socket) {
    if (workerState != State::WORKER_READY) return;

    QByteArray msg = QByteArray(GET) + SEPARATOR + filename_.toUtf8()
                     + SEPARATOR + QByteArray::number(offset_) + SEPARATOR
                     + QByteArray::number(size_) + MSG_END;

    workerState = State::WORKER_DOWNLOADING;
    socket.write(encryptBytes(msg));
}

void Worker::parseMessage(QTcpSocket& socket, QFile& file) {
    if (workerState != State::WORKER_DOWNLOADING) return;

    receiveBuffer_.append(socket.readAll());

    while (true) {
        if (expectedBlockSize_ == -1) {
            int end = receiveBuffer_.indexOf('\n');
            if (end == -1) return;

            QByteArray header = decryptBytes(receiveBuffer_.left(end));
            receiveBuffer_.remove(0, end + 1);

            if (header == "data\rdone") {
                if (receivedSize_ != size_ || !file.flush()) {
                    emit workerError();
                } else {
                    emit workerFinnished();
                }

                socket.disconnectFromHost();
                quit();
                return;
            }

            if (header == "data\rerror") {
                emit workerError();
                quit();
                return;
            }

            QList<QByteArray> params = header.split('\r');

            bool ok;
            qint64 blockSize = params[1].toLongLong(&ok);

            if (!ok) {
                emit workerError();
                quit();
                return;
            }

            expectedBlockSize_ = blockSize;
        }

        if (receiveBuffer_.size() < expectedBlockSize_)
            return;

        QByteArray data = decryptBytes(receiveBuffer_.left(expectedBlockSize_));

        if (data.isEmpty() || data.size() > size_ - receivedSize_ || file.write(data) != data.size()) {
            emit workerError();
            quit();
            return;
        }

        receiveBuffer_.remove(0, expectedBlockSize_);
        receivedSize_ += data.size();
        expectedBlockSize_ = -1;

        if (receivedSize_ < size_)
            socket.write(encryptBytes(QByteArray(ACK) + MSG_END));
    }
}
