// A position with the chunk it lies in.
#ifndef GAME_SCHUNKSPOT_H
#define GAME_SCHUNKSPOT_H

#include "game/gtypes.h"

class cWorldChunk;

struct sChunkSpot {
  f32 x;
  f32 z;
  cWorldChunk* mpChunk;
};

#endif
