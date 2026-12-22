#include "clienthandle.h"

ClientHandle::ClientHandle(qintptr Descriptor, QObject *Parent) : QThread(Parent) {
    this->SocketDescriptor = Descriptor;
}

void ClientHandle::run() {
    QTcpSocket Socket;

    if (!Socket.setSocketDescriptor(SocketDescriptor)) {
        emit SocketErrorOccurred(Socket.error());
        return;
    }

    qDebug() << "Client "
             << Socket.peerAddress().toString()
             << ":" << Socket.peerPort()
             << " on thread: "
             << QThread::currentThreadId();

    TransferFile = new QFile(&Socket);

    AckTimer = new QTimer(&Socket);
    AckTimer->setSingleShot(true);

    connect(AckTimer, &QTimer::timeout, &Socket, [this, &Socket]() {
        HandleWaitAck(Socket, {}, true);
    });

    connect(&Socket, &QTcpSocket::readyRead, &Socket, [this, &Socket](){
        HandleMessage(Socket);
    });

    connect(&Socket, &QTcpSocket::disconnected, &Socket, [this, &Socket]() {
        qDebug() << "Client: "
                 << Socket.peerAddress().toString()
                 << ":" << Socket.peerPort()
                 << " disconnected!\n";
        quit();
    });

    exec();
}

void ClientHandle::HandleMessage(QTcpSocket& Socket) {
    ReceiveBuffer.append(Socket.readAll());

    qsizetype Position;

    while ((Position = ReceiveBuffer.indexOf('\n')) != -1) {
        QByteArray Message = DecryptBytes(ReceiveBuffer.left(Position));
        ReceiveBuffer.remove(0, Position + 1);

        switch (ClientState) {
        case State::ClientConnected:
            ParseMessage(Socket, Message);

            if (ClientState == State::Transferring)
                HandleTransfer(Socket);
            break;

        case State::Transferring:
            HandleTransfer(Socket);
            break;

        case State::WaitAck:
            HandleWaitAck(Socket, Message, false);

            if (ClientState == State::Transferring) {
                QTimer::singleShot(TransferDelayMs, &Socket, [this, &Socket]() {
                    if (ClientState == State::Transferring)
                        HandleTransfer(Socket);
                });
            }
            break;
        }
    }
}

void ClientHandle::ParseMessage(QTcpSocket& Socket, const QByteArray& Message) {
    QList<QByteArray> Params = Message.split('\r');
    Params[0] = Params[0].toUpper();

    // List (all) and List (file)
    if (Params[0] == List && Params.size() == 2) {
        if (Params[1] == "all") {
            SendFileList(Socket);
        } else {
            QString FileName = QString::fromUtf8(Params[1]);
            SendFileInfo(Socket, FileName);
        }
    }
    // Get (file, seg, size)
    else if (Params[0] == Get && Params.size() == 4) {

        QString FileName = QString::fromUtf8(Params[1]);

        bool ValidSegment, ValidSize;
        qint64 Segment = Params[2].toLongLong(&ValidSegment);
        qint64 Size = Params[3].toLongLong(&ValidSize);

        if (!ValidSegment || !ValidSize || Segment < 0 || Size <= 0) {
            qDebug() << "Invalid arguments for downlaod: \n";
            Socket.write(EncryptBytes(DataError));
            return;
        }

        if (GetData(FileName, Segment)) {
            RemainingSize = Size;
            ClientState = State::Transferring;
        } else {
            qDebug() << "Error opening: " << FileName << " file\n";
            Socket.write(EncryptBytes(DataError));
        }

    } else if (Params[0] == Disconnect && Params.size() == 1) {
        Socket.disconnectFromHost();
    }
}

void ClientHandle::HandleTransfer(QTcpSocket& Socket) {


    qint64 Size = qMin(RemainingSize, BlockSize);
    QByteArray BlockData = TransferFile->read(Size);

    QByteArray EncryptedData = EncryptBytes(BlockData);

    Socket.write(EncryptBytes(DataHeader(EncryptedData.size())));
    Socket.write(EncryptedData);

    RemainingSize -= BlockData.size();

    if (RemainingSize == 0) {

        Socket.write(EncryptBytes(DataDone));
        TransferFile->close();
        ClientState = State::ClientConnected;

    } else {

        ClientState = State::WaitAck;
        AckTimer->start(AckTimeoutMs);
    }
}

void ClientHandle::HandleWaitAck(QTcpSocket& Socket, const QByteArray& Message, bool Timeout) {

    if (Timeout) {
        AckTimer->stop();

        Socket.write(EncryptBytes(DataError));

        TransferFile->close();
        ClientState = State::ClientConnected;

    } else if (Message.toUpper() == Ack) {
        AckTimer->stop();
        ClientState = State::Transferring;
    }
}

void ClientHandle::SendFileList(QTcpSocket& Socket) {
    QDir DatabaseDir(DatabasePath);

    QByteArray Response = QByteArray(ListResponse) + Separator;

    if (!DatabaseDir.exists()) {
        Response += Error;
        Response += "\rall\n";
        Socket.write(EncryptBytes(Response));
        return;
    }

    const QStringList Files = DatabaseDir.entryList(QDir::Files);

    Response += Success;
    Response += "\rall";

    for (const QString& FileName : Files) {
        Response += Separator;
        Response += FileName.toUtf8();
    }

    Response += MessageEnd;
    Socket.write(EncryptBytes(Response));
}

void ClientHandle::SendFileInfo(QTcpSocket& Socket, const QString& FileName) {
    QDir DatabaseDir(DatabasePath);
    QFileInfo File(DatabaseDir.filePath(FileName));

    QByteArray Response = QByteArray(ListResponse) + Separator;

    if (!File.exists() || !File.isFile() || !File.isReadable()) {
        Response += Error;
        Response += Separator;
        Response += FileName.toUtf8();
        Response += MessageEnd;

        Socket.write(EncryptBytes(Response));
        return;
    }

    Response += Success;
    Response += Separator;
    Response += FileName.toUtf8();
    Response += Separator;
    Response += QByteArray::number(File.size());
    Response += MessageEnd;

    Socket.write(EncryptBytes(Response));
}