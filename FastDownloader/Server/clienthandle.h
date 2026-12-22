#ifndef CLIENTHANDLE_H
#define CLIENTHANDLE_H

#include <QThread>
#include <QTcpSocket>
#include <QTimer>
#include <QFile>
#include <QDir>
#include "protocol.h"
#include "playfair.h"

class ClientHandle : public QThread
{
    Q_OBJECT

public:
    ClientHandle(qintptr Descriptor, QObject *Parent);

    void run() override;

signals:
    void SocketErrorOccurred(QAbstractSocket::SocketError SocketError);

private:
    enum class State {ClientConnected, Transferring, WaitAck};

    static constexpr int AckTimeoutMs = 5000;
    static constexpr qint64 BlockSize = MaxMessageLength;
    static constexpr int TransferDelayMs = 1000;
    static constexpr char DatabasePath[] = "database";

    void HandleMessage(QTcpSocket& Socket);
    void ParseMessage(QTcpSocket& Socket, const QByteArray& Message);
    void HandleTransfer(QTcpSocket& Socket);
    void HandleWaitAck(QTcpSocket& Socket, const QByteArray& Message, bool Timeout);
    inline bool GetData(const QString& FileName, qint64 Segment) {
        QDir DatabaseDir(DatabasePath);

        TransferFile->setFileName(DatabaseDir.filePath(FileName));

        if (!TransferFile->open(QIODevice::ReadOnly)) {
            qDebug() << "File error:" << TransferFile->errorString();
            return false;
        }

        if (!TransferFile->seek(Segment)) {
            TransferFile->close();
            return false;
        }

        return true;
    }
    void SendFileList(QTcpSocket& Socket);
    void SendFileInfo(QTcpSocket& Socket, const QString& FileName);

    qintptr SocketDescriptor;
    QByteArray ReceiveBuffer;

    QFile* TransferFile = nullptr;
    QTimer* AckTimer = nullptr;
    qint64 RemainingSize = 0;

    State ClientState = State::ClientConnected;
};

#endif // CLIENTHANDLE_H