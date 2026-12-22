#ifndef PLAYFAIR_H_
#define PLAYFAIR_H_

#include <QString>

// key: vlado guser
inline constexpr char Key[25] = {
    'v', 'l', 'a', 'd', 'o',
    'g', 'u', 's', 'e', 'r',
    'k', 'c', 'm', 'n', 'x',
    'i', 'q', 't', 'w', 'b',
    'z', 'y', 'f', 'h', 'p'
};

void Encrypt(QString& Message);
void Decrypt(QString& Message);

inline QByteArray EncryptBytes(const QByteArray& Bytes) {
    QString Message = QString::fromLatin1(Bytes);
    Encrypt(Message);
    return Message.toLatin1();
}

inline QByteArray DecryptBytes(const QByteArray& Bytes) {
    QString Message = QString::fromLatin1(Bytes);
    Decrypt(Message);
    return Message.toLatin1();
}

#endif