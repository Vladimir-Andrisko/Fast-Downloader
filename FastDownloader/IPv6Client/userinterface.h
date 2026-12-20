#ifndef USERINTERFACE_H
#define USERINTERFACE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <thread>

class UserInterface : public QObject
{
    Q_OBJECT
public:
    explicit UserInterface(QObject *parent = nullptr);
    ~UserInterface();
    void startInput();

signals:
    void connectRequested();
    void infoRequested();
    void fileInfoRequested(const QString& filename);
    void donwloadRequested(const QString& filename);
    void quitRequested();

public slots:
    void showConnected();
    void showFileList(const QString& files);
    void showFileInfo(const QString& filename, qint64 size);
    void showDownloadFinished();
    void showError(const QString& message);

private:
    void processCommand(const QString& command);

    std::thread inputThread;
};

#endif // USERINTERFACE_H
