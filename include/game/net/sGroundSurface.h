// What cMovementController::mpHeightField points to; only the pointer follows.
#ifndef GAME_NET_SGROUNDSURFACE_H
#define GAME_NET_SGROUNDSURFACE_H

#include "game/net/sProbeHitSurface.h"

struct sGroundSurface {
  u8 pad_00[4];
  sProbeHitSurface* mpSurface;
};

#endif
