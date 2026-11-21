// The rig of a surface vehicle.
#ifndef GAME_CSURFACEVEHICLERIG_H
#define GAME_CSURFACEVEHICLERIG_H

#include "game/cUnitRig.h"

class cSurfaceVehicleRig : public cUnitRig {
public:
    cSurfaceVehicleRig();
    ~cSurfaceVehicleRig();
    virtual void init(int arg, int value);

  f32 mBodyPitch;
  f32 mBodyRoll;
  int mBase;
};

#endif
