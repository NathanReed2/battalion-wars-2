// The data behind sGroundSurface::mpSurface; only the byte passes to the effect spawner.
#ifndef GAME_NET_SPROBEHITSURFACE_H
#define GAME_NET_SPROBEHITSURFACE_H

#include "game/gtypes.h"

struct sProbeHitSurface {
  u8 pad_00[0x29];
  u8 mSurfaceKind;                       // the surface kind
};

#endif
