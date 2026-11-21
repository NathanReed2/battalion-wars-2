// How strongly a unit is pushed by a hit at some depth: the curve of one kind of hit (hitGetResponse, unitSteering).
#ifndef GAME_SSTEERCURVE_H
#define GAME_SSTEERCURVE_H

#include "game/gtypes.h"

struct sSteerCurve {
  f32 mRange;                   // the reach of the hit is limited to it
  f32 mBase;
  int mMode;                    // 1: adds mSlope * max(-(contact . normal), 0)
  f32 mSlope;
    void set(f32 range, f32 base, int mode, f32 slope) {
        mBase = base;
        mRange = range;
        mMode = mode;
        mSlope = slope;
    }
};

#endif
