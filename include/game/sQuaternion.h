// A rotation as x, y, z, w (quaternionMultiply multiplies two: out = a * b).
#ifndef GAME_SQUATERNION_H
#define GAME_SQUATERNION_H

#include "game/gtypes.h"

struct sQuaternion {
  f32 x;
  f32 y;
  f32 z;
  f32 w;
};

#endif
