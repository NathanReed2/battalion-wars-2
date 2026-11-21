// An aim state.
#ifndef GAME_CCONTROLLERSET2AIMGATE_H
#define GAME_CCONTROLLERSET2AIMGATE_H

#include "game/cControllerAimGate.h"

class cControllerSet2AimGate : public cControllerAimGate {
public:
    virtual int mayKeepHit(cPlayerAim*);
};

#endif
