#ifndef GAME_CSURFACEVEHICLE_H
#define GAME_CSURFACEVEHICLE_H

#include "game/cTypeList.h"
#include "game/cVehicle.h"
#include "game/cSurfaceVehicleRig.h"
#include "game/sVehicleAttachPoints.h"

struct cModelNode;
class cUnitCarrier;
struct sNodeTagQuery;

class cSurfaceVehicleBase;
struct sVector4Copy;
struct sVector4Ret;
class cAnimatedModel;
class cSurfaceVehicleSounds;
class cSurfaceVehiclePhysics;
class cSurfaceVehicleController;
class cMovementController;
class cPhysicsObject;
class cSurfaceVehiclePhysicsBase;
class cTequilaEffect;
class cNodeHierarchy;
class cControlTransferMessage;
class cUnitCarrierBase;
class cWorldObject;

class cSurfaceVehicle : public cVehicle, public cSurfaceVehicleRig {
public:
    cSurfaceVehicle();
    static int getPool();
    static void endCreate();
    int updateVehicle();                         // the frame update; 0 while the unit is held, 1 otherwise
    // the levels the vehicle's rig reads
    virtual f32 getBrakingLevel(); virtual f32 getHeadlightLevel(); virtual f32 getThrottleLevel(); virtual f32 getSpeedLevel();
    virtual f32 getDirtLevel();
    // overrides of cUnit's pure virtuals
    virtual cUnitBase* getInfo();
    virtual void onTouchObject(cUnit* other, sVector4* hitSphere);
    virtual void setPolynodeDisplayListCommand(int lines);
    // overrides of cObject / cWorldObject / cUnit virtuals
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual void applyBlast(cReflect* source, f32 strength, sVector4* blast);   // the blast to the physics controller
    virtual void* getClassId();                                       // the vehicle's message list
    REFLECT_DECLARE(cSurfaceVehicle)
    REFLECT_DECLARE_SUPER(cSurfaceVehicle)
    static cTypeList sBaseTypes;
    // The overrides with inline bodies (cAmphibVehicleImpl.h).
    virtual int getUnitSortKey();
    virtual cUnitPartB4* getCameraData();                                    // the camera data base
    virtual cMassInterface* asMassInterface();             // the mass base
    virtual void* getVelocityInterface();                                           // the velocity base
    virtual ~cSurfaceVehicle();
    virtual cSurfaceVehicleController* getSurfaceController() = 0;         // the movement controller
    virtual cMovementController* getMovementController() = 0;         // a movement controller
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase() const;      // the registered base
    virtual cSurfaceVehiclePhysicsBase* getCurrentPhysicsBase();   // the movement parameters
    virtual f32 getHeading();
    virtual f32 getPitch();
    virtual f32 getFollowDistance();
    virtual cNodeHierarchy* getModelResource();
    virtual void receiveImpulse(const sVector4* point, f32 strength, const sVector4* impulse);
    virtual void applyRamForce(cUnit* other, const sVector4* position, f32 strength, sVector4* impulse);
    virtual u32 getTypeFlags();
    virtual f32 getCollisionDamage();                                            // the base's collision damage
    virtual f32 getRetargetTime(); virtual f32 getSightRange(); virtual f32 getSightCone();
    virtual cSeatBase** getSeatData();
    virtual int getPickupType();
    virtual void avoidApproachingUnit(cUnit* other);                               // empty
    virtual int getUnitCategory();
    virtual void setScriptedFlag(int set);
    virtual f32 getTurnDamping(); virtual f32 getForwardSpeed(); virtual f32 getBackwardSpeed();
    virtual f32 getStrafeSpeed(); virtual f32 getMaxTurnRate(); virtual f32 getPatrolSpeed();
    virtual cNodeHierarchy* getDeadModel();      // overrides sProbeMaterial::getDeadModel
    virtual cSurfaceVehiclePhysics* getPhysicsController() = 0;         // the physics controller
    virtual cSurfaceVehiclePhysics* getSurfacePhysics() = 0;

    // overrides of cReflect / cUnit virtuals
    virtual void onPropertyChanged(const cFxString&, int);   // "Mat" puts the unit on the ground again
    virtual void onLevelLoaded();                                   // the vehicle's start-up (cAmphibVehicle and cGroundVehicle call it first)
    virtual void onLevelStart();
    virtual void onPlayerLeaving();                                  // empty
    virtual void onPlayerEntered();                                  // empty
    virtual cOrder* createDefaultOrder(int);                      // the order the unit starts with
    virtual void onModelSet();                                  // fills the attachment records from the model's wheel and interpolator nodes
    virtual u32 getTouchShapeMask();                                   // the base's mask
    virtual cObjectIdRef unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send);
    virtual void onKilled(cUnit* unit, int, int);
    virtual void revive(int);                               // the unit comes back with a fresh model
    virtual int updateDying();                                   // the wreck's per-frame update; 1 when it is finished
    virtual void updateDead();                                  // fades the wreck out
    virtual int onUpdate();                                    // tail-calls updateVehicle
    virtual void onDamaged(f32 damage, cReflect* attacker, int type);
    virtual void updateController();
    virtual void onAddToWorld();                                  // ends in cUnitCarrier::onAddToWorld
    virtual void onRemoveFromWorld();                                  // ends in cUnitCarrier::onRemoveFromWorld
    virtual void getSpawnPlacement(sVector4* matrix);                  // the matrix's position y is the ground height
    virtual void postPhysicsUpdate();
    virtual void drawCarried(int, f32);
    virtual void draw();
    virtual void reduceHealth(int amount, cUnit* attacker);
    virtual void teleport(cUnit*, sVector3* position, f32 angle, int order);
    virtual sVector4Ret getBodyCentre();
    virtual const sVector4* getVelocity();
    virtual void exitCarrier(cUnit*, u8, const sVector3*, f32);
    virtual int getMovementState(int);                       // returns 4
    virtual int boardCarrier(cUnit*, int);                        // the unit is put into the carrier's seat
    virtual void onSeatTaken(sSeat*);
    virtual void onSeatVacated(sSeat* seat);
    virtual bool isMovingInFormation();                                  // the movement controller is in state 3
    virtual bool isWithinPickupRange(cWorldObject* other);
    virtual cUnitCarrierBase* getCarrierBase();              // the registered base
    bool onControlTransferMessage(cControlTransferMessage* msg);                   // the handler of the vehicle's message list (gSurfaceVehicleMsgClassId)

    // the vehicle's own virtuals; cAmphibVehicle and cGroundVehicle use them
    virtual cTequilaEffect* getTakingDamageEffect();            // the type data's mTakingDamageEffect
    virtual cTequilaEffect* getDrowningEffect();                 // mDrowningEffect
    virtual cTequilaEffect* getTakingHealingEffect();            // mTakingHealingEffect
    virtual s8 getSurface();                                    // mSurfaceType as a byte
    virtual f32 getMass();                                   // mMass, the mass bounceOff uses (set from the type data)
    virtual f32 getDraft(); virtual void drawTreads();
    virtual const u32* getDamageTypes(int);
    virtual const f32* getDamageFactors(int);
    virtual f32 getDefaultDamageFactor(int);
    virtual u16 getMaxHealth();                              // the type data's maximum health
    virtual void updatePlacement();                                  // the unit's pose follows its carrier
    virtual sVector4Copy* getCamPos();
    virtual sVector4Copy* getCamLookPos();
    virtual sVector4Copy* getCamPos2();
    virtual sVector4Copy* getCamLookPos2();
    virtual sVector4Copy* getCamFocusOffset() const;
    virtual sVector4Copy* getPivotOffset();
    virtual void handleContact(cPhysicsObject*, sVector4*); /* the other unit, the shape's sphere member */ virtual void drawJoints();

    // the cSurfaceVehicleRig base
  f32 mWreckTimer;                       // updateDying: the wreck's timer (counted down by a frame each update)
    f32 mLastHazardDamageTime;                       // the constructor loads gGameTime
  sVehicleAttachPoints* mpAttachPoints;                 // the attachment records of the wheels (allocated on first use)
  cAnimatedModel* mpLeftTreadModel;           // surfaceVehicleUpdateDrawState sets bit 1 of its visible flags from modelUpdateBelowHeightFlag's result
  cAnimatedModel* mpRightTreadModel;
    f32 mMotionLevel;                       // onLevelLoaded clears it; surfaceVehicleUpdateMotionLevels moves it by 0.3 per frame between 0.01 and 1
  f32 mSpeedFraction;                       // the speed as a fraction of the controller's attackSpeed (getSpeedLevel)
  f32 mDirtLevel;                       // getDirtLevel
  f32 mMotionTimer;                       // surfaceVehicleUpdateMotionLevels's timer
    f32 mPowerLevel;                       // its result (getHeadlightLevel)
  f32 mLastImpactTime;                       // surfaceVehicleResetPhysicsState clears it
  u32 mFlags5F4;                     // onKilled / updateDying: 0x02000000 tested, 0x04000000 set, 0x08000000 tumbled, 0x10000000 timer, 0x20000000
  f32 mEvasionCooldown;                       // set to 1 + random 0.5 after an evasive turn, which needs it <= 0.3
    cUnit* mPassenger[10];             // onLevelLoaded gives the seat list this array and the base's seat data (cUnitCarrier's ten seats)
  cSurfaceVehicleSounds* mpSound;             // cGroundVehicle::onLevelLoaded creates it when the base has a sound base
  cSurfaceVehicleBase* mpTypeData;      // onLevelLoaded of cAmphibVehicle and cGroundVehicle copy their registered base into it
  f32 mMass;                       // the controller's
  f32 mThrottle;                       // surfaceVehicleResetPhysicsState clears it
  f32 mSteerInput;
  f32 mBarrelAimAngle;
  u8 mbBurstActive;                        // the constructor clears it; updateVehicle tests it with mpPlayer
  u8 pad_63D[3];
  f32 mBurstTime;                       // the constructor loads -3.0
  s32 mPhysEngine;                       // cGroundVehicle::onLevelLoaded sets it
  f32 mPositionBlend;
  f32 mBlendFromY;                       // the y the position is blended back from while mPositionBlend counts down
};

extern "C" {
void surfaceVehicleKeepPlayerBurst(cSurfaceVehicle* unit);  // defined later in this file
void modelNodeCollectSprite(cModelNode* node, cModelNode* parent, sNodeTagQuery* out);
void physicsObjectSendNearMessage(cPhysicsObject* unit, cPhysicsObject* target);
void surfaceVehicleCreateTreadModels(cSurfaceVehicle* unit);  // defined later in this file
void surfaceVehicleDraw(cSurfaceVehicle* unit, cUnitCarrier* carrier);
void surfaceVehiclePoseWheelNodes(cSurfaceVehicle* unit);  // defined later in this file
void surfaceVehicleResetPhysicsState(cSurfaceVehicle* unit);
void surfaceVehicleStopWeaponsAndSound(cSurfaceVehicle* unit);  // defined later in this file
void surfaceVehicleUpdateDrawState(cSurfaceVehicle* unit);  // defined later in this file
void surfaceVehicleUpdateMotionLevels(cSurfaceVehicle* unit);
void surfaceVehicleUpdateTreadUvOffsets(cSurfaceVehicle* unit);  // defined later in this file
}

#endif
