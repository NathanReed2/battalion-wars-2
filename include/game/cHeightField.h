// The height field that cShoreGrids steps: two grids
// of 64 x 64 floats, taken in turns, the texture they are drawn into, and sources that drop a bump
// in a random place for a random time.
#ifndef GAME_CHEIGHTFIELD_H
#define GAME_CHEIGHTFIELD_H

#include "game/gtypes.h"

struct sRippleSource {
  u32 mX;
  u32 mY;
  u32 mTimer;
};

class cHeightField {
public:
    // the grid index mask (heightFieldBuildNormalLevel)
    u32 sizeMask(u32 size) const { u32 mask = size - 1; return mask; }

  void* mpTexture;           // releases it
  u32 mpSprite;                // the texture's sprite
  void* mpTexBuffer;             // flushed by (texture buffer)
  void* mpTexObj;            // the GXTexObj of mpTexture (64 x 64, mipmaps)
  f32 mGrids[2][64 * 64];
  f32* mpGridA;
  f32* mpGridB;
  s32 mBuffer;               // 0 or 1: which of the two grids is B
  u32 mCount;                // sources
  u32 mPeriod;
  f32 mIncrement;
  sRippleSource mSources[1];
};

#endif
