#ifndef WORKER_H
#define WORKER_H

#include <QObject>
#include <QThread>
#include <QString>
#include <QTcpSocket>
#include <QFile>
#include "protocol.h"
#include "playfair.h"

class Worker : public QThread
{
    Q_OBJECT
public:
    explicit Worker(const QString& FileName, qint64 Offset, qint64 Size, QObject* Parent = nullptr);

    void run() override;

signals:
    void WorkerConnected();
    void WorkerError();
    void WorkerFinished();

    void DownloadRequested();

private slots:
    void ParseMessage(QTcpSocket& Socket, QFile& File);

private:
    void StartWorking(QTcpSocket& Socket);

private:
    enum class State {WorkerConnecting, WorkerReady, WorkerDownloading};

    QString TargetFileName;
    qint64 SegmentOffset;
    qint64 SegmentSize;

    QByteArray ReceiveBuffer;
    qint64 ExpectedBlockSize = -1;
    qint64 ReceivedSize = 0;

    State WorkerState = State::WorkerConnecting;
};

#endif // WORKER_H