// A base of cAirVehicle: it keeps the unit and its type data.
#ifndef GAME_CAIRVEHICLECONTROLS_H
#define GAME_CAIRVEHICLECONTROLS_H

#include "game/gtypes.h"

class cUnit;
class sAirVehicleBase;

// The unit pointer's polymorphic base: stores mpUnit before the vptr.
class cUnitControlsBase {
public:
    cUnitControlsBase() : mpUnit(0) {}
    virtual ~cUnitControlsBase() {}

  cUnit* mpUnit;
};

class cAirVehicleControls : public cUnitControlsBase {
public:
    cAirVehicleControls();
    virtual ~cAirVehicleControls()
#ifndef CAIRVEHICLE_COPIES_LATE
    {}
#else
    ;
#endif
    virtual void initLimits(cUnit* unit, sAirVehicleBase* base); // stores both
    bool aimTiltExceedsMax();
    bool isMovingForwardBelowMinHAG();

  sAirVehicleBase* mpBase;
  u8 pad_0C[4];
  f32 mInputs[4];
};

#endif
