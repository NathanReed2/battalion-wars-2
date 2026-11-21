// Two floats with a constructor.
#ifndef GAME_SVECTOR2_H
#define GAME_SVECTOR2_H

#include "game/gtypes.h"

struct sVector2 {
    sVector2() {}
    sVector2(f32 px, f32 py) {
        x = px;
        y = py;
    }

    // sQuad's corners, built by members
    sVector2 operator-() const {
        sVector2 r;
        r.x = -x;
        r.y = -y;
        return r;
    }

  f32 x;
  f32 y;
};

#endif
