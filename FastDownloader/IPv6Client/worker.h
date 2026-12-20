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
    explicit Worker(const QString& filename, qint64 offset, qint64 size, QObject* parent = nullptr);

    void run() override;

signals:
    void workerConnected();
    void workerError();
    void workerFinnished();

    void downloadRequested();

private slots:
    void parseMessage(QTcpSocket& socket, QFile& file);

private:
    void startWorking(QTcpSocket& socket);

private:
    enum class State {WORKER_CONNECTING, WORKER_READY, WORKER_DOWNLOADING};

    QString filename_;
    qint64 offset_;
    qint64 size_;

    QByteArray receiveBuffer_;
    qint64 expectedBlockSize_ = -1;
    qint64 receivedSize_ = 0;

    State workerState = State::WORKER_CONNECTING;
};

#endif // WORKER_H
