// The unit a movement controller drives: the virtuals the controllers call past cUnit's own.
#ifndef GAME_CMOVINGUNIT_H
#define GAME_CMOVINGUNIT_H

#include "game/cUnit.h"
#include "game/sVehicleAttachPoints.h"
#include "game/cProbeHit.h"

class cSurfaceVehiclePhysics;
class cTequilaEffect;
class cSurfaceVehiclePhysicsBase;
class cSurfaceVehicleBase;
struct sWeaponSlotMount;

// What cUnit::getNavigationController returns: an object whose getSpeed gives a speed.
class cUnitSensor {
public:
    virtual void goToPosition(); virtual void turnTowardsPosition(); virtual void stop(); virtual void updateSteering(); virtual void updateGroundContact();
    virtual void applyMovement(); virtual void stepTurnRate(); virtual void updateTurning(); virtual int isSwimming(); virtual int isJumping();   // isJumping is tested by cUnit::takeDamage
    virtual void hasReachedFinalGoal(); virtual void hasReachedGoal(); virtual void hasReachedGoalWithSize(); virtual void endOrder(); virtual void resolveContact();
    virtual void onMoveQueryHit();
    virtual int getMinWaterDepth();                                    // keeps the largest of the followers'
    virtual int getMaxWaterDepth();                                    // the smallest
    virtual int getMaxGradient();                                    // the smallest
    virtual f32 getSpeed();

  u8 pad_04[0xA8 - 0x4];
    cProbeHit mGroundHit;             // cUnit::getGroundLightColour takes its colour while it is a hit without flag 0x10; its height scales the light
    u8 pad_D8[0xE8 - 0xD8];
    s32 mGroundObjectId;              // gNoObject: the unit stands on the terrain
    u8 pad_EC[0x228 - 0xEC];
  s32 mGroundGradient;                     // at a level of 0 or below
  s32 mWaterDepth;                     // the level
};

struct sUnitTypeData {
  u8 pad_000[0xA0];
  sVector4 mLagFactor;            // the camera's lag data
  sVector4 mInitialLagFactor;
  f32 mLagInterpolationTime;
  u8 pad_0C4[0x380 - 0xC4];
  f32 mBrakingAccln;                    // > 0: the turn rate is the local z velocity over twice this
  f32 mMaxSlope;                    // mProbe.mAim.y up to this (+ 0.05) gives a new heading
  f32 mForwardSpeed;                    // times the animation block's elapsed time; the longest step without the physics engine
  u8 pad_38C[0x398 - 0x38C];
  f32 mSwimSpeed;                    // the same with it
  u8 pad_39C[0x3C8 - 0x39C];
  f32 mMaxTurnRate;                    // the turn per second
    f32 mTurnAccln;
};

class cMovingUnit : public cUnit {
public:
    virtual void writeCharacterProperties();
    virtual void getMassInterface();
    virtual void getMovementSensor();
    virtual void getSteeringSensor();
    virtual sUnitTypeData* getTypeData() const;   // the unit's type data
    virtual void getCharacterDeadModel();
    virtual void onAnimationKey();
    virtual void getCharacterMass();
    virtual f32 getCollisionSphereRadius();                     // added to a contact's radius
    virtual f32 getCollisionSphereOffsetY();                     // added to the height of the model's sphere
    virtual void getCharacterDamageTypes();
    virtual void getCharacterDamageFactors();
    virtual void getCharacterDefaultDamageFactor();
    virtual void getCharacterMaxHealth();
    virtual void applyDrownTint();
    virtual f32 getMaxTimeInWater();   // multiplies getSwimSpeed with it
    virtual void getCharacterTakingDamageEffect();
    virtual cTequilaEffect* getTakingDamageInCoverEffect();   // the effect starts when its flag argument is set
    virtual void getCharacterDrowningEffect();
    virtual void getCharacterTakingHealingEffect();
    virtual void getCharacterSurface();
    virtual void getBlockedImpactSurfaceType();
    virtual f32 getSwimSpeed();
    virtual void getSwimBackSpeed();
    virtual void getHeadPosition();
    virtual void getCharacterCamPos();
    virtual void getCharacterCamLookPos();
    virtual void getCharacterCamPos2();
    virtual void getCharacterCamLookPos2();
    virtual void getCharacterCamFocusOffset();
    virtual void getCharacterPivotOffset();
    virtual void getMeleeCamPos();
    virtual void getMeleeCamLookPos();
    virtual void getMeleePivotOffset();
    virtual void showSeatJoints();
    virtual void showAllJoints();
    virtual void drawAttachedModels();
    virtual void getCarrierBase();
    virtual void initSeats();
    virtual void getCount();
    virtual void getSeatCount();
    virtual void getPassengerCount();
    virtual void hasPassengers();
    virtual void isManned();
    virtual void hasNoPassengers();
    virtual void isEmpty();
    virtual void isFull();
    virtual sWeaponSlotMount* getSeat(int);   // a seat by index
    virtual void isDriverSeatOccupied();
    virtual void hasOccupiedGunSeat();
    virtual int hasDriver();   // the air controller's state 9 ends when it answers
    virtual void isSeatTaken();
    virtual void getRandomExitSeat();
    virtual void putInSeat();
    virtual void removeUnitFromSeat();
    virtual void findFreeSeat();
    virtual void isSeatFree();
    virtual void findFreeSeatForVehicle();
    virtual void findOccupiedSeat();
    virtual void getVehicleSeatCount();
    virtual void getSeatUnitId();
    virtual void getSeatUnit();
    virtual void findVehicleSeat();
    virtual void chooseSeatForUnit();
    virtual void onOccupied();
    virtual void onEmptied();
    virtual void getBoardingSeat();
    virtual void refreshSeats();
    virtual void updateSeatWeapons();
    virtual void moveDriverToFreeSeat();
    virtual void onSeatTaken();
    virtual void onSeatVacated();
    virtual void seatPassengers();
    virtual void getSeatMatrix();
    virtual void getSeatBase();
    virtual void unloadPassengers();
    virtual void isCatchingFire();
    virtual void releaseUnseatedPlayer();
    virtual void writeVehicleProperties();
    virtual void getBrakingLevel();
    virtual void getHeadlightLevel();
    virtual void getThrottleLevel();
    virtual void getSpeedLevel();
    virtual void getDirtLevel();
    virtual void rigTableOffset();
    virtual void rigTypeInfo();
    virtual void rigAnimateJoints();
    virtual void rigInit();
    virtual void writeSurfaceVehicleProperties();
    virtual void asMassInterface();
    virtual void getSurfaceController();
    virtual void getMovementController();
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase() const;   // the type data
    virtual cSurfaceVehiclePhysicsBase* getCurrentPhysicsBase();   // the movement parameters
    virtual void getVehicleDeadModel();
    virtual cSurfaceVehiclePhysics* getPhysicsController();   // the physics controller
    virtual cSurfaceVehiclePhysics* getMovementPhysics();   // reads the movement parameters through it
    cSurfaceVehiclePhysics* physics() { return getPhysicsController(); }
    virtual void getVehicleTakingDamageEffect();
    virtual void getVehicleDrowningEffect();
    virtual void getVehicleTakingHealingEffect();
    virtual void getVehicleSurface();
    virtual void getVehicleMass();
    virtual f32 getDraft();             // the height keeps the ground contact above/below (added to and taken off the ground height)
    virtual void drawTreads();
    virtual void getVehicleDamageTypes();
    virtual void getVehicleDamageFactors();
    virtual void getVehicleDefaultDamageFactor();
    virtual void getVehicleMaxHealth();
    virtual void updatePlacement();
    virtual void getVehicleCamPos();
    virtual void getVehicleCamLookPos();
    virtual void getVehicleCamPos2();
    virtual void getVehicleCamLookPos2();
    virtual void getVehicleCamFocusOffset();
    virtual void getVehiclePivotOffset();
    virtual void handleContact();
    virtual void drawJoints();
    virtual void writeGroundVehicleProperties();

  u8 pad_3F4[0x5D0 - 0x3F4];
  sVehicleAttachPoints* mpAttachPoints;              // nonzero: surfaceVehicleUpdateWheelNodes is called when the unit starts to move
  u8 pad_5D4[0x5F4 - 0x5D4];
  u32 mFlags5F4;                  // set while the controller keeps the unit on the ground
  u8 pad_5F8[0x628 - 0x5F8];
  cSurfaceVehicleBase* mpTypeData;    // = cSurfaceVehicle::mpTypeData: its own copy of the type data
  f32 mMass;
  f32 mThrottle;                    // the throttle the controller asks for
    sVehicleAttachPoints* getAttachPoints();
    void setThrottle(f32 value);
    void setLastFreePosition(const sVector4* value);
    sVector4* getAcceleration();

};


#endif
