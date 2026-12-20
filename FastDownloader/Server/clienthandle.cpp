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

    transferFile = new QFile(&socket);

    ackTimer = new QTimer(&socket);
    ackTimer->setSingleShot(true);

    connect(ackTimer, &QTimer::timeout, &socket, [this, &socket]() {
        handleWaitAck(socket, {}, true);
    });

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
    receiveBuffer.append(socket.readAll());

    qsizetype pos;

    while ((pos = receiveBuffer.indexOf('\n')) != -1) {
        QByteArray message = decryptBytes(receiveBuffer.left(pos));
        receiveBuffer.remove(0, pos + 1);

        switch (clientState) {
            case State::CLIENT_CONNECTED:
                parseMessage(socket, message);

                if (clientState == State::TRANSFERING)
                    handleTransfering(socket);
                break;

            case State::TRANSFERING:
                handleTransfering(socket);
                break;

            case State::WAIT_ACK:
                handleWaitAck(socket, message, false);

                if (clientState == State::TRANSFERING) {
                    QTimer::singleShot(TRANSFER_DELAY_MS, &socket, [this, &socket]() {
                        if (clientState == State::TRANSFERING)
                            handleTransfering(socket);
                    });
                }
                break;
        }
    }
}

void ClientHandle::parseMessage(QTcpSocket& socket, const QByteArray& msg) {
    QList<QByteArray> params = msg.split('\r');
    params[0] = params[0].toUpper();

    // List (all) and List (file)
    if (params[0] == LIST && params.size() == 2) {
        if (params[1] == "all") {
            sendFileList(socket);
        } else {
            QString filename = QString::fromUtf8(params[1]);
            sendFileInfo(socket, filename);
        }
    }
    // Get (file, seg, size)
    else if (params[0] == GET && params.size() == 4) {

        QString filename = QString::fromUtf8(params[1]);

        bool okSegment, okSize;
        qint64 segment = params[2].toLongLong(&okSegment);
        qint64 size = params[3].toLongLong(&okSize);

        if (!okSegment || !okSize || segment < 0 || size <= 0) {
            qDebug() << "Invalid arguments for downlaod: \n";
            socket.write(encryptBytes(DATA_ERROR));
            return;
        }

        if (getData(filename, segment)) {
            remainingSize = size;
            clientState = State::TRANSFERING;
        } else {
            qDebug() << "Error opening: " << filename << " file\n";
            socket.write(encryptBytes(DATA_ERROR));
        }

    } else if (params[0] == DISCONNECT && params.size() == 1) {
        socket.disconnectFromHost();
    }
}

void ClientHandle::handleTransfering(QTcpSocket& socket) {


    qint64 size = qMin(remainingSize, BLOCK_SIZE);
    QByteArray data = transferFile->read(size);

    QByteArray encryptedData = encryptBytes(data);

    socket.write(encryptBytes(dataHeader(encryptedData.size())));
    socket.write(encryptedData);

    remainingSize -= data.size();

    if (remainingSize == 0) {

        socket.write(encryptBytes(DATA_DONE));
        transferFile->close();
        clientState = State::CLIENT_CONNECTED;

    } else {

        clientState = State::WAIT_ACK;
        ackTimer->start(ACK_TIMER_TIMEOUT_MS);
    }
}

void ClientHandle::handleWaitAck(QTcpSocket& socket, const QByteArray& message, bool timeout) {

    if (timeout) {
        ackTimer->stop();

        socket.write(encryptBytes(DATA_ERROR));

        transferFile->close();
        clientState = State::CLIENT_CONNECTED;

    } else if (message.toUpper() == ACK) {
        ackTimer->stop();
        clientState = State::TRANSFERING;
    }
}

void ClientHandle::sendFileList(QTcpSocket& socket) {
    QDir database_dir(DATABASE_DIR);

    QByteArray response = QByteArray(LIST_RESPONSE) + SEPARATOR;

    if (!database_dir.exists()) {
        response += ERROR;
        response += "\rall\n";
        socket.write(encryptBytes(response));
        return;
    }

    const QStringList files = database_dir.entryList(QDir::Files);

    response += SUCCESS;
    response += "\rall";

    for (const QString& filename : files) {
        response += SEPARATOR;
        response += filename.toUtf8();
    }

    response += MSG_END;
    socket.write(encryptBytes(response));
}

void ClientHandle::sendFileInfo(QTcpSocket& socket, const QString& filename) {
    QDir database_dir(DATABASE_DIR);
    QFileInfo file(database_dir.filePath(filename));

    QByteArray response = QByteArray(LIST_RESPONSE) + SEPARATOR;

    if (!file.exists() || !file.isFile() || !file.isReadable()) {
        response += ERROR;
        response += SEPARATOR;
        response += filename.toUtf8();
        response += MSG_END;

        socket.write(encryptBytes(response));
        return;
    }

    response += SUCCESS;
    response += SEPARATOR;
    response += filename.toUtf8();
    response += SEPARATOR;
    response += QByteArray::number(file.size());
    response += MSG_END;

    socket.write(encryptBytes(response));
}
