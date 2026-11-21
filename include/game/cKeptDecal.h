// The object a cDestroyableObject keeps (set by another object; tested, cleared and released by its owner).
// The back pointer is the destroyable object that owns it.
#ifndef GAME_CKEPTDECAL_H
#define GAME_CKEPTDECAL_H

#include "game/gtypes.h"
#include "game/sU8Color.h"

struct sKeptDecalData {
  u32 mStamp;                  // the frame counter when it was set
  u8 mTimed;
  u8 pad_05[3];
  f32 mFadeStart;
  f32 mFadeEnd;
  sU8Color mColour;            // copies the colour it is given
  u8 pad_14[4];
  void* mpOwner;
  u8 pad_1C[0x34 - 0x1C];
};

class cKeptDecal : public sKeptDecalData {
public:
    virtual void release();                 // called when the object is still owned by the destroyable object
    virtual void setColour(const u8* colour);
};

#endif
