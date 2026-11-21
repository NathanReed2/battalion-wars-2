// What the chunk hands to its patches: 4 x 4 records.
#ifndef GAME_SCHUNKPATCHINFO_H
#define GAME_SCHUNKPATCHINFO_H

#include "game/gtypes.h"

struct sChunkPatchInfo {
  u16 mHeights[16];                // the control points' heights
  u8 mColours[16][4];              // the control points' colours; their brightest rgb channel picks the patch type
  u32 m60[20];                     // copied into the patch
  int mMaterial;                   // index into the material table: the patch's sprite
};

#endif
