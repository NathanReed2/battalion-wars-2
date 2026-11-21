// Movement parameters of a surface vehicle.
#ifndef GAME_CSURFACEVEHICLEPHYSICSBASE_H
#define GAME_CSURFACEVEHICLEPHYSICSBASE_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cReflectedPhysicsParams;

class cSurfaceVehiclePhysicsBase : public cEntity {
public:
    REFLECT_DECLARE(cSurfaceVehiclePhysicsBase)
    REFLECT_DECLARE_SUPER(cSurfaceVehiclePhysicsBase)
    static cTypeList sBaseTypes;

    cSurfaceVehiclePhysicsBase();
    virtual ~cSurfaceVehiclePhysicsBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  f32 collisionMass;
  f32 buoyancy;
  f32 driveAccln;
  f32 brakingAccln;
  f32 maxSlope;
  f32 attackSpeed;
  f32 reverseSpeed;
  f32 swimSpeed;
  f32 patrolSpeed;
  f32 velDamping;
  f32 lateralVelDamping;
  f32 speedBleedFactor;
  f32 maxTurnRate;
  f32 turnAccln;
  f32 turnDamping;
  f32 minSpeedToTurn;
  f32 maxAngleWithGround;
  f32 maxRoll;
  f32 maxRollRate;
  f32 Drag;
  f32 AngDrag;
  f32 BrakeCoeff;
  f32 MomentOfInertia;
  f32 controlEngineScale;
  f32 controlEngineDamping;
  f32 controlEngineError;
  f32 mBlockedSphereScale;
  cReflectedPhysicsParams* mPhysicsParams;
};

#endif
