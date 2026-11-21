// Base of the engine materials-and-shapes wrappers and the record it holds.
#ifndef GAME_CPHYSICSHEIGHTTILE_H
#define GAME_CPHYSICSHEIGHTTILE_H

#include "game/net/sVec2.h"
#include "game/gtypes.h"

class cWorld;

// The user data of a shape, reset by its destructor.
struct sShapeUserData {
    sShapeUserData() : mKind(0), mpOwner(0), mFriction(0.0f), mMaterial(0), mGroup(0), mFlags(0), mIndex(0), mSlipRatio(1.0f) {}
    inline ~sShapeUserData();
  s32 mKind;
  void* mpOwner;                  // the object that set the record up
  f32 mFriction;
  s32 mMaterial;
  s32 mGroup;
  s32 mFlags;
  s32 mIndex;
  f32 mSlipRatio;
};

// Base of the wrappers around the engine's materials-and-shapes pool
class cPhysicsHeightTile {
public:
    cPhysicsHeightTile();
    static void* operator new(u32 size);
    static void operator delete(void* object);
    virtual void release() = 0;
    virtual ~cPhysicsHeightTile();
    virtual void setOwner(int arg) = 0;
    virtual void reset() = 0;
    virtual int buildFromWorld(cWorld* world, f32* position) = 0;
    virtual int buildFlatForBox(const f32* matrix, const f32* box) = 0;      // reads the matrix's rows and the box's corners

  s32 mOwner;
  u8 mbInUse;
  u8 pad_09[3];
  s32 mCellX;
  s32 mCellZ;
  u32 mStamp;                      // the stamp: the oldest item is reused
  f32 mfHeights[16];
  s32 mMaterials[16];
  u8 mbValid;
  u8 pad_99[3];
  sVec2 mOrigin;
    sShapeUserData mRecord;
    const f32* mpMatrix;            // the matrix the item was made for
};

extern "C" {
int heightGridSampleWorld(cPhysicsHeightTile* self, cWorld* world, f32* position);
}

#endif
