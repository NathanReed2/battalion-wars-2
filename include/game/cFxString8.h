// Reference-counted 8-bit string (type name "cFxString8"); same handle layout as cFxString.
#ifndef GAME_CFXSTRING8_H
#define GAME_CFXSTRING8_H

#include "game/cFxStringRep.h"

class cFxString8;
class cFxString8Buf;
class cFxStringBuf;

extern "C" int fxString8EndsWith(const cFxString8& string, const char* suffix, int length);

// What an empty string reads as.
inline const char* fxEmptyString8() { return ""; }
extern "C" int stringCompareThreeWay(const char* a, const char* b, int less, int greater, int equal, int lengthA, int lengthB);   // three-way compare

class cFxString8 {
public:
    cFxString8();
    cFxString8(const cFxString8& other);
    cFxString8(const char* chars);
    cFxString8(const cFxString8Buf&);                   // copies the buffer's characters
    cFxString8(const cFxStringBuf&);                    // narrows a 16-bit string
    cFxString8(const char* chars, int count);
    ~cFxString8();
    cFxString8& assign(const cFxString8& other);
    cFxString8& assign(const char* chars);
    void operator=(cFxString8 other);

    char charAt(int index) const;
    int equals(const char* chars) const;

    const char* chars() const { return mpRep ? (const char*)mpRep->chars() : fxEmptyString8(); }
    int length() const { return mpRep ? ((u32*)mpRep->mpChars)[-1] - 1 : 0; }

    int equals(const cFxString8& other) const {
        return stringCompareThreeWay(chars(), other.chars(), 0, 0, 1, length(), other.length());
    }

    // Copies at most capacity characters, up to and including the terminator, into out.
    void copyTo(char* out, u32 capacity) const {
        u32 i;
        bool done;
        done = false;
        i = 0;
        while (i <= length() && i < capacity && !done) {
            *out = chars()[i];
            if (*out == 0) {
                done = true;
            }
            ++out;
            ++i;
        }
    }

  cFxStringRep* mpRep;
};

cFxString8 operator+(const cFxString8& a, const char* b);

#endif
