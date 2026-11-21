// A unit as the order and event code sees it: a cReflect-derived object and the unit's virtual table.
#ifndef GAME_NET_CORDERUNIT_H
#define GAME_NET_CORDERUNIT_H

#include "game/cReflect.h"
#include "game/cDestroyableMaterial.h"
#include "game/cTimedUnitList.h"
#include "game/cFollowLink.h"
#include "game/sVector4.h"
#include "game/cObjectIdRef.h"
#include "game/eArmy.h"

class cOrderUnit;
class cUnitBrain;
class cTroopAnimationStateMachine;
class cPlayerController;
class cMovementController;
class cAttachedWeapon;
class cSprite;
class cAnimatedModel;
struct cModelNode;
class cUnitBase;
class cSeatBase;
class cEffectDef;
class cOrder;
class cCharacterMovementController;
class cSurfaceVehiclePhysics;
class cUnitNetSender;
class cHealthInterface;
class cSeatList;
class cMatrix4x4;
struct sSeatArray;
struct sSurfaceDriveState;
class cSurfaceVehicleBase;
struct sAirMovementControl;
struct sMatrix;
struct sUnitProfile;
class cSeatList;

class cOrderUnit : public cReflect {
public:
    eArmy getArmy() const { return (eArmy)mArmy; }
    u8 getUnitNumber() { return mUnitNumber; }
    cDestroyableMaterial& part88() { return *reinterpret_cast<cDestroyableMaterial*>(reinterpret_cast<u8*>(this) + 0x88); }   // the cDestroyableMaterial base (abstract: no member)
    virtual void writeEntityProperties();
    virtual void onLevelLoaded();
    virtual void onLevelStart();
    virtual void writeObjectProperties();
    virtual cHealthInterface* getMaterial();
    virtual void getDamageSource();
    virtual void getProbeBody();
    virtual cOrderUnit* getBody();
    virtual void getMassComponent();
    virtual void getPhysicsComponent();
    virtual void getRenderable();
    virtual void getRenderableInterface();
    virtual void getHitTestInterface();
    virtual void getCameraData();
    virtual void getVelocityInterface();
    virtual void isTankCrushable();
    virtual void decaysWhenDead();
    virtual void isCrushableBy();
    virtual void isRadarFlashing();
    virtual void hitTestTableOffset();
    virtual void hitTestTypeInfo();
    virtual void hitTestGetInterface();
    virtual void hitTestTouchesSphere();
    virtual void hitTestHitsSegment();
    virtual void hitTestReachesCylinder();
    virtual void hitTestQuery();
    virtual void renderableTableOffset();
    virtual void renderableTypeInfo();
    virtual void renderableDraw();
    virtual void renderableSetModel();
    virtual void renderableGetDrawKey();
    virtual void renderableGetReachModel();
    virtual void renderableGetModel();
    virtual void renderableGetId();
    virtual void renderableUsesSpecialRender();
    virtual void renderableDrawsReflection();
    virtual void updatableTableOffset();
    virtual void updatableTypeInfo();
    virtual void updatableOnUpdate();
    virtual void updatableLateUpdate();
    virtual void updatableGetUpdateKey();
    virtual void msgQueueTableOffset();
    virtual void msgQueueTypeInfo();
    virtual void msgQueueDestroy();
    virtual void msgQueueGetClassId();
    virtual void msgQueueGetOwner();
    virtual void writeWorldObjectProperties();
    virtual void getId();
    virtual void getRenderableBase();
    virtual cAnimatedModel* getReachModel() const;                         // cWorldObject::getCollisionModel: a model
    virtual cAnimatedModel* getModel();                         // cWorldObject::getModel
    virtual void setModel();
    virtual void draw();
    virtual void setPolynodeDisplayListCommand();
    virtual void onUpdate();
    virtual void getDrawKey();
    virtual void getUpdateKey();
    virtual void clearVisibilityFlags();
    virtual void isVisibilityFlagSet();
    virtual u8 getLifeState();
    virtual void getModelRadius();
    virtual void getLodLevel();
    virtual void getDistanceToId();
    virtual void getDistanceToObject();
    virtual void getDistanceToPoint();
    virtual void getDistanceToPoint3();
    virtual void getDistanceXZToPoint();
    virtual void getDistanceXZToPoint2D();
    virtual void getDistanceSqToId();
    virtual void getDistanceSqToObject();
    virtual void getDistanceSqToPoint();
    virtual void getDistanceSqToPoint3();
    virtual void getDistanceSqXZToPoint();
    virtual void getDistanceSqXZToPoint2D();
    virtual void alignToGround();
    virtual void onWorldEvent();
    virtual void applyExplosionLight();
    virtual int isLineClearTo(const sVector4*, u32);   // (position, collision groups mask): a ray from the unit to the position through the groups
    virtual void getRayHitHeight();
    virtual void setPlacement();
    virtual int getModelCentre(sVector4*);                       // (out): writes a vector of the object its slot 25 returns
    virtual int getAimPoint(sVector4* position, cAttachedWeapon* weapon, int);
    virtual f32 getBoundingRadius();
    virtual void reachesCylinder();
    virtual void touchesSphere();
    virtual void hitsSegment();
    virtual void vanish();
    virtual void saveCheckpoint();
    virtual void restoreCheckpoint();
    virtual void getGroundLightColour();
    virtual void blocksPathfinding();
    virtual void refreshWorldObject();
    virtual void drawsReflection();
    virtual void writeScriptableProperties();
    virtual void materialTableOffset();
    virtual void materialTypeInfo();
    virtual void materialGetMaterial();
    virtual void materialGetHealthPercent();
    virtual void materialSetHealthPercent();
    virtual void materialGetMaxHealth();
    virtual void materialGetHealth();
    virtual void materialAddHealth();
    virtual void materialSetFullHealth();
    virtual void materialIsOnFire();
    virtual void materialGetDamageTypes();
    virtual void materialGetDamageFactors();
    virtual void materialGetDefaultDamageFactor();
    virtual void materialTakeDamage();
    virtual void materialScaleDamage();
    virtual void materialGetFlags();
    virtual void materialSetFlags();
    virtual void materialClearFlags();
    virtual void materialGetDeadModel();
    virtual void materialSetFirstFlag();
    virtual void materialSetNetFlag();
    virtual void materialHasNetFlag();
    virtual void materialHasSecondFlag();
    virtual void materialSetDamagedFlag();
    virtual void materialTakeDamagedFlag();
    virtual void materialSetThirdFlag();
    virtual void materialHasThirdFlag();
    virtual void materialSetFourthFlag();
    virtual void materialHasFourthFlag();
    virtual void materialGetSurface();
    virtual void materialGetHealthFraction();
    virtual void materialGetDamageFraction();
    virtual void materialGetNumLeftBehindCollisionNodes();
    virtual void materialGetDamageTypeFactor();
    virtual void materialUpdateEffects();
    virtual void materialAttachTaggedEffects();
    virtual void materialRefreshEffects();
    virtual void materialGetTakingDamageEffect();
    virtual void materialGetDrowningEffect();
    virtual void materialGetTakingHealingEffect();
    virtual void velocityTableOffset();
    virtual void velocityTypeInfo();
    virtual void velocityGetVelocity();
    virtual void cameraTableOffset();
    virtual void cameraTypeInfo();
    virtual void cameraGetCamPos();
    virtual void cameraGetCamLookPos();
    virtual void cameraGetCamPos2();
    virtual void cameraGetCamLookPos2();
    virtual void cameraGetFocusOffset();
    virtual void cameraGetPivotOffset();
    virtual void massTableOffset();
    virtual void massTypeInfo();
    virtual void massGetMass();
    virtual void writeUnitProperties();
    virtual cCharacterMovementController* getMoveController();              // the unit's controller
    virtual cMovementController* getUnitSensor() const;
    virtual cSeatList* getSeats();                 // the unit's seats (cUnit::getSeats)
    virtual void getVehicleSeats();
    virtual cTroopAnimationStateMachine* getAnimationStateMachine();
    virtual void getAnimationVariant();
    virtual cUnitBase* getInfo() const;                              // cUnit::getInfo
    virtual void getSortKey();
    virtual void actionAllowsMovement();
    virtual void actionAllowsFiring();
    virtual f32 getFollowDistance();
    virtual void getExtraRadius();
    virtual void applyBlast();
    virtual void receiveImpulse();
    virtual void applyRamForce();
    virtual void avoidApproachingUnit();
    virtual u32 getTypeFlags();                                     // cUnit::getTypeFlags
    virtual void getTouchShapeMask();
    virtual const sVector4* getVelocity();
    virtual void getUnitIcon();
    virtual int getGroupType();                                     // 0x19 is tested by cOccupySeatOrder::getMarkerState
    virtual const char* getGroupTypeName();                // a name for the log
    virtual void getGroupClass();
    virtual void getGroupClassName();
    virtual int getTargetClassMask();
    virtual void getTargetGroupType();
    virtual void adjustArmyColour();
    virtual void isOutOfAir();
    virtual void getAir();
    virtual void getDrownFraction();
    virtual void getHeading();
    virtual void getPitch();
    virtual int canWeaponHitTarget(cAttachedWeapon* weapon, cOrderUnit* target, const sMatrix* muzzle, int useMuzzle);
    virtual void drawCarried();
    virtual void adjustPlacement();
    virtual void getInvisibilityAlpha();
    virtual void getShadowQuad();
    virtual void getHelmetModel();
    virtual void getModelResource();
    virtual void queueVoice(int value);
    virtual void isRadioLineActive();
    virtual void takeDamage();
    virtual void reduceHealth();
    virtual void onDamaged();
    virtual void getDamageTypeFactor();
    virtual void isFriendlyProjectile();
    virtual void getCollisionDamage();
    virtual void incrementWeaponCounter();
    virtual void getNumLeftBehindCollisionNodes();
    virtual void getBodyCentre();
    virtual void getPrimaryWeapon();
    virtual int getAlertState();
    virtual cOrderUnit* findResponsibleUnit(cReflect*);
    virtual void turnWeaponToTarget();
    virtual void adjustAimPoint(sVector4* aim);                      // moves the point
    virtual void onLateUpdate();
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual cObjectIdRef unloadSeat(u8 seat, const sVector4* position, f32 scale, u8 flag);   // returns a one-word class
    virtual void exitCarrier();
    virtual sSeatArray* getSeatData();                // the object whose first word points to a record with flags
    virtual void updateController();
    virtual void hasCrushableShape();
    virtual void isTransferable();
    virtual void setState();
    virtual void onKilled(cReflect*, u8, int);                  // cUnit::onKilled; SpawnUnitInCarrier passes 0, 0, 0
    virtual void revive(int);
    virtual void setBehaviourFlag();
    virtual void getTurnDamping();
    virtual f32 getForwardSpeed();                        // scales the forward input
    virtual void getBackwardSpeed();
    virtual f32 getStrafeSpeed();                        // scales the sideways input
    virtual f32 getMaxTurnRate();                        // read by cFollowWaypointOrder
    virtual f32 getPatrolSpeed();                        // a height, read by cFollowWaypointOrder
    virtual f32 getGroupSpeed();
    virtual int getPathFindingMaxGradient();                                     // the first of the three ints cPathWorldQuery is built with
    virtual int getPathFindingMinWaterDepth();
    virtual int getPathFindingMaxWaterDepth();
    virtual int updateDying();
    virtual void updateDead();
    virtual void isWithinPickupRange();
    virtual void getPickupType();
    virtual void getMovementState();
    virtual int getActionState();                                     // cUnit::getActionState; cFollowLeaderOrder::getOrderType returns it
    virtual void getPrimaryActionState();
    virtual cOrder* createDefaultOrder(int);                        // creates the order object
    virtual void createIdleOrder();
    virtual cOrder* createAttackOrder(cOrderUnit*, int, int);       // an order for the object (kind, flag)
    virtual cOrder* createDodgeOrder(void* target);              // cUnit::createDodgeOrder: an order for the target; 0 for none
    virtual bool canDodge(void* target);                       // cUnit::canDodge: whether it takes the target
    virtual void scanForUnits();
    virtual f32 getStaggerDelay();
    virtual f32 getRetargetTime();
    virtual f32 getSightRange();
    virtual void getDetectionRange();
    virtual void getSightCone();
    virtual void getHearingRange();
    virtual void getFacing();
    virtual void hasSpecialAbility();
    virtual void canUseSpecialAbility();
    virtual int useSpecialAbility();
    virtual void getUnitCategory();
    virtual void takeAboard();
    virtual int boardCarrier(cReflect*, int);          // puts the unit (1st) into the carrier; the seat -1 takes any
    virtual int getEffectiveArmy();
    virtual void teleport(cOrderUnit* unit, const sVector4* position, int flag, f32 heading);   // places the unit at the position
    virtual int findFreePlace(const sVector4* position, int a, int b, f32 radius);              // asks whether the unit fits there
    virtual void isHoldingPosition();
    virtual int canOverrideSeatLock();
    virtual void becomeRemote();
    virtual void becomeLocal();
    virtual void clearRemote();
    virtual void isVacant();
    virtual cSprite* getSprite();
    virtual int goInvisible();
    virtual int goVisible();
    virtual cOrderUnit* getUnitHolder();
    virtual void clearOrderPoint();
    virtual int setOrderPointObject(cOrderUnit* target);
    virtual int setOrderPointPosition(const sVector4* position);
    virtual void usesSpecialRender();
    virtual void sprintModelName();
    virtual void sprintInfo();
    virtual void onModelSet();
    virtual void refreshModelPlacement(int);
    virtual void onTouchObject();
    virtual void setLightColour(u8*, f32, f32);        // the ground light
    virtual void updatePhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement();
    virtual void getOwner();
    virtual void getClassId();
    virtual void writeCharacterProperties();
    virtual void getMassInterface();
    virtual cCharacterMovementController* getCharacterMovementController();              // a character's movement controller
    virtual cCharacterMovementController* getCharacterMover();              // the movement controller as well
    virtual sUnitProfile* getTypeData();              // the unit's profile
    virtual void getDeadModel();
    virtual void onAnimationKey(u32 key);               // animClipKeyCallback passes an animation key's value
    virtual f32 getMass();
    virtual void getCollisionSphereRadius();
    virtual void getCollisionSphereOffsetY();
    virtual void getDamageTypes();
    virtual void getDamageFactors();
    virtual void getDefaultDamageFactor();
    virtual void getMaxHealth();
    virtual void applyDrownTint();
    virtual void getMaxTimeInWater();
    virtual void getTakingDamageEffect();
    virtual void getTakingDamageInCoverEffect();
    virtual void getDrowningEffect();
    virtual void getTakingHealingEffect();
    virtual void getSurface();
    virtual void getBlockedImpactSurfaceType();
    virtual void getSwimSpeed();
    virtual void getSwimBackSpeed();
    virtual sVector4 getHeadPosition();                   // returns a position
    virtual void getCamPos();
    virtual void getCamLookPos();
    virtual void getCamPos2();
    virtual void getCamLookPos2();
    virtual void getCamFocusOffset();
    virtual void getPivotOffset();
    virtual void getMeleeCamPos();
    virtual void getMeleeCamLookPos();
    virtual void getMeleePivotOffset();
    virtual cModelNode* showSeatJoints(cOrderUnit* target);            // the model node a character holds for the target
    virtual void showAllJoints();
    virtual void drawAttachedModels();
    virtual void getCarrierBase();
    virtual void initSeats();
    virtual bool getCount();
    virtual bool getSeatCount();
    virtual bool getPassengerCount();
    virtual void hasPassengers();
    virtual bool isManned();
    virtual void hasNoPassengers();
    virtual bool isEmpty();
    virtual bool isFull();
    virtual cOrderUnit* getSeat(int index);
    virtual void isDriverSeatOccupied();
    virtual void hasOccupiedGunSeat();
    virtual void hasDriver();
    virtual void isSeatTaken();
    virtual void getRandomExitSeat();
    virtual void putInSeat();
    virtual void removeUnitFromSeat();
    virtual int findFreeSeat();                        // a seat index
    virtual int isSeatFree(int);                     // nonzero when the seat is free
    virtual void findFreeSeatForVehicle();
    virtual int findOccupiedSeat(int);
    virtual void getVehicleSeatCount();
    virtual void getSeatUnitId();
    virtual void getSeatUnit();
    virtual void findVehicleSeat();
    virtual int chooseSeatForUnit(cOrderUnit* unit, int flag);
    virtual void onFilled();
    virtual void onEmptied();
    virtual void getBoardingSeat();
    virtual void restoreSeats();
    virtual void updateSeatWeapons();
    virtual void moveDriverToFreeSeat();
    virtual void onSeatTaken();
    virtual void onSeatVacated();
    virtual void seatPassengers();
    virtual bool getSeatMatrix(int, cMatrix4x4*);                    // the matrix of seat i, false when it has none
    virtual cSeatBase* getSeatBase(u8);               // the type of seat i (characterPlaySeatAnimation reads its DisplayType)
    virtual void unloadPassengers(u8, u8);
    virtual void isCatchingFire();
    virtual void releasePlayerControl();
    virtual void writeVehicleProperties();
    virtual void getBrakingLevel();
    virtual void getHeadlightLevel();
    virtual void getThrottleLevel();
    virtual void getSpeedLevel();
    virtual void getDirtLevel();
    virtual void rigTableOffset();
    virtual void rigTypeInfo();
    virtual void rigAnimateJoints();
    virtual void initRig();
    virtual void writeSurfaceVehicleProperties();
    virtual void getMassBase();
    virtual sSurfaceDriveState* getSurfaceController();
    virtual void getMovementController();
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase();           // a surface vehicle's registered base
    virtual void getCurrentPhysicsBase();
    virtual void getVehicleDeadModel();
    virtual cSurfaceVehiclePhysics* getPhysicsController();
    virtual void getActivePhysics();
    virtual void getVehicleTakingDamageEffect();
    virtual void getVehicleDrowningEffect();
    virtual void getVehicleTakingHealingEffect();
    virtual void getVehicleSurface();
    virtual cOrderUnit* getControlTarget();                     // cBuildingImp::getAimTargetUnit: what the building hands over
    virtual void getDraft();
    virtual cOrderUnit* getCapturePointBase();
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
    virtual sSurfaceDriveState* getTerrainController();
    virtual void getTerrainMovementController();
    virtual void getAirBarAlpha();
    virtual void animateHullJoints();
    virtual void updateWaterEffects();
    virtual void attachWaterTaggedEffects();
    virtual void refreshWaterEffects();
    virtual void initFlightLimits();
    virtual void writeAirVehicleProperties();
    virtual void getFlightData();
    virtual sAirMovementControl* getAirController();
  u32 mFlags14;                                  // cObject::mFlags: cDeathOrder tests 0x100000 and sets 4
  s32 mSeatWeapon;                                    // tested by cFollowObjectOrder
  u8 pad_01C[0xC];
  u8 mMessages[4];                             // the message queue (cMsgQueue): msgQueueDispatch's first argument
  u8 pad_02C[4];
  sVector4 mRight;                               // cWorldObject's mRight: the placement matrix (mRight, mUp, mForward, mPosition) goes to the world with the model (worldPlaceModel, cUnoccupiedAirVehicleOrder)
  sVector4 mUp;
  sVector4 mForward;                             // cWorldObject's mForward
  sVector4 mPosition;                            // cWorldObject's mPosition; y raised to objectProbeGroundHeight's value
  u8 pad_070[0xC];
  cAnimatedModel* mpModel;
  u8 pad_080[8];
  void* pad_088;                                // the cDestroyableMaterial base (part88(); cUnit's base)
  u8 pad_08C[4];
  cOrderUnit* mpCapturePoint;
  u8 pad_094[0xC];
  f32 mAreaRadius;                                    // read from what a capture point's getUnitHolder returns
  u8 pad_0A4[0x18];
    u8 mRemote;                                    // cUnit::mRemote: another machine has authority over the unit
    u8 pad_0BD[0x6B];
  u8 mUpdateLod;                                   // below 2 allows the effect
  u8 pad_129[7];
  s32 mpExitedCarrier;
  u8 pad_134[8];
  cFollowLink mOrderLink;                      // cUnit::mOrderLink (cFollowLink.h): the list this unit follows and the unit it follows
    cFollowLink* orderLink() { return &mOrderLink; }        // inline accessor
  f32 mCameraDistance;                                  // cWeaponTable::updateTargeting compares it with 75 and 30
  cUnitBrain* mpAnim;                                  // the command centre (cUnitBrain.h): its movement and animation parts
  u8 pad_168[8];
  cTimedUnitList mAttackers;                         // the units this one knows of with the time each runs out
  u8 pad_1B4[0x2C];
  u8 pad_1E0[0x18];
  f32 mLastCombatTime;                                   // a time on the behaviours' clock (orderGetTime): cFollowLeaderOrder's constructor compares the clock with it
    u8 pad_1FC[0x24];
  u8 mUnitNumber;                                 // printed as "Unit %d"; the net messages' object id
  u8 mSpawnCounter;                                    // cRemoteCharacterOrder's compares a lobby message's byte with it
  u8 pad_222[0x16];
  sVector4 mLocalVelocity;                                // cOccupyCarrierOrder::update clears it with the velocity
  sVector4 mRect;                                // cJumpOrder::update copies and negates it; cHUDInteractionPrompt copies it
  u8 pad_258[0x30];
  f32 mSpeed;                                  // scaled by gFrameTime and taken off the countdown of cDriveOffCarrierOrder
  u8 pad_28C[0x44];
  f32 mRecentHitTimer;                                   // cRemoteOrder::applyState stores 0.5 here
  u8 pad_2D4[0xC];
  s32 mContainerId;
  s32 mSeatIndex;                                   // cUnit: the seat index, -1 when the unit is in no seat
  u8 mFlags2E8;
  u8 pad_2E9[0xB];
  u32 mDrawFlags;                                 // bit 2 set by cOccupySeatOrder::onMessage, cleared by cOccupyCarrierOrder::update
  s32 State;                                  // a target is tested for it being nonzero (cUnit::State)
    u8 pad_2FC[4];
  u32 mUnitInstanceFlags;
  u8 mbTransferReady;                                    // cUnit::mbTransferAllowed; set after the controller declined
  u8 pad_305[3];
  sVector4 mAimAngles;                              // steps x (the barrel) and y (the turret) by the controller's aim input
  cPlayerController* mpController;
  u8 pad_31C[0x10];
  s32 mDeathScore;                                   // a running total: cDeathOrder adds the kill's value
  u8 mbDeathScoreShown;
  u8 pad_331[3];
  u32 mPickedByPlayerMask;                                    // the aim's mask (cPlayerAim::mPlayerMask) is or'ed in when the player locks it
  u8 pad_338[8];
  s32 mArmy;
  u8 pad_344[0x14];
  u8 mbOutOfBoundsReturning;                                    // cGoToAreaOrder's tests it and sets it once
  u8 pad_359[7];
  u8 mbIgnoredByPlayer;                                    // cRemoteCharacterOrder's sets it
  u8 pad_361[7];
  u32 mEnemyTargetableOnly;                                    // items 0x1D send nothing while it is set
  u8 pad_36C[0x1C];
  cUnitNetSender* mpNetSender;                        // cUnit::mpNetSender (the network state object): its state is set when the game is a network game
  u8 pad_38C[0x10];
  u8 mbInvisible;
  u8 pad_39D[3];
  f32 mLastDetectTime;                                   // the game time (gGameTime) after a weapon target scan
  u8 pad_3A4[0x3E0 - 0x3A4];
  u8 mbPOW;                                    // cRemoteCharacterOrder's tests it
  u8 pad_3E1[0x13];
  s32 mCapturePointType;
  u8 pad_3F8[8];
  f32 mDodgeCooldown;                                   // the unit's own float: 60.0f, or the profile's value
  u8 pad_404[0x70];
  u32 mFlags474;                                // bit 31 tested by cStunnedOrder::update
  u8 pad_478[4];
  u8 mbShowWeaponModel;                                    // cleared by the constructor of cOccupyCapturePointOrder
  u8 pad_47D[0x23];
  u8 mbGuardingCapturePoint;
  u8 pad_4A1[0x10B];
    cOrderUnit* mpPlayerPassenger;                           // cUnitCarrier::mpPlayerPassenger; compared with the behaviour's owner
  u8 pad_5B0[0x90];
  u8 mbActive;
  u8 mbFlagWasLowered;                                    // set to 1 with mbActive cleared
  u8 pad_642[0x6A];
    s32 mHolderArmy;                                   // a capture point's army
  u8 pad_6B0[0x808 - 0x6B0];
  class cAirVehiclePhysics* mpFlightPhysics;                  // an air vehicle's roll
  u8 pad_80C[0x83C - 0x80C];
  u8 mbHoldHeading;
  u8 pad_83D[0x3];
  u32 mHeadingDegrees;
  u8 pad_844[0xF8];
  u8 mbRollStartedRecently;                                    // cRemoteAirVehicleOrder's stores the byte of its lobby message
  u8 pad_93D[0xA1C - 0x93D];
    f32 mSubmerged;                                   // compared with 0.9
    u8 pad_A20[0xAF4 - 0xA20];
    s32 mBeachState;                                   // cBeachOrder::onReachedTarget stores 1
    s32 mDiveAnimState;                                   // cBeachOrder::update tests it against 3
    u8 mbBeached;                                    // cWaterVehicle::mbBeached; cBeachOrder clears it and update sets it
};

#endif
