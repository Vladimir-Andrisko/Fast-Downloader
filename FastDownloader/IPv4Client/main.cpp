#include <QCoreApplication>
#include "client.h"
#include "userinterface.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    UserInterface ui;
    Client client;

    // UI to quit
    QObject::connect(&ui, &UserInterface::quitRequested, &a, &QCoreApplication::quit);

    // UI to client
    QObject::connect(&ui, &UserInterface::infoRequested, &client, &Client::listInfo);
    QObject::connect(&ui, &UserInterface::fileInfoRequested, &client, &Client::listFile);
    QObject::connect(&ui, &UserInterface::donwloadRequested, &client, &Client::download);
    QObject::connect(&ui, &UserInterface::quitRequested, &client, &Client::quit);
    QObject::connect(&ui, &UserInterface::connectRequested, &client, &Client::connectToServer);

    // client to ui
    QObject::connect(&client, &Client::connected, &ui, &UserInterface::showConnected);
    QObject::connect(&client, &Client::errorOccurred, &ui, &UserInterface::showError);
    QObject::connect(&client, &Client::signalFileList, &ui, &UserInterface::showFileList);
    QObject::connect(&client, &Client::signalFileInfo, &ui, &UserInterface::showFileInfo);
    QObject::connect(&client, &Client::signalDownloadFinished, &ui, &UserInterface::showDownloadFinished);


    ui.startInput();

    return QCoreApplication::exec();
}
