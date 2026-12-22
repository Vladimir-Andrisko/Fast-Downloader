#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>

#define MaxMessageLength 1024
static constexpr int MaxWorkers = 8;

#define ServerIPv4Address "127.0.0.1"
#define ServerIPv6Address "::1"
#define ServerPort 27000

inline constexpr char List[] = "LIST";
inline constexpr char ListResponse[] = "LIST_RESPONSE";
inline constexpr char Get[] = "GET";
inline constexpr char Disconnect[] = "DISCONNECT";
inline constexpr char Ack[] = "ACK";
inline constexpr char Data[] = "DATA";

inline constexpr char Success = '+';
inline constexpr char Error = '-';

inline constexpr char DataDone[] = "DATA\rdone\n";
inline constexpr char DataError[] = "DATA\rError\n";

inline constexpr char Separator = '\r';
inline constexpr char MessageEnd = '\n';

inline QByteArray DataHeader(qint64 Size) {
    return QByteArray(Data) + Separator + QByteArray::number(Size) + MessageEnd;
}


#endif // PROTOCOL_H