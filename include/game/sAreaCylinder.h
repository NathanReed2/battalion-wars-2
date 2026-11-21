// A vertical cylinder for the world's area query.
#ifndef GAME_SAREACYLINDER_H
#define GAME_SAREACYLINDER_H

#include "game/gtypes.h"
#include "game/sVector3.h"

class cWorld;
struct sVector4;
struct sAreaCylinder;

extern "C" int worldQueryCylinder(cWorld*, sAreaCylinder*, u32, bool (*)(sVector4*, void*), void*, int);

// The area of AddToGroup's query: a vertical cylinder of unbounded height.
struct sAreaCylinder {
  sVector3 mCentre;
  u8 pad_0C[4];                                      // the centre's w: msgQueueVisitObjectsInRadius copies it with the centre
  f32 mRadiusSquared;
  f32 mRadius;
  f32 mHeight;
  f32 mBottom;
};

#endif
