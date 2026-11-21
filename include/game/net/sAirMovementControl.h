// What cOrderUnit::getAirController gives out: the animation state of an air vehicle; it has a vtable
// and a pointer chain to the vehicle's data.
#ifndef GAME_NET_SAIRMOVEMENTCONTROL_H
#define GAME_NET_SAIRMOVEMENTCONTROL_H

#include "game/gtypes.h"
#include "game/sVector4.h"

// the chain that leads to two floats
struct sAirFlightParams {
  u8 pad_00[0x20];
  f32 mForwardMaxSpeed;
  f32 mForwardMinSpeed;                      // cAirVehicle's getThrottleLevel tests it with 0
  f32 mBackwardMaxSpeed;                      // cAirVehicle::getBackwardSpeed
  f32 mCruiseSpeed;                      // cAirVehicle::getPatrolSpeed
  u8 pad_30[4];
  f32 mStrafeTopSpeed;                      // cAirVehicle::getStrafeSpeed
  u8 pad_38[0x10];
  f32 mMaxRotnRate;
  u8 pad_4C[0x30];
  f32 mCruiseHAG;                      // added to the unit's height
  f32 mMaxHAG;                      // airVehicleUpdateCloudValue divides the height above the ground by it
  f32 mMinHAT;                      // added to the target's height (the flying height above it)
  f32 mMaxHAT;                      // below the target's height + it the strafing aircraft descends
  f32 mMinBladeSpeed;                      // the controller's blade speed is compared with it
  f32 mMaxBladeSpeed;                      // getThrottleLevel divides the controller's blade speed by it
};

struct sAirPhysicsParams {
  u8 pad_00[0x14];
  sAirFlightParams* mpData;
  f32 mFallingSpinAcc;                      // cAirVehicle adds it to a falling rotor vehicle's spin
  f32 mFallingVertAcc;                      // and takes it off the fall velocity (the rotor vehicle's gravity)
  f32 mMass;                      // cAirVehicle::getMass answers it
};

struct sAirFlightPhysics {
  u8 pad_00[0x34];
  sAirPhysicsParams* mpBlock;
};

struct sAirMovementControl {
    virtual void goToPosition(const sVector4*, int, int, int, int, f32, f32, f32, f32);   // (position, 1, 1, 0, 0, 20.0, two values of the data, 0.0)
    virtual void turnTowardsPosition();
    virtual void stop();
    virtual void updateSteering();
    virtual void updateGroundContact();
    virtual void applyMovement();
    virtual void stepTurnRate();
    virtual void postStepUpdate();
    virtual void isSwimming();
    virtual void isJumping();
    virtual void hasReachedFinalGoal();
    virtual bool hasReachedGoal();                       // true once the aircraft has arrived

  u8 pad_004[0x100];
  f32 mLastDistanceSq;                    // the squared distance to the destination (fastSqrt of it)
  u8 pad_108[0x148];
  sAirFlightPhysics* mpFlightPhysics;
  u8 pad_254[0x30];
  u8 mbExactArrival;                    // cGoToAreaOrder's constructor tests the byte of an air vehicle
  u8 pad_285[7];
  s32 mFlightState;                    // set to 9 on the first update
};

#endif
