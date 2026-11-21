// The movement controller of a ground vehicle; base cSurfaceVehicleController.
// A unit's movement state machine for a physics-driven unit.
#ifndef GAME_CGROUNDVEHICLECONTROLLER_H
#define GAME_CGROUNDVEHICLECONTROLLER_H

#include "game/cSurfaceVehicleController.h"
#include "game/sVector4.h"

class cMovingUnit;
class cSurfaceVehiclePhysics;
struct sMatrix;
struct sVector4;

class cReflectedPhysicsParams;
class cSurfaceVehiclePhysicsBase;

class cGroundVehicleController : public cSurfaceVehicleController {
public:
    cGroundVehicleController(cMovingUnit* unit);
    virtual void applyMovement();
    virtual int recordInBoundsPosition();
    virtual void updateWaterContact();
    void reset();
    void driveWithPhysics();
    void moveKinematic();
    void updateRemote();
    virtual ~cGroundVehicleController();

  cGroundVehicleController* mpSelf;
  u8 pad_3AC[4];
  sVector4 mUpVector;
  sVector4 mPreviousUpVector;
  u8 mbRemoteTuned;
  u8 pad_3D1[3];
  f32 mSpringZ;
  f32 mSpringX;
  f32 mDampingZ;
  f32 mDampingX;
  f32 mInertiaX;
  f32 mInertiaZ;
  f32 mCMHeight;
};

extern "C" {
cReflectedPhysicsParams* surfaceVehiclePhysicsGetParams(cSurfaceVehiclePhysicsBase* params);  // cGroundVehicleController
bool sphereQueryWarnCharacterOfRunOver(sVector4* hitSphere, void* user);
sVector4* unitGetLocalVelocity(cMovingUnit* unit);
void surfacePhysicsSetHitObject(cSurfaceVehiclePhysics* physics, u8 value);
void surfacePhysicsSetHitVehicle(cSurfaceVehiclePhysics* physics, u8 value);
void unitSetLocalVelocity(cMovingUnit* unit, const sVector4* value);
}

f32 lerp(f32 from, f32 to, f32 t);
void makeIdentity(sMatrix* matrix);
void makeRotationX(sMatrix* matrix, f32 angle);
void transposeRotation(f32* result, const f32* matrix);

#endif
