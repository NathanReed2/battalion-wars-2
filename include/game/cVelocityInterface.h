// Interface with one virtual: a base of cIncidental and of cUnit.
#ifndef GAME_CVELOCITYINTERFACE_H
#define GAME_CVELOCITYINTERFACE_H

#include "game/sVector4.h"

class cVelocityInterface {
public:
    virtual const sVector4* getVelocity() = 0;  // cIncidental's returns its velocity; cUnit's its mVelocity

};

#endif
