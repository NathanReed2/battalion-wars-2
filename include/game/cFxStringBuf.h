#ifndef GAME_CFXSTRINGBUF_H
#define GAME_CFXSTRINGBUF_H

#include "game/cFxString.h"

class cFxString8;

extern "C" int string16CompareThreeWay(const u16* a, const u16* b, int less, int greater, int equal, int lenA, int lenB);

// The string value type properties are read into and the serialiser takes.
class cFxStringBuf {
public:
    cFxStringBuf();
    cFxStringBuf(const char* text);         // strlen, widening copy
    cFxStringBuf(const u16* text);          // wide strlen, copy
    cFxStringBuf(const cFxString8& narrow); // widens the characters
    cFxStringBuf(const cFxString& copy);
    cFxStringBuf(const char* text, int count);
    cFxStringBuf(const u16* text, int count);
    cFxStringBuf(const cFxStringBuf& other);
    ~cFxStringBuf();

    cFxStringBuf& operator=(const cFxStringBuf& other);
    cFxStringBuf& operator=(const u16* text);   // frees mpRep, then as

    const u16* chars() const { return mpRep ? mpRep->chars() : fxEmptyString16(); }
    u32 length() const { return mpRep ? (((u32*)mpRep->mpChars)[-1] >> 1) - 1 : 0; }

    int operator!=(const cFxStringBuf& other) const {
        return string16CompareThreeWay(chars(), other.chars(), 1, 1, 0, length(), other.length());
    }

  cFxStringRep* mpRep;
};

cFxStringBuf formatString(const char* format, ...);     // sprintf
cFxStringBuf formatNumber(s64 number);                  // decimal digits
cFxStringBuf formatFloat(double value);

// A string buffer where a cFxString is expected (same layout).
inline const cFxString& asString(const cFxStringBuf& buffer) {
    return reinterpret_cast<const cFxString&>(buffer);
}

// The other way: a cFxString (a global tag name) where a buffer is expected.
inline const cFxStringBuf& asBuffer(const cFxString& string) {
    return reinterpret_cast<const cFxStringBuf&>(string);
}

// the empty description of a property group: cFxStringEmpty<cFxStringBuf>::sValue (cFxString.h)
extern cFxStringBuf gNoValue;              // getProperty result meaning "not set here"; the object is a cFxString
                                           // declared as a buffer for its users' compares

extern "C" int fxStringBufGetLength(const cFxStringBuf*);
extern "C" cFxStringBuf fxStringBufToLower(const cFxString&);

#endif
