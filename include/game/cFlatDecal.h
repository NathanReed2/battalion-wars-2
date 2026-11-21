// "Flat Decal" object: taken from the freelist "Flat Decal"
// all of them are deleted by.
#ifndef GAME_CFLATDECAL_H
#define GAME_CFLATDECAL_H

#include "game/cDecal.h"
#include "game/sU8Color.h"
#include "game/sVector4.h"
#include "game/sBounds.h"

// the engine set-up block (engineStart reads it); the default values are the data
struct sEngineInit {
  u32 mVersion;                      // 5, not read by engineStart
  u32 mSpriteCount;                      // spriteCreateFreelist's argument
  u32 mViewerCount;                      // viewCreateFreelist's argument
  u32 mLightCount;                      // not read by engineStart
  u32 mTextureGroupCount;                      // textureLayerStart's first argument
  u32 mTextureCount;                      // its second
  u32 mRenderTargetCount;          // createRenderTargetList's argument
};

extern sEngineInit gEngineInitDefaults;  // the defaults

class cFlatDecal : public cDecal {
public:
    virtual void deleteGroup();                                   // deletes the objects of this group
    virtual void setGroupColour(const sU8Color* colour);                               // sets the colour of the objects of this group
    virtual ~cFlatDecal();
    virtual cDecal* getNextGroup();                                // sets bit 0 of the flags of the objects of this group; the first object after it

    inline cFlatDecal(u32 owner);                         // inline in (cFlatDecal)

    static void* operator new(unsigned long size);          // from the freelist
    static void operator delete(void* object);              // back to the freelist

  sVector4 mPosition;                          // gOrigin when made
  sBounds mBounds;                             // the box of the corners
  u8 mDepthUpdate;                             // passes it to drawStateSetDepthUpdate
  u8 pad_69[3];
  u32 mDrawKind;
  sU8Color mColour;
  f32 mCorners[4][3];                          // the quad, drawn as a strip of four
  f32 mUVs[4][2];                              // their texture coordinates
  u8 pad_C4[4];
};

extern "C" {
void decalUpdateFades();
void decalBeginDrawState(int);  // the argument is unused
void decalDeleteCallback(cFlatDecal* decal);
void decalDraw(cFlatDecal* decal, int);
void decalDrawClipped(cFlatDecal* decal, int behind);
void decalDrawKind(u32 kind);
void flatDecalOnCreate(cFlatDecal*);
void flatDecalOnDestroy(cFlatDecal*);
void gxResetZScaleOffset();
void engineStart(int, const sEngineInit*, int, int);
void engineShutDown();
int decalCreateFreelist(u32 count);  // 0 when there is no slot
void decalDeleteAll();
}

#endif
