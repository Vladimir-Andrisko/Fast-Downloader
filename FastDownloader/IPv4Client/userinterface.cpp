#include "userinterface.h"
#include "qdebug.h"

UserInterface::UserInterface(QObject *Parent) : QObject{Parent} {

}

UserInterface::~UserInterface() {
    if (InputThread.joinable()) {
        InputThread.join();
    }
}

void UserInterface::ProcessCommand(const QString& Command) {
    QStringList Arguments = Command.trimmed().split(' ', Qt::SkipEmptyParts);

    if (Arguments.isEmpty()) return;

    QString CommandName = Arguments[0].toLower();

    if (CommandName == "connect") {
        emit ConnectRequested();
    } else if (CommandName == "list") {
        emit InfoRequested();
    } else if (CommandName == "info" && Arguments.size() >= 2) {
        emit FileInfoRequested(Arguments[1]);
    } else if (CommandName == "download" && Arguments.size() == 2) {
        emit DownloadRequested(Arguments[1]);
    } else if (CommandName == "quit") {
        emit QuitRequested();
    } else {
        ShowError("Unknown command or missing arguments.");
        qDebug().noquote() << "Usage:\n"
                           << "  connect                  Connect to server\n"
                           << "  list                     List available files\n"
                           << "  info <filename>          Show file information\n"
                           << "  download <filename>      Download a file\n"
                           << "  quit                     Disconnect and exit\n";
    }
}

void UserInterface::ShowConnected() {
    QTextStream(stdout) << "Connected to server." << Qt::endl;
}

void UserInterface::ShowFileList(const QString& Files) {
    QTextStream(stdout) << "Available files:\n" << Files << Qt::endl;
}

void UserInterface::ShowFileInfo(const QString& FileName, qint64 Size) {
    QTextStream(stdout) << "File: " << FileName
                        << "\nSize: " << Size << " bytes"
                        << Qt::endl;
}

void UserInterface::ShowDownloadSuccess() {
    QTextStream(stdout) << "Download completed successfully." << Qt::endl;
}

void UserInterface::ShowError(const QString& Message) {
    QTextStream(stderr) << "Error: " << Message << Qt::endl;
}

void UserInterface::StartInput() {
    InputThread = std::thread([this]() {
        QTextStream Input(stdin);
        QTextStream Output(stdout);

        while (true) {
            QString Command = Input.readLine();

            if (Command.isNull()) {
                QMetaObject::invokeMethod(this, [this]() {
                    emit QuitRequested();
                }, Qt::QueuedConnection);
                break;
            }

            QMetaObject::invokeMethod(this, [this, Command]() {
                ProcessCommand(Command);
            }, Qt::QueuedConnection);

            if (Command.trimmed().compare("quit", Qt::CaseInsensitive) == 0) {
                break;
            }
        }
    });
}