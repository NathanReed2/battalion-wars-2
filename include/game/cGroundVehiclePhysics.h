// Physics controller of a ground vehicle, created by cGroundVehicle.
// It adds no members to cSurfaceVehiclePhysics.
#ifndef GAME_CGROUNDVEHICLEPHYSICS_H
#define GAME_CGROUNDVEHICLEPHYSICS_H

#include "game/cSurfaceVehiclePhysics.h"

class cGroundVehiclePhysics : public cSurfaceVehiclePhysics {
public:
    cGroundVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle);
    virtual ~cGroundVehiclePhysics();
};

#endif
