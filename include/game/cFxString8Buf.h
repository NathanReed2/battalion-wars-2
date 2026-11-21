// 8-bit string buffer: a handle that owns its characters (a private copy, unlike cFxString8's shared handle);
// cFxString8Counted adds the used length.
#ifndef GAME_CFXSTRING8BUF_H
#define GAME_CFXSTRING8BUF_H

#include "game/cFxString8.h"
#include "game/fxstring_calls.h"
#include "game/fxString.h"

class cFxString8Buf;

extern "C" {
void fxString8BufConcat(cFxString8Buf* self, const cFxString8* a, const cFxString8* b);
cFxString8Buf* fxString8BufInitWithCapacity(cFxString8Buf* self, int capacity);
cFxString8Buf* fxString8BufInitFromString(cFxString8Buf* self, const cFxString8* string);
cFxString8Buf* __dt__13cFxString8BufFv(cFxString8Buf* self, int flags);                       // destructor
cFxString8Buf* fxString8BufAssignString(cFxString8Buf* self, const cFxString8& string);
cFxString8Buf* fxString8BufAssign(cFxString8Buf* self, const cFxString8Buf* other);
void fxString8BufAppend(cFxString8Buf* self, const char* chars, int count);
cFxString8 fxString8Substring(const cFxString8Buf& s, int start, int end);   // substring [start, end); end -1: to the end
}

class cFxString8Buf {
public:
    explicit cFxString8Buf(int capacity) { fxString8BufInitWithCapacity(this, capacity); }
    explicit cFxString8Buf(const cFxString8& string) { fxString8BufInitFromString(this, &string); }
    cFxString8Buf(const cFxString8& a, const cFxString8& b) { fxString8BufConcat(this, &a, &b); }
    ~cFxString8Buf() { __dt__13cFxString8BufFv(this, -1); }

    void operator=(const cFxString8Buf& other) { fxString8BufAssign(this, &other); }
    cFxString8Buf& operator+=(const cFxString8& string);
    cFxString8Buf& operator+=(const char* chars);

    // The handle read as a cFxString8 (same layout)
    const cFxString8& string() const { return reinterpret_cast<const cFxString8&>(*this); }
    const char* chars() const { return mpRep ? (const char*)mpRep->mpChars : fxEmptyString8(); }
    int length() const { return fxString8GetLength(string()); }

    void append(const cFxString8& string) { fxString8BufAppend(this, string.chars(), string.length()); }

  cFxStringRep* mpRep;
};

// A buffer with its used length beside it
class cFxString8Counted : public cFxString8Buf {
public:
    explicit cFxString8Counted(int capacity) : cFxString8Buf(capacity) { mLength = 0; }
    explicit cFxString8Counted(const cFxString8* string) : cFxString8Buf(*string) {
        mLength = mpRep ? ((u32*)mpRep->mpChars)[-1] - 1 : 0;
    }

    void operator=(const cFxString8Counted& other) {
        cFxString8Buf::operator=(other);
        mLength = other.mLength;
    }
    inline cFxString8 toString() const;   // defined in cCompoundFileLoader.cpp, its only user

  int mLength;
};

#endif
