// Two spheres joined by a segment, built from a body's bounds (the box's longer horizontal side is the
// diameter, the spheres sit at its top and bottom). 16-aligned.
#ifndef GAME_SCAPSULE_H
#define GAME_SCAPSULE_H

#include "game/sSphere.h"

struct sCapsule {
  sSphere mTop;
  sSphere mBottom;
} __attribute__((aligned(16)));

#endif
