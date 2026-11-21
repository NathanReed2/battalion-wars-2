// A box (minimum, maximum) as the world chunk code builds it on the stack: the same eight constants as the frustum's bounds,
// then the members set by the caller. frustumClassifyBox takes the pair as two vectors.
#ifndef GAME_SCHUNKBOX_H
#define GAME_SCHUNKBOX_H

#include "game/sVector4.h"

struct sChunkBox {
    sChunkBox() {
        mMin.z = -1.0f;
        mMin.y = -1.0f;
        mMin.x = -1.0f;
        mMax.z = 1.0f;
        mMax.y = 1.0f;
        mMax.x = 1.0f;
        mMax.w = 1.0f;
        mMin.w = 1.0f;
    }

  sVector4 mMin;
  sVector4 mMax;
};

#endif
