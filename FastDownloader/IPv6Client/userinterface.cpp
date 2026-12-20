#include "userinterface.h"
#include "qdebug.h"

UserInterface::UserInterface(QObject *parent) : QObject{parent} {

}

UserInterface::~UserInterface() {
    if (inputThread.joinable()) {
        inputThread.join();
    }
}

void UserInterface::processCommand(const QString& command) {
    QStringList args = command.trimmed().split(' ', Qt::SkipEmptyParts);

    if (args.isEmpty()) return;

    QString cmd = args[0].toLower();

    if (cmd == "connect") {
        emit connectRequested();
    } else if (cmd == "list") {
        emit infoRequested();
    } else if (cmd == "info" && args.size() >= 2) {
        emit fileInfoRequested(args[1]);
    } else if (cmd == "download" && args.size() == 2) {
        emit donwloadRequested(args[1]);
    } else if (cmd == "quit") {
        emit quitRequested();
    } else {
        showError("Unknown command or missing arguments.");
        qDebug().noquote() << "Usage:\n"
                           << "  connect                  Connect to server\n"
                           << "  list                     List available files\n"
                           << "  info <filename>          Show file information\n"
                           << "  download <filename>      Download a file\n"
                           << "  quit                     Disconnect and exit\n";
    }
}

void UserInterface::showConnected() {
    QTextStream(stdout) << "Connected to server." << Qt::endl;
}

void UserInterface::showFileList(const QString& files) {
    QTextStream(stdout) << "Available files:\n" << files << Qt::endl;
}

void UserInterface::showFileInfo(const QString& filename, qint64 size) {
    QTextStream(stdout) << "File: " << filename
                        << "\nSize: " << size << " bytes"
                        << Qt::endl;
}

void UserInterface::showDownloadFinished() {
    QTextStream(stdout) << "Download completed successfully." << Qt::endl;
}

void UserInterface::showError(const QString& message) {
    QTextStream(stderr) << "Error: " << message << Qt::endl;
}

void UserInterface::startInput() {
    inputThread = std::thread([this]() {
        QTextStream in(stdin);
        QTextStream out(stdout);

        while (true) {
            QString command = in.readLine();

            if (command.isNull()) {
                QMetaObject::invokeMethod(this, [this]() {
                    emit quitRequested();
                }, Qt::QueuedConnection);
                break;
            }

            QMetaObject::invokeMethod(this, [this, command]() {
                processCommand(command);
            }, Qt::QueuedConnection);

            if (command.trimmed().compare("quit", Qt::CaseInsensitive) == 0) {
                break;
            }
        }
    });
}
