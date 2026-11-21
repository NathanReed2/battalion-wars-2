// A value that follows an angle with a limited step: the limits and the current speed.
#ifndef GAME_SANGLEFOLLOWER_H
#define GAME_SANGLEFOLLOWER_H

#include "game/gtypes.h"

struct sAngleFollower {
    sAngleFollower() : mStepScale(1.0f) {}

  f32 mLimit;          // the largest speed
  f32 mStepFraction;
  f32 mSpeed;          // the speed
  f32 mStepScale;          // the share of the step that is left, grown by 1.1 up to 1 each call
  u8 mWrapAngle;
};

#endif
