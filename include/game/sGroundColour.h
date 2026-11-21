// The ground colour of a world object: starts as the default light colour kColourByteGrey (constructor inlined into
// cDestroyableObject's and cSceneryCluster's).
#ifndef GAME_SGROUNDCOLOUR_H
#define GAME_SGROUNDCOLOUR_H

#include "types.h"

struct sGroundColour {
    sGroundColour();
    u8 c[4];
};

#endif
