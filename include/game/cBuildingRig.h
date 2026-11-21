// A base of cBuildingImp: it keeps the building and its type data.
#ifndef GAME_CBUILDINGRIG_H
#define GAME_CBUILDINGRIG_H

#include "game/cRig.h"

class cBuildingImp;
class cBuildingImpBase;

class cBuildingRig : public cRig {
public:
    cBuildingRig();
    ~cBuildingRig();                                                // (not virtual)

    // cRig::animateJoints
    virtual void set(cBuildingImp* building, cBuildingImpBase* base);

  cBuildingImp* mBuilding;
  cBuildingImpBase* mBase;
};

#endif
