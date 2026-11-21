// A display object of the world chunks: drawn
// with a patch's state and chained per patch by mNextSlot, from the head indices of the chunk's slot table.
// cWorldChunk (the chunk's patches) reads the chain and the cell.
#ifndef GAME_CBEZIERDECAL_H
#define GAME_CBEZIERDECAL_H

#include "game/cDecal.h"
#include "game/sU8Color.h"

class cFreelist;

class cWorld;
struct sQuad;

class cBezierDecal;

extern "C" {
void* objectPoolTake(u32 size);                                       // operator new below calls it (size unread)
void objectPoolReleaseDeferred(cDecal* object);                 // operator delete below calls it
void decalListPushFront(cFlatDecal* decal, cFlatDecal** head, cFlatDecal** tail);
void bezierDecalClearPayload(cBezierDecal* object);                               // clears the payload and the edge levels
void bezierDecalDraw(cBezierDecal* object, void* a, void* b, int);     // callers pass a fourth word, unread
void bezierDecalDrawPatch(cBezierDecal* object, void* a, void* b, int);
}

class cBezierDecal : public cDecal {
public:
    virtual void deleteGroup();
    virtual void setGroupColour(const sU8Color* colour);
    virtual ~cBezierDecal();
    virtual cDecal* getNextGroup();

    cBezierDecal(u32 owner);                        // inline below

    static void* operator new(unsigned long size) {
        return objectPoolTake(size);
    }
    static void operator delete(void* object) {
        objectPoolReleaseDeferred((cDecal*)object);
    }

    // cDecal's fields come first
  u8 pad_38[0x100];
  u32* mpPayload;                     // the entry of the pool (by mKind)
  sU8Color mColour;
  u8 mByte[4];
  u8 mKind;
  u8 pad_145[3];
  s16* mpSlot;                        // the link in the slot table
  s16 mNextSlot;                      // index of the next object of the patch, -1 at the end
  u8 mCellX;                          // patch column
  u8 mCellZ;                          // patch row
};

extern cDecal* gBezierDecalFirst;                  // first and last object of the chain (cBezierDecal)
extern cDecal* gBezierDecalLast;

// put at the head of the chain, in no patch's slot list
inline cBezierDecal::cBezierDecal(u32 owner) : cDecal(owner) {
    decalListPushFront((cFlatDecal*)this, (cFlatDecal**)&gBezierDecalFirst, (cFlatDecal**)&gBezierDecalLast);
    mNextSlot = -1;
    mpSlot = 0;
    bezierDecalClearPayload(this);
}

extern "C" {
int bezierDecalCreateOnGround(void* owner, cWorld* world, u32 sprite, const sQuad* quad, const void* colour, u8 flags);  // cBackgroundThread
void bezierDecalsUpdateFades();
void entryStampFrame(u32* payload);
void objectCellSlotRemove(cBezierDecal* object);
void objectReleasePayload(cBezierDecal* object);
void bezierDecalsSetDrawState(int pass);  // the objects' draw state
void gxResetZScaleOffsetAndAlphaCompare();
}

extern cFreelist* gBezierDecalPool;  // the freelist whose elements are chained by an s16 index

extern "C" {
int bezierDecalsInit(u32 count);  // the sizes' decal count
void objectChainShutdown();
}

#endif
