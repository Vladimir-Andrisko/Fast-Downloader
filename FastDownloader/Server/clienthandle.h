#ifndef CLIENTHANDLE_H
#define CLIENTHANDLE_H

#include <QThread>
#include <QTcpSocket>
#include <QTimer>
#include <QFile>
#include <QDir>
#include "protocol.h"

class ClientHandle : public QThread
{
    Q_OBJECT

public:
    ClientHandle(qintptr socketDescriptor, QObject *parent);

    void run() override;

signals:
    void error(QAbstractSocket::SocketError socketError);

private:
    enum class State {CLIENT_CONNECTED, TRANSFERING, WAIT_ACK};
    static constexpr int ACK_TIMER_TIMEOUT_MS = 5000;
    static constexpr qint64 BLOCK_SIZE = 1024;
    static constexpr int TRANSFER_DELAY_MS = 1000;
    static constexpr char DATABASE_DIR[] = "database";

    void msgHandle(QTcpSocket& socket);
    void parseMessage(QTcpSocket& socket, const QByteArray& msg);
    void handleTransfering(QTcpSocket& socket);
    void handleWaitAck(QTcpSocket& socket, const QByteArray& message, bool timeout);
    inline bool getData(const QString& filename, qint64 segment) {
        QDir database_dir(DATABASE_DIR);

        transferFile->setFileName(database_dir.filePath(filename));

        qDebug() << "Working directory:" << QDir::currentPath();
        qDebug() << "File path:" << QFileInfo(*transferFile).absoluteFilePath();
        qDebug() << "File exists:" << transferFile->exists();

        if (!transferFile->open(QIODevice::ReadOnly)) {
            qDebug() << "File error:" << transferFile->errorString();
            return false;
        }

        if (!transferFile->seek(segment)) {
            transferFile->close();
            return false;
        }

        return true;
    }
    void sendFileList(QTcpSocket& socket);
    void sendFileInfo(QTcpSocket& socket, const QString& filename);

    qintptr socketDescriptor_;
    QByteArray receiveBuffer;

    QFile* transferFile = nullptr;
    QTimer* ackTimer = nullptr;
    qint64 remainingSize = 0;

    State clientState = State::CLIENT_CONNECTED;
};

#endif // CLIENTHANDLE_H
