// An aim state: two virtuals that take the aim (cPlayerAim) of a controller.
#ifndef GAME_CSTICKAIMGATE_H
#define GAME_CSTICKAIMGATE_H

#include "game/cPlayerAim.h"

class cStickAimGate {
public:
    virtual int mayKeepHit(cPlayerAim*);
    virtual int mayAim(cPlayerAim*, sVector4*);
};

#endif
