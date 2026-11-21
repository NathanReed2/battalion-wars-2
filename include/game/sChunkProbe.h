// The record patchProbe / groundProbeWithoutPatch fill for a position in a world chunk (cBatchArrayPool's functions read its flag bytes);
// cWorldChunk adds the patch it fell in.
#ifndef GAME_SCHUNKPROBE_H
#define GAME_SCHUNKPROBE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

struct sChunkProbe {
  sVector4 mPosition;              // the point on the ground
  sVector4 mNormal;

  u8 mFlag20;
  u8 mFlag21;                      // bit 4 is cleared after use
  u8 mCellX;                       // patch column
  u8 mCellZ;                       // patch row
  u8 mColour[4];                   // the patch colour
  u32 m28;                         // a word of the patch
};

#endif
