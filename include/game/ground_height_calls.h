// The ground-height query of the world, shared by the files that call it.
#ifndef GAME_GROUND_HEIGHT_CALLS_H
#define GAME_GROUND_HEIGHT_CALLS_H

#include "game/sWaterHit.h"

// The height of the ground under hit->mPosition (x, z). The callee writes most of the
// sWaterHit (position, normal, colour), so every caller passes a full sWaterHit, never a bare vector.
float getGroundHeight(sWaterHit* hit);

#endif
