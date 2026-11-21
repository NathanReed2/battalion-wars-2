// An aim state: its first virtual is cControllerAimGate's.
#ifndef GAME_CCONTROLLERSET1AIMGATE_H
#define GAME_CCONTROLLERSET1AIMGATE_H

#include "game/cControllerAimGate.h"

class cControllerSet1AimGate : public cControllerAimGate {
public:
    virtual int mayKeepHit(cPlayerAim*);
};

#endif
