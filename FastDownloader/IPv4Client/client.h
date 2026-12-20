#ifndef CLIENT_H
#define CLIENT_H

#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QByteArray>
#include <vector>
#include "worker.h"
#include "protocol.h"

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

    void startDownloading();

public slots:
    void connectToServer();
    void listInfo();
    void listFile(const QString& filename);
    void download(const QString& filename);
    void quit();

    void acceptWorkerConnected();
    void acceptWorkerError();
    void acceptWorkerFinnished();

private slots:
    void connectionInit();
    void handleError(QAbstractSocket::SocketError err);

    void parseMessage();

private:
    void parseClientConnectedMessages(const QByteArray& msg);
    void createWorkers();
    void destroyWorkers();

private:
    enum class State {START, CLIENT_CONNECTING, CLIENT_IDLE, WAIT_WORKERS, DOWNLOADING};
    State clientState = State::START;

    static constexpr int MAX_WORKERS = 4;

    QTcpSocket tcpSocket;
    QByteArray receiveBuffer;

    bool downloadPending = false;
    QString downloadFileName;
    qint64 downloadSize = 0;

    int numConnectedWorkers_ = 0;
    int numFinnishedWorkers_ = 0;

    QList<Worker*> workers_;
};

#endif // CLIENT_H
