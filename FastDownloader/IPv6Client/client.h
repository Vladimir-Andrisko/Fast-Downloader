#ifndef CLIENT_H
#define CLIENT_H

#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QByteArray>
#include <QElapsedTimer>

#include "worker.h"
#include "protocol.h"
#include "playfair.h"

class Client : public QObject
{
    Q_OBJECT
public:
    explicit Client(QObject *Parent = nullptr);

signals:
    void Connected();
    void ErrorOccurred(const QString& Message);
    void SignalFileList(const QString& Files);
    void SignalFileInfo(const QString& FileName, qint64 Size);
    void DownloadFinished();

    void StartDownloading();

public slots:
    void ConnectToServer();
    void ListInfo();
    void ListFile(const QString& FileName);
    void Download(const QString& FileName);
    void Quit();

    void OnWorkerConnected();
    void OnWorkerError();
    void OnWorkerFinished();

private slots:
    void ConnectionInit();
    void HandleError(QAbstractSocket::SocketError ErrorCode);

    void ParseMessage();

private:
    void ParseListResponse(const QByteArray& Message);
    void CreateWorkers();
    void DestroyWorkers();

private:
    enum class State {Start, ClientConnecting, ClientIdle, WaitWorkers, Downloading};
    State ClientState = State::Start;

    QTcpSocket TcpSocket;
    QByteArray ReceiveBuffer;

    bool DownloadPending = false;
    QString DownloadFileName;
    qint64 DownloadSize = 0;

    int ConnectedWorkers = 0;
    int FinishedWorkers = 0;
    int WorkerErrorCount = 0;

    QList<Worker*> Workers;
    QElapsedTimer DownloadTimer;
};

#endif // CLIENT_H