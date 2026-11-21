// Four-float block as the net messages carry it.
#ifndef GAME_NET_SNETVEC4_H
#define GAME_NET_SNETVEC4_H

#include "game/gtypes.h"

struct sNetVec4 {
  f32 x;
  f32 y;
  f32 z;
    f32 w;

    sNetVec4() {}
    sNetVec4(const sNetVec4& other) : x(other.x), y(other.y), z(other.z), w(other.w) {}
};

#endif
