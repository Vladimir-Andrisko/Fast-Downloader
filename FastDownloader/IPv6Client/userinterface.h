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
    explicit UserInterface(QObject *Parent = nullptr);
    ~UserInterface();
    void StartInput();

signals:
    void ConnectRequested();
    void InfoRequested();
    void FileInfoRequested(const QString& FileName);
    void DownloadRequested(const QString& FileName);
    void QuitRequested();

public slots:
    void ShowConnected();
    void ShowFileList(const QString& Files);
    void ShowFileInfo(const QString& FileName, qint64 Size);
    void ShowDownloadSuccess();
    void ShowError(const QString& Message);

private:
    void ProcessCommand(const QString& Command);

    std::thread InputThread;
};

#endif // USERINTERFACE_H