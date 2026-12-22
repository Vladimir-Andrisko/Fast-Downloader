#include "playfair.h"
#include "qdebug.h"

static inline int FindPosition(QChar Letter) {
    for (int Index = 0; Index < 25; Index++) {
        if (Key[Index] == Letter) {
            return Index;
        }
    }
    return -1;
}

void TransformPair(QString& Message, int FirstIndex, int SecondIndex, int Step) {
    int Position1 = FindPosition(Message[FirstIndex]);
    int Position2 = FindPosition(Message[SecondIndex]);

    int Row1 = Position1 / 5;
    int Column1 = Position1 % 5;

    int Row2 = Position2 / 5;
    int Column2 = Position2 % 5;

    if (Row1 == Row2) {
        Column1 = (Column1 + Step) % 5;
        Column2 = (Column2 + Step) % 5;
    }
    else if (Column1 == Column2) {
        Row1 = (Row1 + Step) % 5;
        Row2 = (Row2 + Step) % 5;
    }
    else {
        qSwap(Column1, Column2);
    }

    Message[FirstIndex] = QChar::fromLatin1(Key[Row1 * 5 + Column1]);
    Message[SecondIndex] = QChar::fromLatin1(Key[Row2 * 5 + Column2]);
}

void Encrypt(QString& Message) {
    Message = Message.toLower();
    Message.replace('j', 'i');

    for (int FirstIndex = 0; FirstIndex < Message.length(); ) {
        if (FindPosition(Message[FirstIndex]) == -1) {
            FirstIndex++;
            continue;
        }

        int SecondIndex = FirstIndex + 1;

        while (SecondIndex < Message.length() && FindPosition(Message[SecondIndex]) == -1) {
            SecondIndex++;
        }

        bool Inserted = false;

        if (SecondIndex == Message.length() || Message[FirstIndex] == Message[SecondIndex]) {
            SecondIndex = FirstIndex + 1;
            Message.insert(SecondIndex, Message[FirstIndex] == 'x' ? 'q' : 'x');
            Inserted = true;
        }

        TransformPair(Message, FirstIndex, SecondIndex, 1);

        if (Inserted) {
            Message[SecondIndex] = Message[SecondIndex].toUpper();
        }

        FirstIndex = SecondIndex + 1;
    }
}

void Decrypt(QString& Message) {
    for (int FirstIndex = 0; FirstIndex < Message.length(); ) {
        if (FindPosition(Message[FirstIndex]) == -1) {
            FirstIndex++;
            continue;
        }

        int SecondIndex = FirstIndex + 1;

        while (SecondIndex < Message.length() &&
               FindPosition(Message[SecondIndex].toLower()) == -1) {
            SecondIndex++;
        }

        if (SecondIndex == Message.length()) {
            qWarning() << "Invalid encrypted message";
            break;
        }

        bool Inserted = Message[SecondIndex].isUpper();

        Message[SecondIndex] = Message[SecondIndex].toLower();

        TransformPair(Message, FirstIndex, SecondIndex, 4);

        if (Inserted) {
            Message.remove(SecondIndex, 1);
            FirstIndex = SecondIndex;
        }
        else {
            FirstIndex = SecondIndex + 1;
        }
    }
}