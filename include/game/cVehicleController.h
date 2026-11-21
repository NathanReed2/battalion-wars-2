// An abstract movement controller.
#ifndef GAME_CVEHICLECONTROLLER_H
#define GAME_CVEHICLECONTROLLER_H

#include "game/cMovementController.h"

class cSurfaceVehicleController;

class cVehicleController : public cMovementController {
public:
    cVehicleController(cMovingUnit* unit);
    ~cVehicleController();
};

extern "C" {
void unitApplySinkDamage(cSurfaceVehicleController* controller, f32 height, f32 scale);
}

#endif
