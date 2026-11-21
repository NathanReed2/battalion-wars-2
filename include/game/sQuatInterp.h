// Interpolation between two rotations over a time span. Setting it up stores the two rotations (the second one
// negated when it lies on the far side; the angle between them, its sine and a mode 0 / 1 / 2 for the usual / nearly equal / opposite cases);
// sample evaluates it at a parameter in [0, 1].
#ifndef GAME_SQUATINTERP_H
#define GAME_SQUATINTERP_H

#include "game/gtypes.h"
#include "game/sQuaternion.h"

struct sQuatInterp {
    void set(const sQuaternion* from, const sQuaternion* to, f32 start, f32 end);
    void sample(sQuaternion* out, f32 time);                                         // the parameter is clamped (time - start) / (end - start)

  sQuaternion mFrom;
  sQuaternion mTo;
  f32 mAngle;
  f32 mSinAngle;
  s32 mMode;
  u8 pad_2C[4];
  f32 mStart;                      // the time span; -1.0 after construction
  f32 mEnd;
};

#endif
