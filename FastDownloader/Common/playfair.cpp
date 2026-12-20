#include "playfair.h"
#include "qdebug.h"

static inline int findPosition(QChar c) {
    for (int i = 0; i < 25; i++) {
        if (key[i] == c) {
            return i;
        }
    }
    return -1;
}

void transformPair(QString& msg, int i, int j, int step) {
    int pos1 = findPosition(msg[i]);
    int pos2 = findPosition(msg[j]);

    int row1 = pos1 / 5;
    int col1 = pos1 % 5;

    int row2 = pos2 / 5;
    int col2 = pos2 % 5;

    if (row1 == row2) {
        col1 = (col1 + step) % 5;
        col2 = (col2 + step) % 5;
    }
    else if (col1 == col2) {
        row1 = (row1 + step) % 5;
        row2 = (row2 + step) % 5;
    }
    else {
        qSwap(col1, col2);
    }

    msg[i] = QChar::fromLatin1(key[row1 * 5 + col1]);
    msg[j] = QChar::fromLatin1(key[row2 * 5 + col2]);
}

void encrypt(QString& msg) {
    msg = msg.toLower();
    msg.replace('j', 'i');

    for (int i = 0; i < msg.length(); ) {
        if (findPosition(msg[i]) == -1) {
            i++;
            continue;
        }

        int j = i + 1;

        while (j < msg.length() && findPosition(msg[j]) == -1) {
            j++;
        }

        bool inserted = false;

        if (j == msg.length() || msg[i] == msg[j]) {
            j = i + 1;
            msg.insert(j, msg[i] == 'x' ? 'q' : 'x');
            inserted = true;
        }

        transformPair(msg, i, j, 1);

        if (inserted) {
            msg[j] = msg[j].toUpper();
        }

        i = j + 1;
    }
}

void decrypt(QString& msg) {
    for (int i = 0; i < msg.length(); ) {
        if (findPosition(msg[i]) == -1) {
            i++;
            continue;
        }

        int j = i + 1;

        while (j < msg.length() &&
               findPosition(msg[j].toLower()) == -1) {
            j++;
        }

        if (j == msg.length()) {
            qWarning() << "Invalid encrypted message";
            break;
        }

        bool inserted = msg[j].isUpper();

        msg[j] = msg[j].toLower();

        transformPair(msg, i, j, 4);

        if (inserted) {
            msg.remove(j, 1);
            i = j;
        }
        else {
            i = j + 1;
        }
    }
}