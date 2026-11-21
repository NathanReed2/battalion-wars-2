// Base of the "Flat Decal" objects (cFlatDecal).
// Every virtual is pure or inline. Only what the decal code reads is modelled.
#ifndef GAME_CDECAL_H
#define GAME_CDECAL_H

#include "game/gtypes.h"
#include "game/sU8Color.h"

class cFlatDecal;

struct sDecalCommon {
  u32 mBorn;                   // frame it was made
  u8 mbFades;                   // whether it fades; cleared by the constructor
  u8 pad_05[3];
  f32 mFadeStart;              // seconds: the fade starts, then deletes the group at mFadeEnd
  f32 mFadeEnd;
  sU8Color mBaseColour;        // 0x40 grey from the constructor; copies it into the decal's colour
  u32 mStamp;                  // frame the object was last drawn
  u32 mDrawHandle;                  // cleared by the destructor
  cFlatDecal* mpNext;        // list links
  cFlatDecal* mpPrev;
  u32 mGroup;                  // objects of one group follow each other in the list
  void* mpOwner28;            // the object whose light colour tints this one
  u32 mFlags;
  u8 mPriority;                // deletes the newest group whose priority is at most a value
  u8 pad_31[3];
};

extern u32 gFlatDecalGroup;                    // the group of the next Flat Decal

class cDecal : public sDecalCommon {
public:
    cDecal(u32 owner) {               // inline
        mbFades = 0;
        mStamp = 0;
        mDrawHandle = owner;
        mGroup = gFlatDecalGroup;
        mFlags = 0;
        mBaseColour.r = mBaseColour.g = mBaseColour.b = mBaseColour.a = 0x40;
    }
    virtual void deleteGroup() = 0;              // pure, as are setGroupColour and getNextGroup
    virtual void setGroupColour(const sU8Color*) = 0;
    virtual ~cDecal() {
        mDrawHandle = 0;
    }
    virtual cDecal* getNextGroup() = 0;           // the first object after this group
};

#endif
