// The movement controller of an air vehicle, a base of cAirVehicle. The destructor is not virtual.
    // sAirMovementControl (net/sAirMovementControl.h) is another view of this class.
#ifndef GAME_CAIRVEHICLECONTROLLER_H
#define GAME_CAIRVEHICLECONTROLLER_H

#include "game/cVehicleController.h"
#include "game/sVector3.h"

class cAirVehiclePhysicsBase;
class cUnit;
struct sGroundXZ;

    // The flight physics as the controller sees it: a view of cAirVehiclePhysics (cAirVehiclePhysics.h).
    // rollStartedRecently (cAirVehiclePhysics) takes it; sAirFlightPhysics (net/sAirMovementControl.h) is another view.
struct sFlightPhysicsView {
  u8 pad_00[0x18];
  sVector4 mNudge;                             // cAirVehicle::revive resets it to gOrigin
  f32 mPitchTarget;                                  // revive copies kVec3Zero into these three
  f32 mYawTarget;
  f32 mBankTarget;
  cAirVehiclePhysicsBase* mpPhysics;           // the constructor's argument (the type data's mPhysicsBase)
  cMovingUnit* mpUnit;                         // stores it and sets mbHasUnit
  u8 mbHasUnit;
  u8 pad_3D[3];
  f32 mPitch;                                  // cAirVehicle::getPitch answers it
  f32 mHeading;                                  // cAirVehicle::onAddToWorld stores the heading
  u8 pad_48[0x68 - 0x48];
  sVector4 mRollOffset;                             // taken off the position for the camera's pivot
};

    // Three floats built from a vector's x, y, z.
struct sAirVehiclePoint {
    sAirVehiclePoint(const sVector4& v) : x(v.x), y(v.y), z(v.z) {}
  f32 x;
  f32 y;
  f32 z;
};

class cAirVehicleController : public cVehicleController {
public:
    cAirVehicleController(cMovingUnit* unit);
    ~cAirVehicleController();                                        // (not virtual)
    void createFlight(cAirVehiclePhysicsBase*);
    void placeOnGround();
    void resetState();
    f32 traceGround();
    void traceGroundHeight(f32, f32*);
    void placeAt(cUnit*, sVector3*, f32, int);              // (cAirVehicle::teleport)
    int flyTowards(const sGroundXZ&, f32, f32);
    void update();
    void stateSpinUp();                                     // (state 1)
    void stateSpinDown();                                   // (state 6)
    void stateTakeOff();                                    // (state 2)
    void keepMinimumSpeed();
    void stopForward();
    void keepCruiseHeight();
    void limitClimb();
    void state3();
    void state7();
    void queryAround(int, f32);
    void state5();
    void state8();
    void state4();
    void state10();
    void state9();
    void endState9();
    bool isNearGoal();
    bool canHover();
    int isGroundState();
    f32 climbAbove(sVector4 position);
    void avoidGround();
    int isLevelGround();
    void setInputs(const sVector4*);
    void setTurn(f32);
    void setClimb(f32);
    void setStrafe(f32);
    void setForward(f32);
    void clearInputs(int);
    // overrides of cMovementController's virtuals
    virtual int goToPosition(const sVector4* position, int, int, int, int, f32, f32, f32, f32);
    virtual void turnTowardsPosition(const sVector4* position);           // (empty)
    virtual void stop();
    virtual void updateSteering();                                   // (empty)
    virtual void updateGroundContact();                                   // (empty)
    virtual void applyMovement();
    virtual int hasReachedGoal();
    virtual f32 getSpeed();                                   // (0.0f)
    virtual int recordInBoundsPosition();
    virtual void stopMotion();

  sFlightPhysicsView* mpFlightPhysics;                          // allocates it (constructed with the type data's flight physics)
  u8 mbCrashed;
  u8 pad_255[3];
  sVector3 mWobblePhases;                           // three words copied from kVec3Zero; cAirVehicle::onAddToWorld sets three random angles
  u8 pad_264[4];
  sVector4 mWobbleOffset;                           // gOrigin; cAirVehicle::onAddToWorld adds the body's rows times sin(angle) * 20
  u8 pad_278[0x284 - 0x278];
  u8 mbLandAtGoal;
  u8 pad_285[3];
  int mHeadingDegrees;
  int mFlightState;                                // 3 with a pilot, 8 without; cAirVehicle's compares it with 3 and 2
  sAirVehiclePoint mHoldPoint;                  // gOrigin x, y, z
  f32 mHoldTime;
  f32 mDriftTurnRate;                                // randomFloatBelow(4) - 2
  f32 mSinkRate;                                // 2 + randomFloatBelow(1)
  u8 mbCommandedByLocalPlayer;
  u8 mbTurnSet;
  u8 mbClimbSet;
  u8 mbStrafeSet;
  u8 mbForwardSet;
  u8 pad_2AD[3];
  f32 mApproachSpeed;
  f32 mApproachTime;
  u8 pad_2B8;
  u8 mbGroundAbove;
  u8 pad_2BA[2];
  f32 mMinClimbInput;
} __attribute__((aligned(8)));

#endif
