#ifndef GAME_SWATERHIT_H
#define GAME_SWATERHIT_H

#include "game/sVector4.h"

// Where a ray or point test meets the water plane. getGroundHeight passes its
// sWaterHit* on, and most of it is written (it returns early when |x| or |z| >= 2048), so a caller's object must be this large.
struct sWaterHit {
  sVector4 mPosition;
  sVector4 mNormal;
  u8 mColour[4];
  u32 mMaterial;                  // not written by the water tests
};

#endif
