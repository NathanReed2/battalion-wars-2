// The movement controller of a water vehicle; it drives the movement state machine.
#ifndef GAME_CWATERVEHICLECONTROLLER_H
#define GAME_CWATERVEHICLECONTROLLER_H

#include "game/cSurfaceVehicleController.h"

class cSurfaceVehiclePhysics;
class cSurfaceVehiclePhysicsBase;
struct sVector4;

class cWaterVehicleController : public cSurfaceVehicleController {
public:
    cWaterVehicleController(cMovingUnit* unit);
    virtual ~cWaterVehicleController();
    virtual void updateGroundContact();
    virtual void applyMovement();
    virtual int recordInBoundsPosition();
    virtual void updateWaterContact();

  f32 mWavePhase;
  u8 pad_3AC[4];
  sVector4 mPush;
};

extern "C" {
cSurfaceVehiclePhysicsBase* physicsGetParams(cSurfaceVehiclePhysics* physics);  // cWaterVehicleController
sVector4* waterVehicleGetPush(cWaterVehicleController* controller);  // cWaterVehicleController
bool waterVehicleIsShallowAtPoint(cWaterVehicleController* controller, f32 turn, const sVector4& offset);  // the callee only reads the offset
void waterVehicleControllerMoveRemote();
void waterVehicleDriveWithPhysics(cWaterVehicleController* controller);
void waterVehicleMoveKinematic(cWaterVehicleController* controller);
void waterVehicleStopBeforeGround(cWaterVehicleController* controller, sVector4* velocity, f32, f32 turn);
}

#endif
