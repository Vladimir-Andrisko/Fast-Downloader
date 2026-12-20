#ifndef CLIENT_H
#define CLIENT_H

#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QByteArray>
#include "protocol.h"

#define SERVER_IP_ADDRESS "127.0.0.1"
#define SERVER_PORT 27000

class Client : public QObject
{
    Q_OBJECT
public:
    explicit Client(QObject *parent = nullptr);

signals:
    void connected();
    void errorOccurred(const QString& message);
    void signalFileList(const QString& files);
    void signalFileInfo(const QString& filename, qint64 size);
    void signalDownloadFinished();

public slots:
    void connectToServer();
    void listInfo();
    void listFile(const QString& filename);
    void download(const QString& filename);
    void quit();

private slots:
    void connectionInit();
    void handleError(QAbstractSocket::SocketError err);

    void parseMessage();

private:
    void parseClientConnectedMessages(const QByteArray& msg);

private:
    enum class State {START, CLIENT_CONNECTING, CLIENT_IDLE, WAIT_WORKERS, DOWNLOADING};
    static constexpr int MAX_WORKERS = 4;

    QTcpSocket tcpSocket;
    State clientState = State::START;

    QByteArray receiveBuffer;

    bool downloadPending = false;
    qint64 downloadSize = 0;
};

#endif // CLIENT_H
