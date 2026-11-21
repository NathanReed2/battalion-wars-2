// Reflected class. Bases: cVehicle and three more, each with its own vtable:
// cAirVehicleController, cAirVehicleRig and cAirVehicleControls.
#ifndef GAME_CAIRVEHICLE_H
#define GAME_CAIRVEHICLE_H

#include "game/cEffectHandle.h"

#include "game/cVehicle.h"
#include "game/cObjectIdRef.h"
#include "game/sVector4Ret.h"
#include "game/cHandleBase.h"
#include "game/cAirVehicleController.h"
#include "game/cAirVehicleRig.h"
#include "game/cAirVehicleControls.h"
#include "game/sAngleHistory.h"

struct cModelNode;
struct sNodeTagQuery;

struct sVector4;

class cAirVehicleSounds;
class cObjectCreateArgs;
class sAirVehicleBase;
class cUnitBase;
class cUnitSensor;
class cNodeHierarchy;
class cTequilaEffect;
class cSeatBase;
class cUnitCarrierBase;
class cOrder;
struct sVector4Copy;

class cAirVehicle : public cVehicle, public cAirVehicleController, public cAirVehicleRig, public cAirVehicleControls {
public:
    static cReflect* create(const cObjectCreateArgs* args);
    cAirVehicle();
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;
    int explodeInAir();                                             // updateDying's air explosion
    void stopWeaponsAndSound();
    void setNextDodgeTime();                                        // (cAerialDodgeOrder::update calls it)
    virtual ~cAirVehicle();

    // overrides of the virtuals cUnit and its bases declare
    virtual void onLevelLoaded();
    virtual void onLevelStart();
    virtual cUnitPartB4* getCameraData();                                  // the cUnitPartB4 base (null-checked)
    virtual void draw();
    virtual int onUpdate();
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual cUnitSensor* getMoveController();                                 // the cAirVehicleController base (null-checked)
    virtual cUnitSensor* getNavigationController();                                 // the cAirVehicleController base (null-checked)
    virtual cUnitBase* getInfo();
    virtual int getUnitSortKey();
    virtual u32 getTypeFlags();
    virtual u32 getTouchShapeMask();
    virtual int getTargetClassMask();
    virtual f32 getHeading();
    virtual f32 getPitch();
    virtual cNodeHierarchy* getModelResource();
    virtual void reduceHealth(int amount, cUnit* attacker);
    virtual void onDamaged(f32 damage, cReflect* attacker, int type);
    virtual sVector4Ret getBodyCentre();
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual cObjectIdRef unloadSeat(u8, const sVector3*, f32, u8);
    virtual cSeatBase** getSeatData();
    virtual void onKilled(cUnit* unit, int, int);
    virtual void revive(int revive);
    virtual f32 getTurnDamping();
    virtual f32 getForwardSpeed();
    virtual f32 getBackwardSpeed();
    virtual f32 getStrafeSpeed();
    virtual f32 getMaxTurnRate();
    virtual f32 getPatrolSpeed();
    virtual int updateDying();
    virtual void updateDead();
    virtual int getMovementState(int);
    virtual cOrder* createDefaultOrder(int);
    virtual cOrder* createAttackOrder(cReflect* object, int kind, const sVector4* position);
    virtual cOrder* createDodgeOrder(void* arg);
    virtual bool canDodge();
    virtual f32 getSightRange();
    virtual f32 getSightCone();
    virtual int getUnitCategory();
    virtual void teleport(cUnit*, sVector3*, f32, int);
    virtual void onModelSet();
    virtual void onTouchObject(cUnit* other, sVector4* hitSphere);
    virtual void updateFlightPhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement(sVector4* matrix);
    virtual cUnitCarrierBase* getCarrierBase();                     // (mBase)
    virtual void onOccupied();
    virtual void onEmptied();
    virtual void updateSeatWeapons();
    virtual f32 getBrakingLevel();
    virtual f32 getHeadlightLevel();
    virtual f32 getThrottleLevel();
    virtual f32 getSpeedLevel();                                          // (mForwardSpeedRatio)
    virtual f32 getDirtLevel();
    REFLECT_DECLARE(cAirVehicle)

    // new virtuals
    virtual void* getPartB8();                                      // the cMassInterface base (null-checked)
    virtual cAirVehicleController* getAirController();                                // the cAirVehicleController base (null-checked)
    virtual cVehicleController* getVehicleController();                                // the cAirVehicleController base (null-checked)
    virtual cAirVehicleControls* getAirControls();                                // the cAirVehicleControls base (null-checked)
    virtual cTequilaEffect* getTakingDamageEffect();
    virtual cTequilaEffect* getDrowningEffect();
    virtual cTequilaEffect* getTakingHealingEffect();
    virtual s8 getSurface();
    virtual f32 getDefaultHoverHeight();
    virtual cNodeHierarchy* getDeadModel();
    virtual f32 getMass();
    virtual const u32* getDamageTypes(int);
    virtual const f32* getDamageFactors(int);
    virtual f32 getDefaultDamageFactor(int);
    virtual u16 getMaxHealth();
    virtual sVector4Copy* getCamPos();
    virtual sVector4Copy* getCamLookPos();
    virtual sVector4Copy* getCamPos2();
    virtual sVector4Copy* getCamLookPos2();
    virtual sVector4Copy* getCamFocusOffset() const;
    virtual sVector4Copy* getPivotOffset();

  sAirVehicleBase* mBase;                             // registered "mBase": the registered base, reads its lag data
  u8 mbFiresFallingBullets;
  u8 pad_915[3];
  f32 mFireAnimEndTime;                                        // a time on the clock
  cEffectHandle mGroundDust;                          // the landing dust effect
  cTequilaEffect* mpGroundDustEffect;                 // the effect it plays
  cAirVehicleSounds* mpSounds;                             // the air vehicle sound state; plays the landing gear sounds through it
  f32 mCruiseHeight;
  u32 mAirFlags;
  f32 mAimPitch;
  f32 mNextDodgeTime;
  u8 mbRollStartedRecently;
  u8 pad_93D[3];
  sAngleHistory mYawHistory;                           // sets it to 10 samples of mFlightAngles.y
  sVector4 mPlayerAim;                                // the player controller's aim
  u8 mbHoverHeld;
  u8 pad_9D1[3];
  f32 mForwardSpeedRatio;                                        // answers it
  f32 mPrevGroundHeight;
  f32 mRelativeHeight;
  cUnit* mPassenger[10];                              // registered "mPassenger"
};

extern "C" void airVehicleStartRandomRoll(cAirVehicle*);       // rolls it

extern "C" {
void modelInstanceStartAnimationDelayed();  // slot 6 of the base (cAirVehicle), empty
f32 airVehicleUpdateCloudValue(cAirVehicle* vehicle);
f32 airVehicleFindGroundContact(cAirVehicle* vehicle, sVector4* normal, f32* depth, sVector4* point);  // the impact speed (cAirVehicle)
int airVehicleIsBelowMissileLoseLockHeight(cAirVehicle* vehicle);
int airVehicleIsJointShown(cAirVehicle* vehicle, u32 tag);  // defined below
int airVehicleUpdateWreckFall(cAirVehicle* vehicle);
void airVehicleClearFireAnimTimer(cAirVehicle* vehicle);
void airVehicleStartFireAnimTimer(cAirVehicle* vehicle);
void airVehicleStartRandomRollUnchecked(cAirVehicle* vehicle);
void airVehicleUpdateGroundDust(cAirVehicle* vehicle);  // defined later in this file
void airVehicleProbeNodeCorners(cModelNode* __restrict node, cModelNode*, sNodeTagQuery*);
bool airVehicleHasPlayerAimTarget(cAirVehicle* vehicle);  // cAirVehicle
}

#endif
