// cAmphibVehicle's movement controller: the movement state machine
// cSurfaceVehicleController that keeps the vehicle on the ground it floats over.
#ifndef GAME_CAMPHIBVEHICLECONTROLLER_H
#define GAME_CAMPHIBVEHICLECONTROLLER_H

#include "game/cSurfaceVehicleController.h"

class cAmphibVehicleController : public cSurfaceVehicleController {
public:
    cAmphibVehicleController(cMovingUnit* unit);
    virtual void applyMovement();
    virtual void updateWaterContact();
    virtual ~cAmphibVehicleController();
};

#endif
