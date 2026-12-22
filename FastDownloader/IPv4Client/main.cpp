#include <QCoreApplication>
#include "client.h"
#include "userinterface.h"

int main(int ArgCount, char *ArgValues[])
{
    QCoreApplication Application(ArgCount, ArgValues);

    UserInterface Interface;
    Client TcpClient;

    // UI to quit
    QObject::connect(&Interface, &UserInterface::QuitRequested, &Application, &QCoreApplication::quit);

    // UI to client
    QObject::connect(&Interface, &UserInterface::InfoRequested, &TcpClient, &Client::ListInfo);
    QObject::connect(&Interface, &UserInterface::FileInfoRequested, &TcpClient, &Client::ListFile);
    QObject::connect(&Interface, &UserInterface::DownloadRequested, &TcpClient, &Client::Download);
    QObject::connect(&Interface, &UserInterface::QuitRequested, &TcpClient, &Client::Quit);
    QObject::connect(&Interface, &UserInterface::ConnectRequested, &TcpClient, &Client::ConnectToServer);

    // client to ui
    QObject::connect(&TcpClient, &Client::Connected, &Interface, &UserInterface::ShowConnected);
    QObject::connect(&TcpClient, &Client::ErrorOccurred, &Interface, &UserInterface::ShowError);
    QObject::connect(&TcpClient, &Client::SignalFileList, &Interface, &UserInterface::ShowFileList);
    QObject::connect(&TcpClient, &Client::SignalFileInfo, &Interface, &UserInterface::ShowFileInfo);
    QObject::connect(&TcpClient, &Client::DownloadFinished, &Interface, &UserInterface::ShowDownloadSuccess);


    Interface.StartInput();

    return QCoreApplication::exec();
}