// One row of the render statistics table (11 rows): the last 16 samples of a profile counter of the render passes
// (cSceneRenderer draws them). The default constructor zeroes the 19 words.
#ifndef GAME_SSTATROW_H
#define GAME_SSTATROW_H

#include "game/gtypes.h"

struct sStatRow {
    sStatRow();

  u32 mSamples[16];
  u32 mMax;
  u32 mAverage;
  u32 mSlot;
};

#endif
