#include <QCoreApplication>
#include <QTimer>
#include "server.h"

int main(int ArgCount, char *ArgValues[])
{
    QCoreApplication Application(ArgCount, ArgValues);

    Server TcpServer;
    if (!TcpServer.StartServer()) {
        qDebug() << "Failed to start the server!\n";
    }

    return QCoreApplication::exec();
}