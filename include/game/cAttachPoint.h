#ifndef GAME_CATTACHPOINT_H
#define GAME_CATTACHPOINT_H

#include "game/sVector4.h"

// The thing an effect follows (a transform of four rows; the forward and position rows are used by the camera effect, all
// four by the effect engine).
struct cAttachPoint {
  sVector4 mRight;
  sVector4 mUp;
  sVector4 mForward;       // the direction the camera effect is placed along
  sVector4 mPosition;
};

#endif
