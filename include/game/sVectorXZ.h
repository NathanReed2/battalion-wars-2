#ifndef GAME_SVECTORXZ_H
#define GAME_SVECTORXZ_H

#include "game/gtypes.h"

struct sVectorXZ {
  f32 x;
  f32 z;

    void set(f32 newX, f32 newZ) {
        x = newX;
        z = newZ;
    }
    f32 lengthSq() const {
        return x * x + z * z;
    }
};

#endif
