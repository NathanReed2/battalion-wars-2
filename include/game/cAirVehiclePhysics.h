// The flight controller of an air vehicle: a cEntity that is not reflected,
// built with the type's cAirVehiclePhysicsBase and kept by the air vehicle's movement controller
// (cAirVehicleController::mpFlightPhysics, viewed there as sFlightPhysicsView). Each frame turns the controls into the vehicle's speeds and
// turns from the flight data.
#ifndef GAME_CAIRVEHICLEPHYSICS_H
#define GAME_CAIRVEHICLEPHYSICS_H

#include "game/cEntity.h"
#include "game/cObstacleAvoidance.h"
#include "game/sVector4.h"

struct sFlightPhysicsView;

class cPhysicsObject;
struct sContact;
struct sVector4;

class cAirVehicle;
class cAirVehiclePhysicsBase;

class cAirVehiclePhysics : public cEntity, public cObstacleAvoidance {
public:
    cAirVehiclePhysics(cAirVehiclePhysicsBase* physics);
    virtual ~cAirVehiclePhysics();
    void setUnit(cAirVehicle* unit);
    void levelOut();
    void updateForwardSpeed(f32 input, sVector4* velocity);
    void updateStrafeSpeed(f32 input, f32* speed);
    void updateAimPitch();
    void wobble(sVector4* position);
    void keepAboveGround();
    void applyTilts();
    void updateClimb(const sVector4* input, sVector4* velocity);   // (the velocity is not read)
    void updateYaw(f32 input);
    void probeGround();
    void flutter(sVector4* controls);
    void update();
    void startRoll(int mode, int restart);
    void resetRoll();
    void barrelRoll();
    int isRolling();
    int canRoll();

    // the cObstacleAvoidance base (the obstacle nudge) follows
  f32 mPitchTarget;
  f32 mYawTarget;
  f32 mBankTarget;
  cAirVehiclePhysicsBase* mpPhysics;   // the type's physics data (the constructor's argument)
  cAirVehicle* mpUnit;
  u8 mHasUnit;
  u8 pad_3D[3];
  f32 mPitch;
  f32 mHeading;
  f32 mVerticalSpeed;                          // the climb speed
  f32 mForwardSpeed;
  f32 mStrafeSpeed;
  f32 mTurnSpeed;
  f32 mTiltSpeed;
  s32 mRollMode;                          // the barrel roll mode; 3 from the constructor
  f32 mRollStartTime;
  f32 mRollAngle;
  sVector4 mRollOffset;                     // gOrigin from the constructor
};

extern "C" {
void airUnitTouchSceneryCluster(cPhysicsObject* unit, sVector4* hitSphere);  // cAirVehiclePhysics: the callback's path for scenery clusters
void contactRecordConstruct(sContact* contact);
int rollStartedRecently(sFlightPhysicsView* input);  // cAirVehiclePhysics
}

#endif
