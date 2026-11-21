// An aim state.
#ifndef GAME_CPOINTERAIMGATE_H
#define GAME_CPOINTERAIMGATE_H

#include "game/cPlayerAim.h"

class cPointerAimGate {
public:
    virtual int mayKeepHit(cPlayerAim*);
    virtual int mayAim(cPlayerAim*, sVector4*);
};

#endif
