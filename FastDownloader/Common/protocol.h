#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>

#define MAX_MESSAGE_LENGTH 1024

inline constexpr char LIST[] = "LIST";
inline constexpr char LIST_RESPONSE[] = "LIST_RESPONSE";
inline constexpr char GET[] = "GET";
inline constexpr char DISCONNECT[] = "DISCONNECT";
inline constexpr char ACK[] = "ACK";
inline constexpr char DATA[] = "DATA";

inline constexpr char SUCCESS = '+';
inline constexpr char ERROR = '-';

inline constexpr char DATA_DONE[] = "DATA\rdone\n";
inline constexpr char DATA_ERROR[] = "DATA\rError\n";

inline constexpr char SEPARATOR = '\r';
inline constexpr char MSG_END = '\n';

inline QByteArray dataHeader(qint64 size) {
    return QByteArray(DATA) + SEPARATOR + QByteArray::number(size) + MSG_END;
}


#endif // PROTOCOL_H
