// An interned 8-bit string: one pointer to a buffer shared by equal strings, so equal strings have equal pointers.
#ifndef GAME_CSTRINGTEMP_H
#define GAME_CSTRINGTEMP_H

#include "game/cFxString.h"
#include "game/cFxString8.h"

class cFxStringBuf;

struct cStringTemp;

extern "C" {
cStringTemp* stringTempInitFromString8(cStringTemp* string, const cFxString8* other);
cStringTemp* stringTempInitFromString16(cStringTemp* string, const cFxString* other);
void stringTempInitEmpty(cStringTemp* string);
cStringTemp* stringTempInitShared(cStringTemp* string, const cStringTemp* other);
void stringTempIntern(cStringTemp* string, const char* chars, int length);   // the interned rep of the characters
}

struct cStringTemp {
    cStringTemp() { stringTempInitEmpty(this); }    // empty: the pointer is 0
    cStringTemp(const char* ascii);
    cStringTemp(const cFxString8& string) { stringTempInitFromString8(this, &string); }
    cStringTemp(const cFxString& string) { stringTempInitFromString16(this, &string); }
    cStringTemp(const cFxStringBuf& text) { stringTempInitFromString16(this, reinterpret_cast<const cFxString*>(&text)); }   // reads a cFxStringBuf
    cStringTemp(const cStringTemp& other) { stringTempInitShared(this, &other); }   // adds a reference
    ~cStringTemp();
    bool operator==(const cStringTemp& other) const { return mpRep == other.mpRep; }

  void* mpRep;
};

#endif
