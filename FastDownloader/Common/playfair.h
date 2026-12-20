#ifndef PLAYFAIR_H_
#define PLAYFAIR_H_

#include <QString>

// key: vlado guser
inline constexpr char key[25] = {
    'v', 'l', 'a', 'd', 'o',
    'g', 'u', 's', 'e', 'r',
    'k', 'c', 'm', 'n', 'x',
    'i', 'q', 't', 'w', 'b',
    'z', 'y', 'f', 'h', 'p'
};

void encrypt(QString& msg);
void decrypt(QString& msg);

inline QByteArray encryptBytes(const QByteArray& data) {
    QString msg = QString::fromLatin1(data);
    encrypt(msg);
    return msg.toLatin1();
}

inline QByteArray decryptBytes(const QByteArray& data) {
    QString msg = QString::fromLatin1(data);
    decrypt(msg);
    return msg.toLatin1();
}

#endif