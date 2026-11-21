// A position returned by value without being zeroed first: sVector4's constructor fills it, a POD struct comes back by a copy,
#ifndef GAME_SVECTOR4RET_H
#define GAME_SVECTOR4RET_H

#include "game/gtypes.h"

struct sVector4Ret {
    sVector4Ret() {}
    sVector4Ret(const sVector4Ret& other);

  f32 x;
  f32 y;
  f32 z;
  f32 w;
};

#endif
