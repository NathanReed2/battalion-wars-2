// A bank of samples loaded from one sound chunk.
#ifndef GAME_SSAMPLEBANK_H
#define GAME_SSAMPLEBANK_H

#include "game/gtypes.h"

class cSample;

struct sSampleBank {
  sSampleBank* mpNext;
  u32 mCount;
  cSample* mpSamples;      // mCount samples
};

#endif
