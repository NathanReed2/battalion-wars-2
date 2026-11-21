// The rig of a unit.
#ifndef GAME_CUNITRIG_H
#define GAME_CUNITRIG_H

#include "game/cRig.h"

class cUnitRig : public cRig {
public:
    cUnitRig();
    ~cUnitRig();

  int mpOwnerUnit;
};

#endif
