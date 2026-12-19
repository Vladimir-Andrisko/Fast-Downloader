#ifndef PLAYFAIR_H_
#define PLAYFAIR_H_

#include <QString>

// key: vlado guser
static unsigned char key[256] = {
    'v', 'l', 'a', 'd', 'o',
    'g', 'u', 's', 'e', 'r',
    'k', 'c', 'm', 'n', 'x',
    'i', 'q', 't', 'w', 'b',
    'z', 'y', 'f', 'h', 'p'
};

void encrypt(QString msg);
void decrypt(QString msg);

#endif