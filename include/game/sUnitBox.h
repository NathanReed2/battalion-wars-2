// The box that starts as (-1, -1, -1) to (1, 1, 1).
#ifndef GAME_SUNITBOX_H
#define GAME_SUNITBOX_H

#include "game/sBounds.h"

// The box (-1, -1, -1) to (1, 1, 1) with an inline constructor
struct sUnitBounds : sBounds {
    sUnitBounds();
};

// The same box with the constructor and the copy as calls.
struct sUnitBox : sUnitBounds {
    sUnitBox();
    sUnitBox& operator=(const sUnitBox&);
};

#endif
