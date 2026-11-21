// Core library: the Doug Lea heap on top of dlmalloc (cFxMemoryHeapDougLea), and the string handles: the
// 8-bit and 16-bit buffers that own their characters, the interned 8-bit string (cStringTemp) and the interned 16-bit one
// (cFxString).
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/cFxString8Buf.h"
#include "game/cFxStringBuf.h"
#include "game/cStringTemp.h"
#include "game/cFxStringPool.h"
#include "game/fxstring_calls.h"
#include <stdio.h>
#include <string.h>
#include "game/dlmalloc.h"
#include "game/fxString.h"

struct sMallocState;
class cFxString16Buf;

extern "C" {
void* memmove(void*, const void*, u32);
void* memcpy(void*, const void*, u32);
char* strcpy(char*, const char*);
char* strncpy(char*, const char*, u32);
sMallocState* dlMallocSwapState(sMallocState* state);         // dlmalloc
void dlMallocInitHeap(sMallocState* state, int size);
}

inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

cFxMemoryHeapDougLea::cFxMemoryHeapDougLea() {
    mpBuffer = 0;
    mSize = 0;
    mBlocks = 0;
}

// the heap's memory from parent; 0 (and the error) when the parent has none
int cFxMemoryHeapDougLea::init(const char* name, cNetAllocator* parent, u32 size) {
    mBlocks = 0;
    void* buffer = parent->alloc(size);
    if (buffer) {
        initFromBuffer(name, buffer, size);
        heapInfoSetUp(&mInfo, name, 0, parent);
        return 1;
    }
    stringSaveText("cFxMemoryHeapDougLea.cpp");
    fxSaveSourceLine(80);
    fxSetLastError(0xE0020002);
    debugPrintDisabled("Failed to allocate %d bytes from heap '%s' whilst creating sub-heap '%s'", size, parent->mInfo.name,
                       name);
    fxErrorBreak();
    return 0;
}

bool cFxMemoryHeapDougLea::initFromBuffer(const char* name, void* buffer, u32 size) {
    mSize = size;
    mpBuffer = buffer;
    mBlocks = 0;
    heapInfoSetUp(&mInfo, name, size, 0);
    dlMallocInitHeap((sMallocState*)buffer, size);
    return 1;
}

// gives the memory back to the parent
int cFxMemoryHeapDougLea::shutdown() {
    if (mInfo.mpParent) {
        mInfo.mpParent->free(mpBuffer, mSize);
    }
    mpBuffer = 0;
    mSize = 0;
    mBlocks = 0;
    heapInfoSetUp(&mInfo, "", 0, 0);
    return 1;
}

// the heap's state is made current and left so
void* cFxMemoryHeapDougLea::alloc(u32 size) {
    dlMallocSwapState((sMallocState*)mpBuffer);
    void* block = dlMalloc(size);
    if (block) {
        noteAlloc(getBlockSize(block));
        mBlocks++;
    }
    return block;
}

void cFxMemoryHeapDougLea::free(void* block, u32 size) {
    sMallocState* state = dlMallocSwapState((sMallocState*)mpBuffer);
    noteFree(getBlockSize(block));
    mBlocks--;
    dlFree(block);
    dlMallocSwapState(state);
}

void* cFxMemoryHeapDougLea::realloc(void* block, u32 size, u32 newSize) {
    dlMallocSwapState((sMallocState*)mpBuffer);
    u32 before;
    if (block) {
        before = getBlockSize(block);
    } else {
        before = 0;
    }
    void* result = dlRealloc(block, newSize);
    if (result) {
        u32 after = getBlockSize(result);
        noteFree(before);
        noteAlloc(after);
    } else if (newSize == 0) {
        noteFree(before);
        mBlocks--;
    }
    return result;
}

void* cFxMemoryHeapDougLea::allocAligned(u32 size, u32 alignment) {
    dlMallocSwapState((sMallocState*)mpBuffer);
    void* block = dlMemalign(alignment, size);
    if (block) {
        noteAlloc(getBlockSize(block));
        mBlocks++;
    }
    return block;
}

void cFxMemoryHeapDougLea::freeAligned(void* block, u32 size) {
    sMallocState* state = dlMallocSwapState((sMallocState*)mpBuffer);
    noteFree(getBlockSize(block));
    mBlocks--;
    dlFree(block);
    dlMallocSwapState(state);
}

// a new aligned block with the old one's bytes (as many as fit); the same block for the same size
void* cFxMemoryHeapDougLea::reallocAligned(void* block, int size, int newSize, u32 alignment) {
    if (newSize != size) {
        dlMallocSwapState((sMallocState*)mpBuffer);
        void* moved = allocAligned(newSize, alignment);
        if (moved) {
            memcpy(moved, block, newSize > size ? size : newSize);
            freeAligned(block, size);
            return moved;
        }
        return 0;
    }
    return block;
}

int cFxMemoryHeapDougLea::canWalkBlocks() {
    return 1;
}

void cFxMemoryHeapDougLea::walkBlocks(void (*callback)(void*, u32), void* context) {
}

u32 cFxMemoryHeapDougLea::getBlockSize(void* block) {
    if (block) {
        return dlMallocUsableSize(block);
    }
    return 0;
}

// the length of a string as this unit reads it: the size word out of line
static inline int lengthOf(const cFxString8& string) {
    return string.mpRep ? fxStringRepGetSize(string.mpRep) - 1 : 0;
}

static inline int lengthOf(const cFxString8Buf& string) {
    return string.mpRep ? fxStringRepGetSize(string.mpRep) - 1 : 0;
}

static inline int lengthOf(const cFxStringBuf& string) {
    return string.mpRep ? (fxStringRepGetSize(string.mpRep) >> 1) - 1 : 0;
}

// the characters of a local string, its rep read once
static inline const char* charsOf(const cFxString8& string) {
    cFxStringRep* rep = string.mpRep;
    return rep ? (const char*)rep->mpChars : fxEmptyString8();
}

static inline const u16* charsOf(const cFxStringBuf& string) {
    cFxStringRep* rep = string.mpRep;
    return rep ? rep->mpChars : fxEmptyString16();
}

// the 16-bit buffer: a handle that owns its characters
class cFxString16Buf {
public:
  cFxStringRep* mpRep;
};

// a buffer's handle without its destructor (fxString8BufGrow destroys it by hand)
struct sStringHandle {
    const char* chars() const { return mpRep ? (const char*)mpRep->mpChars : fxEmptyString8(); }

  cFxStringRep* mpRep;
};

extern "C" {

void* fxMemmove(void* dst, const void* src, u32 size) {
    memmove(dst, src, size);
    return dst;
}

cFxString8Buf* fxString8BufInitFromString(cFxString8Buf* self, const cFxString8* string) {
    self->mpRep = fxStringNewRep(fxStringLength8(string->chars()) + 1);
    fxString8CopyChars((cFxString8*)self, string->chars());
    return self;
}

cFxString8Buf* fxString8BufInitFromChars(cFxString8Buf* self, const char* chars, int count) {
    self->mpRep = fxStringNewRep(count + 1);
    fxString8CopyChars((cFxString8*)self, chars);
    return self;
}

cFxString8Buf* fxString8BufInitWithCapacity(cFxString8Buf* self, int capacity) {
    self->mpRep = fxStringNewRep(capacity + 1);
    return self;
}

cFxString8Buf* __dt__13cFxString8BufFv(cFxString8Buf* self, int flags) {
    if (self) {
        fxStringReleaseRep(self->mpRep);
        if (flags > 0) {
            operator delete(self);
        }
    }
    return self;
}

cFxString8Buf* fxString8BufAssignString(cFxString8Buf* self, const cFxString8& string) {
    fxStringReleaseRep(self->mpRep);
    self->mpRep = fxStringNewRep(lengthOf(string) + 1);
    fxString8CopyChars((cFxString8*)self, string.chars());
    return self;
}

cFxString8Buf* fxString8BufAssign(cFxString8Buf* self, const cFxString8Buf* other) {
    fxStringReleaseRep(self->mpRep);
    self->mpRep = fxStringNewRep(lengthOf(*other) + 1);
    fxString8CopyChars((cFxString8*)self, other->chars());
    return self;
}

// room for size characters, the old ones copied
void fxString8BufGrow(cFxString8Buf* self, int size) {
    sStringHandle grown;
    fxString8BufInitWithCapacity((cFxString8Buf*)&grown, size);
    int i;
    for (i = 0; i != lengthOf(*self) + 1; i++) {
        const u8* from = (const u8*)self->chars();
        u8* to = (u8*)grown.chars();
        to[i] = from[i];
    }
    ((u8*)grown.chars())[size + 1] = 0;
    cFxStringRep* rep = self->mpRep;
    self->mpRep = grown.mpRep;
    grown.mpRep = rep;
    __dt__13cFxString8BufFv((cFxString8Buf*)&grown, -1);
}

cFxStringBuf* fxString16BufInitFromChars(cFxStringBuf* self, const u16* chars, int count) {
    self->mpRep = fxStringNewRep(count * 2 + 2);
    fxStringBufCopyChars16(self, chars);
    return self;
}

cFxString16Buf* fxString16BufInitWithCapacity(cFxString16Buf* self, int capacity) {
    self->mpRep = fxStringNewRep(capacity * 2 + 2);
    return self;
}

cFxString16Buf* fxString16BufDelete(cFxString16Buf* self, int flags) {
    if (self) {
        fxStringReleaseRep(self->mpRep);
        if (flags > 0) {
            operator delete(self);
        }
    }
    return self;
}

cStringTemp* stringTempInitFromString8(cStringTemp* string, const cFxString8* other) {
    stringTempIntern(string, other->chars(), lengthOf(*other));
    return string;
}

}

cFxString::cFxString(const cFxStringBuf& buffer) {
    fxStringIntern16(this, buffer.chars(), lengthOf(buffer));
}

extern "C" {

// the 16-bit characters narrowed
cStringTemp* stringTempInitFromString16(cStringTemp* string, const cFxString* other) {
    cFxString8 narrow(*(const cFxStringBuf*)other);
    stringTempIntern(string, charsOf(narrow), lengthOf(narrow));
    return string;
}

}

cStringTemp::cStringTemp(const char* ascii) {
    stringTempIntern(this, ascii, fxStringLength8(ascii));
}

cFxString::cFxString(const char* ascii) {
    cFxStringBuf buffer(ascii);
    fxStringIntern16(this, charsOf(buffer), lengthOf(buffer));
}

cFxString::cFxString(const char* chars, int count) {
    cFxStringBuf buffer(chars, count);
    fxStringIntern16(this, charsOf(buffer), lengthOf(buffer));
}

extern "C" {

void stringTempInitEmpty(cStringTemp* string) {
    string->mpRep = 0;
}

cStringTemp* stringTempInitShared(cStringTemp* string, const cStringTemp* other) {
    string->mpRep = other->mpRep;
    fxStringAddRefRep((cFxStringRep*)string->mpRep);
    return string;
}

}

cStringTemp::~cStringTemp() {
    fxStringReleaseRep((cFxStringRep*)mpRep);
}

extern "C" {

cFxString* fxStringAssign(cFxString* string, const cFxString* other) {
    fxStringReleaseRep(string->mpRep);
    string->mpRep = other->mpRep;
    fxStringAddRefRep(string->mpRep);
    return string;
}

void* fxStringSetChars(void* string, const char* chars) {
    fxStringReleaseRep(*(cFxStringRep**)string);
    stringTempIntern((cStringTemp*)string, chars, fxStringLength8(chars));
    return string;
}

// the interned rep of the length characters (a reference taken), or a new one in the hash table
void stringTempIntern(cStringTemp* string, const char* chars, int length) {
    if (length == 0) {
        string->mpRep = 0;
        return;
    }
    int size = length + 1;
    cFxStringRep* rep = fxStringFindRep(chars, size);
    string->mpRep = rep;
    if (rep) {
        fxStringAddRefRep(rep);
    } else {
        string->mpRep = fxStringNewRep(size);
        fxString8CopyChars((cFxString8*)string, chars);
        fxStringAddToHashTable((cFxStringRep*)string->mpRep);
    }
}

}

cFxString::cFxString() {
    mpRep = 0;
}

cFxString::cFxString(const cFxString& other) {
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
}

cFxString::~cFxString() {
    fxStringReleaseRep(mpRep);
}

cFxString& cFxString::operator=(const cFxString& other) {
    fxStringReleaseRep(mpRep);
    mpRep = other.mpRep;
    fxStringAddRefRep(mpRep);
    return *this;
}

// the 16-bit form of stringTempIntern
extern "C" void fxStringIntern16(cFxString* string, const u16* chars, int length) {
    if (length == 0) {
        string->mpRep = 0;
        return;
    }
    int size = length * 2 + 2;
    cFxStringRep* rep = fxStringFindRep((const char*)chars, size);
    string->mpRep = rep;
    if (rep) {
        fxStringAddRefRep(rep);
    } else {
        string->mpRep = fxStringNewRep(size);
        fxStringBufCopyChars16((cFxStringBuf*)string, chars);
        fxStringAddToHashTable(string->mpRep);
    }
}

// the empty strings, template static members: the __sinit builds each behind its
// guard byte, in the order of the explicit instantiations
template <class T> T cFxStringEmpty<T>::sValue;
template cFxString cFxStringEmpty<cFxString>::sValue;
template cStringTemp cFxStringEmpty<cStringTemp>::sValue;
