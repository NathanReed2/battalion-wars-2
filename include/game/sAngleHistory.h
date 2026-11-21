// The last angles of a value, a ring of mCount samples wrapped to +-pi.
#ifndef GAME_SANGLEHISTORY_H
#define GAME_SANGLEHISTORY_H

#include "game/gtypes.h"

struct sAngleHistory {
  f32 mSamples[30];
  int mCount;
  int mIndex;          // the newest sample
};

#endif
