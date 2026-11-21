// What the world queries (worldQueryTreesSegment) hand their callbacks for each shape: the part of an animated model that the world's
// trees hold: a bounding sphere, the shape flags and the object the model belongs to.
// cPlayerAim's aim callback reads it too.
#ifndef GAME_SWORLDENTRY_H
#define GAME_SWORLDENTRY_H

#include "game/gtypes.h"

class cWorldObject;

struct sWorldEntry {
  f32 mCentre[3];
  f32 mRadius;
  u8 pad_10[0xC];
  u32 mShapeFlags;
  cWorldObject* mpOwner;
};

#endif
