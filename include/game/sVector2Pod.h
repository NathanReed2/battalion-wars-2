// Two floats without a constructor (SDK Vec2): sVector2 has one, which would make the SDK sample arrays dynamically
// constructed.
#ifndef GAME_SVECTOR2POD_H
#define GAME_SVECTOR2POD_H

#include "game/gtypes.h"

struct sVector2Pod {
  f32 x;
  f32 y;
};

#endif
