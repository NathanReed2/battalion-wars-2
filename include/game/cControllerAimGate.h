#ifndef GAME_CCONTROLLERAIMGATE_H
#define GAME_CCONTROLLERAIMGATE_H

#include "game/cPlayerAim.h"

// The two controller-set aim states' base: they share its mayAim.
class cControllerAimGate {
public:
    // an empty destructor
    ~cControllerAimGate() {}
    virtual int mayKeepHit(cPlayerAim*) = 0;
    virtual int mayAim(cPlayerAim*, sVector4*);
};

#endif
