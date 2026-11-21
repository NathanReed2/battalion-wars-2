// The shared string pool (representations, hash table and character storage) behind cFxString, cFxString8 and
// cFxStringBuf, string comparison, the XML reader's error object, and the XML reader's entity strings.
#include "game/cFxStringPool.h"
#include "game/cFxStringBuf.h"
#include "game/cXmlError.h"
#include "game/net/libc.h"
#include "game/fxstring_calls.h"
#include "game/main.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/fxString.h"

const int kPoolSize = 0x4B000;      // bytes of character storage
const int kRepCount = 0x2000;
const int kBucketCount = 0x1000;

// Head of every block of character storage; the characters follow.
struct sPoolBlock {
  cFxStringRep* mpOwner;   // null when the block is free
  int mSize;               // bytes asked for
};

u8 gFxStringsPermanent = 1;

// The pool's addresses are held as ints and compared signed.
static int sFxStringPoolBase;               // character storage
static int sFxStringPoolTop;                // first unused byte of it
static cFxStringRep* sFxStringReps;
static int sNextFreeRep;                    // -1 when every rep is in use
static cFxStringRep** sFxStringBuckets;
static u8 sFxStringPoolLocked;              // set by fxStringLockPool: fxStringAllocateChars must not move blocks

void initFxStringPool() {
    sFxStringPoolBase = (int)malloc(kPoolSize);
    memset((void*)sFxStringPoolBase, 0, kPoolSize);
    sFxStringPoolTop = sFxStringPoolBase;
    sFxStringReps = (cFxStringRep*)malloc(kRepCount * sizeof(cFxStringRep));
    memset(sFxStringReps, 0, kRepCount * sizeof(cFxStringRep));
    sNextFreeRep = 0;
    sFxStringBuckets = (cFxStringRep**)malloc(kBucketCount * sizeof(cFxStringRep*));
    memset(sFxStringBuckets, 0, kBucketCount * sizeof(cFxStringRep*));
}

void fxStringAllocateChars(cFxStringRep* rep, int size) {
    int rounded = (size + 3) & ~3;
    if (!sFxStringPoolLocked) {
        if (!fxStringPoolHasRoom(rounded, 1)) {
            fxStringCompactPool();
        }
    }
    if (!fxStringPoolHasRoom(rounded, 1)) {
        rep->mpChars = 0;
    } else {
        sPoolBlock* block = (sPoolBlock*)sFxStringPoolTop;
        block->mpOwner = rep;
        block->mSize = size;
        sFxStringPoolTop += sizeof(sPoolBlock);
        rep->mpChars = (u16*)sFxStringPoolTop;
        sFxStringPoolTop += rounded;
    }
}

int fxStringPoolHasRoom(int size, int count) {
    int need = (size + sizeof(sPoolBlock)) * count;
    int room = kPoolSize - (sFxStringPoolTop - sFxStringPoolBase);
    return room > need;
}

void fxStringCompactPool() {
    int rounded;
    int from = sFxStringPoolBase;
    int to = from;
    while (from < sFxStringPoolTop) {
        sPoolBlock* block = (sPoolBlock*)from;
        rounded = (block->mSize + 3) & ~3;
        if (block->mpOwner) {
            if (to != from) {
                block->mpOwner->mpChars = (u16*)(to + sizeof(sPoolBlock));
                fxMemmove((void*)to, (void*)from, rounded + sizeof(sPoolBlock));
            }
            to += rounded + sizeof(sPoolBlock);
        }
        from += rounded + sizeof(sPoolBlock);
    }
    sFxStringPoolTop = to;
}

int fxStringLockPool(int length, int charSize, int count) {
    if (sFxStringPoolLocked) {
        return 0;
    }
    if (!fxStringPoolHasRoom(((length + 1) * charSize + 3) & ~3, count)) {
        fxStringCompactPool();
    }
    sFxStringPoolLocked = 1;
    return 1;
}

void fxStringUnlockPool() {
    sFxStringPoolLocked = 0;
}

void fxStringFreeChars(cFxStringRep* rep) {
    ((sPoolBlock*)rep->mpChars)[-1].mpOwner = 0;
    rep->mpChars = 0;
}

void fxStringAddToHashTable(cFxStringRep* rep) {
    const char* chars = (const char*)rep->mpChars;
    int bucket = fxStringHashChars(chars, fxStringRepGetSize(rep));
    rep->mpNext = sFxStringBuckets[bucket];
    sFxStringBuckets[bucket] = rep;
}

void fxStringRemoveFromHashTable(cFxStringRep* rep) {
    const char* chars = (const char*)rep->mpChars;
    int bucket = fxStringHashChars(chars, fxStringRepGetSize(rep));
    cFxStringRep* previous = 0;
    for (cFxStringRep* entry = sFxStringBuckets[bucket]; entry; entry = entry->mpNext) {
        if (entry == rep) {
            if (!previous) {
                sFxStringBuckets[bucket] = entry->mpNext;
            } else {
                previous->mpNext = entry->mpNext;
            }
            rep->mpNext = rep;
            break;
        }
        previous = entry;
    }
}

cFxStringRep* fxStringFindRep(const char* chars, int length) {
    cFxStringRep* entry = sFxStringBuckets[fxStringHashChars(chars, length)];
    while (entry) {
        int i = 0;
        while (true) {
            if (i == length) {
                return entry;
            }
            const char* stored = (const char*)entry->mpChars;
            if (stored[i] < chars[i]) {
                break;
            }
            if (stored[i] > chars[i]) {
                break;
            }
            ++i;
        }
        entry = entry->mpNext;
    }
    return 0;
}

int fxStringHashChars(const char* chars, int length) {
    int hash = 0;
    for (int i = 0; i != length; ++i) {
        hash = hash * 37 + chars[i];
    }
    return hash & (kBucketCount - 1);
}

cFxStringRep* fxStringNewRep(int size) {
    int index = sNextFreeRep;
    if (index >= 0) {
        fxStringAllocateChars(&sFxStringReps[(u32)index], size);
        sFxStringReps[index].mRefCount = 1;
        sFxStringReps[index].mpNext = &sFxStringReps[index];
        sFxStringReps[index].mKey = -1;
        sFxStringReps[index].mFlags = 0;
        cFxStringRep* reps;
        int next = sNextFreeRep + 1;
        if (next >= kRepCount) {
            next = 0;
        }
        reps = sFxStringReps;
        while (next != sNextFreeRep) {
            if (reps[next].mRefCount == 0) {
                break;
            }
            ++next;
            if (next >= kRepCount) {
                next = 0;
            }
        }
        sNextFreeRep = (next == sNextFreeRep) ? -1 : next;
        if (gFxStringsPermanent) {
            reps[index].mFlags |= 1;
        }
        return &sFxStringReps[index];
    }
    return 0;
}

void fxStringReleaseRep(cFxStringRep* rep) {
    if (rep) {
        if (--rep->mRefCount == 0) {
            if (rep->mpNext != rep) {
                fxStringRemoveFromHashTable(rep);
            }
            fxStringFreeChars(rep);
        }
    }
}

void fxStringAddRefRep(cFxStringRep* rep) {
    if (rep) {
        ++rep->mRefCount;
    }
}

void fxStringFreeTransientReps() {
    for (u32 i = 0; i < kRepCount; ++i) {
        cFxStringRep* rep = &sFxStringReps[i];
        if (!(rep->mFlags & 1) && rep->mRefCount > 0) {
            rep->mRefCount = 0;
            if (rep->mpNext != rep) {
                fxStringRemoveFromHashTable(rep);
            }
            fxStringFreeChars(rep);
        }
    }
}

// operator==(cFxStringBuf, cFxStringBuf): the compare in the header's operator!= with (less, greater, equal) = (0, 0, 1)
int operator==(const cFxStringBuf& a, const cFxStringBuf& b) {
    return string16CompareThreeWay(a.chars(), b.chars(), 0, 0, 1, fxStringBufGetLength(&a), fxStringBufGetLength(&b));
}

// defined here; ~cXmlLineError expands it inline
cXmlError::~cXmlError() {
}

// the first out-of-line virtual of cXmlError, so its vtable is emitted here
void cXmlError::report() {
    getMessage();
}

cFxString8 cXmlError::getMessage() {
    return mcMessage;
}

// the derived class's vtable is emitted with its destructor
cXmlLineError::~cXmlLineError() {
}

// The XML reader's fixed strings: the entity names and the namespace names.
cFxStringBuf gEntityAmp("amp");
cFxStringBuf gEntityApos("apos");
cFxStringBuf gEntityGt("gt");
cFxStringBuf gEntityLt("lt");
cFxStringBuf gEntityQuot("quot");
cFxStringBuf gXmlnsPrefix("xmlns:");
cFxString gXmlName("xml");
cFxString gXmlnsName("xmlns");
