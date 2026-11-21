// The particle lists of the effect engine: a circular
// list of links to particles (cTequilaParticleList), the pool of free links they are taken from and given back to, and the order the
// lists are sorted by.
#include "game/tequila.h"
#include "game/sVector4.h"
#include "game/tequilaDelete.h"
#include "game/cParticleInterface.h"
#include "game/tequilaCalls.h"

extern "C" {
typedef void* ctor_dtor_ptr;            // NMWException.h's type, which the game cannot include
typedef unsigned long size_t;
void* __construct_new_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, size_t, size_t);
}

int gTequilaLinkCount;                   // the number of links
sTequilaLink* gTequilaLinkPool;         // the array the free links are
u8 gTequilaLinksExhausted;                    // set once when the free list ran out

__declspec(weak) sVector4 gTequilaParticleListZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
cTequilaParticleList gTequilaFreeParticleLinks;          // the free links, with its destructor chain node

// frees an array the engine made with a 0x10-byte header
static inline void freeLinks(sTequilaLink* array) {
    if (array) {
        tequilaFreeArray((u8*)array - 0x10);
    }
}

extern "C" {

void tequilaFreeLinkPool() {
    if (gTequilaLinkPool) {
        freeLinks(gTequilaLinkPool);
        gTequilaFreeParticleLinks.mCount = 0;
        gTequilaFreeParticleLinks.mEnd.mpNext = &gTequilaFreeParticleLinks.mEnd;
        gTequilaFreeParticleLinks.mEnd.mpPrev = &gTequilaFreeParticleLinks.mEnd;
    }
}

void tequilaCreateLinkPool(int count) {
    void* memory = tequilaAllocArray(count * sizeof(sTequilaLink) + 0x10);
    gTequilaLinkPool = (sTequilaLink*)__construct_new_array(memory, 0, 0, sizeof(sTequilaLink), count);
    for (u32 i = 0; i < count; i++) {
        sTequilaLink* link = &gTequilaLinkPool[i];
        gTequilaFreeParticleLinks.mCount++;
        link->mpNext = &gTequilaFreeParticleLinks.mEnd;
        link->mpPrev = gTequilaFreeParticleLinks.mEnd.mpPrev;
        gTequilaFreeParticleLinks.mEnd.mpPrev->mpNext = link;
        gTequilaFreeParticleLinks.mEnd.mpPrev = link;
    }
    gTequilaLinkCount = count;
}

}

cTequilaParticleList::cTequilaParticleList() {
    mCount = 0;
    mEnd.mpNext = &mEnd;
    mEnd.mpPrev = &mEnd;
    mEnd.mpParticle = 0;
}

cTequilaParticleList::~cTequilaParticleList() {}

extern "C" {

// key = mSortKey + 4 * mode (u32); true when b's key is the larger.
int tequilaIsSecondLinkAbove(sTequilaLink* a, sTequilaLink* b) {
    sTequilaParticle* first = a->mpParticle;
    sTequilaParticle* second = b->mpParticle;
    f32 keyA = first->mSortKey + 4.0f * (f32)(u32)first->mpOwner->mMode;
    f32 keyB = second->mSortKey + 4.0f * (f32)(u32)second->mpOwner->mMode;
    return keyB > keyA;
}

// sorts the list by the particles' keys (tequilaIsSecondLinkAbove): the key is the interface's value at the particle's world
// position; a bottom-up merge sort of the chain, runs of 1, 2, 4 ... links
void tequilaSortParticleList(cTequilaParticleList* list) {
    sTequilaParticle* particle;
    sTequilaLink* first;
    sTequilaLink* link = list->mEnd.mpNext;
    if (link != &list->mEnd) {
        for (; link != &list->mEnd; link = link->mpNext) {
            particle = link->mpParticle;
            sVector4 position;
            tequilaParticleComputeWorldPosition(particle, &position);
            particle->mSortKey = gParticleInterface->getNearestViewDistanceSq(&position);
        }
        sTequilaLink* head = list->mEnd.mpNext;
        sTequilaLink* second;
        sTequilaLink* tail;
        int runLength;
        int merges;
        runLength = 1;
        tail = 0;
        head->mpPrev = 0;
        list->mEnd.mpPrev->mpNext = 0;
        for (;;) {
            first = head;
            head = 0;
            tail = 0;
            merges = 0;
            while (first) {
                merges++;
                second = first;
                int firstCount = 0;
                for (int i = 0; i < runLength; i++) {
                    second = second->mpNext;
                    firstCount++;
                    if (!second) {
                        break;
                    }
                }
                int secondCount = runLength;
                while (firstCount > 0 || (secondCount > 0 && second)) {
                    sTequilaLink* next;
                    if (firstCount == 0) {
                        next = second;
                        second = second->mpNext;
                        secondCount--;
                    } else if (secondCount == 0 || !second) {
                        next = first;
                        first = first->mpNext;
                        firstCount--;
                    } else if (tequilaIsSecondLinkAbove(first, second) <= 0) {
                        next = first;
                        first = first->mpNext;
                        firstCount--;
                    } else {
                        next = second;
                        second = second->mpNext;
                        secondCount--;
                    }
                    if (tail) {
                        tail->mpNext = next;
                    } else {
                        head = next;
                    }
                    next->mpPrev = tail;
                    tail = next;
                }
                first = second;
            }
            tail->mpNext = 0;
            if (merges <= 1) {
                list->mEnd.mpNext = head;
                list->mEnd.mpPrev = tail;
                tail->mpNext = &list->mEnd;
                head->mpPrev = &list->mEnd;
                return;
            }
            runLength <<= 1;
        }
    }
}

int tequilaListAddParticle(cTequilaParticleList* list, sTequilaParticle* particle) {
    sTequilaLink* link = gTequilaFreeParticleLinks.mEnd.mpNext;
    if (link == &gTequilaFreeParticleLinks.mEnd) {
        if (gTequilaLinksExhausted == 0) {
            gTequilaLinksExhausted = 1;
        }
        return 0;
    }
    if (link != &gTequilaFreeParticleLinks.mEnd) {
        link->mpParticle = particle;
        sTequilaLink* end = &list->mEnd;
        gTequilaFreeParticleLinks.mCount--;
        link->mpNext->mpPrev = link->mpPrev;
        link->mpPrev->mpNext = link->mpNext;
        list->mCount++;
        link->mpNext = end;
        link->mpPrev = end->mpPrev;
        end->mpPrev->mpNext = link;
        end->mpPrev = link;
        return 1;
    }
    return 0;
}

void tequilaListRemoveParticle(cTequilaParticleList* list, sTequilaParticle* particle) {
    for (sTequilaLink* link = list->mEnd.mpNext; link != &list->mEnd; link = link->mpNext) {
        if (link->mpParticle == particle) {
            link->mpParticle = 0;
            sTequilaLink* first = gTequilaFreeParticleLinks.mEnd.mpNext;
            list->mCount--;
            link->mpNext->mpPrev = link->mpPrev;
            link->mpPrev->mpNext = link->mpNext;
            gTequilaFreeParticleLinks.mCount++;
            link->mpNext = first;
            link->mpPrev = first->mpPrev;
            first->mpPrev->mpNext = link;
            first->mpPrev = link;
            return;
        }
    }
}

void tequilaListClear(cTequilaParticleList* list) {
    sTequilaLink* end = &list->mEnd;
    while (list->mEnd.mpNext != end) {
        tequilaListRemoveParticle(list, list->mEnd.mpNext->mpParticle);
    }
}

}
