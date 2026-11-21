// Reflected class. Movement
// parameters of a boat or submarine.
#ifndef GAME_CWATERVEHICLEPHYSICSBASE_H
#define GAME_CWATERVEHICLEPHYSICSBASE_H

#include "game/cSurfaceVehiclePhysicsBase.h"

class cWaterVehiclePhysicsBase : public cSurfaceVehiclePhysicsBase {
public:
    REFLECT_DECLARE(cWaterVehiclePhysicsBase)
    static cTypeList sBaseTypes;

    cWaterVehiclePhysicsBase();
    virtual void onLevelLoaded();                                          // calls the base's
    static cReflect* create(const cObjectCreateArgs* args);

    // the wave motion of waterVehicleMoveKinematic (cWaterVehicleController)
  f32 mBobRollAmount;                      // times cos(wave phase): the roll of waterVehicleMoveKinematic
  f32 mBobPitchAmount;                      // times sin(0.793 * wave phase): the angle waterVehicleMoveKinematic passes to matrixRotateX
  f32 mBobVelocityFactor;                      // times the scaled vehicle speed: the wave phase's increment
  f32 mBobSpeed;                      // times (that increment + 0.1): added to the wave phase
  f32 mTestWaterPhysAttribute;
    // "Simple Physics"
  f32 mGlobalForceFactor;
  f32 mBuoyancyFloatWidth;
  f32 mBuoyancyFloatDepth;
  f32 mBuoyancyForceDepth;
  f32 mBuoyancyForce;
  f32 mEnginePower;
  f32 mReversingModifier;
  f32 mRudderForceVelocity;
  f32 mRudderForceAtRest;
  f32 mKeelForceAmount;
  f32 mAngularResistanceFactor;
  f32 mGroundFriction;
  f32 mAntiBeachingFactor;
  f32 mBeachingSpeed;
    // "Advanced Physics"
  f32 mSpeedLift;
  f32 mWaterResistanceForce;
  f32 mWaterResistanceHeight;
  f32 mWaterResistance4PointMix;
  f32 mBuoyancyFloatForwardsLength;
  f32 mBuoyancyFloatBackwardsLength;
  f32 mBuoyancyForcePosHeight;
  f32 mRudderPosHeight;
  f32 mRudderForcePosHeight;
  f32 mKeelForcePosHeight;
  f32 mKeelForcePosLength;
  f32 mWaterResistanceVerticalMul;
};

#endif
