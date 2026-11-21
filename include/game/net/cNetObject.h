// The game objects that the KNET object table indexes.
// The virtuals after cReflect's mirror a unit's table (cUnit, then a character and a ground vehicle); only the ones the net code calls have real signatures.
#ifndef GAME_NET_CNETOBJECT_H
#define GAME_NET_CNETOBJECT_H

#include "game/cReflect.h"
#include "game/gtypes.h"

#include "game/net/cMsgQueue.h"
#include "game/cDestroyableMaterial.h"
#include "game/cSeatList.h"
#include "game/net/sColour.h"
#include "game/cUnitBase.h"
#include "game/eArmy.h"
#include "game/version.h"

class cNetObject;

struct sNetOwner {                                  // a unit's owner
  u8 pad_0000[0x18B0];
  s32 mArmy;
    eArmy getArmy() const { return (eArmy)mArmy; }
};

class cNetObject : public cReflect {
public:
    cDestroyableMaterial& part88() { return *reinterpret_cast<cDestroyableMaterial*>(reinterpret_cast<u8*>(this) + 0x88); }   // the cDestroyableMaterial base (abstract: no member)
    virtual void writeEntityProperties();
    virtual void onLevelLoaded();
    virtual void onLevelStart();
    virtual void writeObjectProperties();
    virtual void getMaterial();
    virtual void getDamageSource();
    virtual void getTransformBody();
    virtual void getBody();
    virtual void getMassComponent();
    virtual void getContactInterface();
    virtual void getRenderable();
    virtual void getRenderableBase();
    virtual void getHitTestInterface();
    virtual void getCameraData();
    virtual void getVelocityInterface();
    virtual void isTankCrushable();
    virtual void decaysWhenDead();
    virtual void isCrushableBy();
    virtual int isRadarFlashing();                             // cObjectiveMarker tests its target with it
    virtual void hitTestTableOffset();
    virtual void hitTestTypeInfo();
    virtual void hitTestGetInterface();
    virtual void hitTestTouchesSphere();
    virtual void hitTestHitsSegment();
    virtual void hitTestReachesCylinder();
    virtual void hitTestGetFlags();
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
    virtual void findRenderable();
    virtual void getReachModel();
    virtual void getModel();
    virtual void setModel();
    virtual void draw();
    virtual void setPolynodeDisplayListCommand();
    virtual void onUpdate();
    virtual void getDrawKey();
    virtual void getUpdateKey();
    virtual void clearChangedFlags();
    virtual void hasChanged();
    virtual void getLifeState();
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
    virtual void updateLighting();
    virtual void applyExplosionLight();
    virtual void isLineClearTo();
    virtual void getRayHitHeight();
    virtual void setPlacement();
    virtual void getModelCentre();
    virtual void getAimPoint();
    virtual void getBoundingRadius();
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
    virtual void getMoveController();
    virtual void getNavigationController();
    virtual cSeatList* getPart3F4();                   // cUnit::getSeats
    virtual void getVehicleSeats();
    virtual void getAnimationStateMachine();
    virtual void getSpecialState();
    virtual cUnitBase* getInfo();
    virtual void getUnitSortKey();
    virtual void canApplyMovement();
    virtual void canAvoidUnits();
    virtual void getFollowDistance();
    virtual void getExtraRadius();
    virtual void applyBlast();
    virtual void receiveImpulse();
    virtual void applyRamForce();
    virtual void avoidApproachingUnit();
    virtual void getTypeFlags();
    virtual void getTouchShapeMask();
    virtual void getVelocity();
    virtual void getUnitIcon();
    virtual void getGroupType();
    virtual void getGroupTypeName();
    virtual void getGroupClass();
    virtual void getGroupClassName();
    virtual void getTargetClassMask();
    virtual void getTargetGroupType();
    virtual void adjustArmyColour();
    virtual void isOutOfAir();
    virtual void getAir();
    virtual void getDrownFraction();
    virtual void getHeading();
    virtual void getPitch();
    virtual void canWeaponHitTarget();
    virtual void drawCarried();
    virtual void adjustPlacement();
    virtual void getInvisibilityAlpha();
    virtual void getShadowQuad();
    virtual void getHelmetModel();
    virtual void getModelResource();
    virtual void queueVoice();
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
    virtual void hasTurretWeapon();
    virtual void findUnitForObject();
    virtual void turnWeaponToTarget();
    virtual void adjustAimPoint();
    virtual void postPhysicsUpdate();
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual void unloadSeat();
    virtual void exitCarrier();
    virtual void* getSeatData();
    virtual void updateController();
    virtual void canBeCrushed();
    virtual void isTransferable();
    virtual void setState();
    virtual void onKilled();
    virtual void revive();
    virtual void setScriptedFlag();
    virtual void getTurnDamping();
    virtual void getForwardSpeed();
    virtual void getBackwardSpeed();
    virtual void getStrafeSpeed();
    virtual void getMaxTurnRate();
    virtual void getPatrolSpeed();
    virtual void getGroupSpeed();
    virtual void getPathFindingMaxGradient();
    virtual void getPathFindingMinWaterDepth();
    virtual void getPathFindingMaxWaterDepth();
    virtual void updateDying();
    virtual void updateDead();
    virtual void isWithinPickupRange();
    virtual void getPickupType();
    virtual void getMovementState();
    virtual void getActionState();
    virtual void getPrimaryActionState();
    virtual void createDefaultOrder();
    virtual void createIdleOrder();
    virtual void createAttackOrder();
    virtual void createDodgeOrder();
    virtual void canDodge();
    virtual void scanForUnits();
    virtual void getStaggerDelay();
    virtual void getRetargetTime();
    virtual void getSightRange();
    virtual void getEngageRange();
    virtual void getSightCone();
    virtual void getHearingRange();
    virtual void getFacing();
    virtual void isHiddenFromRadar();
    virtual void canBeTargeted();
    virtual void toggleDive();
    virtual void getUnitCategory();
    virtual void takeAboard();
    virtual void boardCarrier();
    virtual void getEffectiveArmy();
    virtual void teleport();
    virtual void findFreePlace();
    virtual void isMovingInFormation();
    virtual void isTeleporting();
    virtual void becomeRemote();
    virtual void becomeLocal();
    virtual void clearRemote();
    virtual int canTransferControl();
    virtual void getSprite();
    virtual void goInvisible();
    virtual void goVisible();
    virtual int getUnitHolder();
    virtual void clearOrderPoint();
    virtual void setOrderPointObject();
    virtual void setOrderPointPosition();
    virtual void isIndestructible();
    virtual void sprintModelName();
    virtual void sprintInfo();
    virtual void onModelSet();
    virtual void refreshModelPlacement();
    virtual void onTouchObject();
    virtual void setLightColour();
    virtual void updateFlightPhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement();
    virtual void getOwner();
    virtual void getClassId();
    virtual void writeCharacterProperties();
    virtual void getMassInterface();
    virtual void getMovementSensor();
    virtual void getSteeringSensor();
    virtual void getTypeData();
    virtual void getDeadModel();
    virtual void onAnimationKey();
    virtual void getMass();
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
    virtual void getHeadPosition();
    virtual void getCamPos();
    virtual void getCamLookPos();
    virtual void getCamPos2();
    virtual void getCamLookPos2();
    virtual void getCamFocusOffset();
    virtual void getPivotOffset();
    virtual void getMeleeCamPos();
    virtual void getMeleeCamLookPos();
    virtual void getMeleePivotOffset();
    virtual void showSeatJoints();
    virtual void showAllJoints();
    virtual void drawAttachedModels();
    virtual void getCarrierBase();
    virtual void seatListInitSeats();
    virtual int seatListGetCount();
    virtual u32 seatListGetSeatCount();
    virtual void seatListGetPassengerCount();
    virtual void seatListHasPassengers();
    virtual int seatListIsManned();                             // the co-op marker of a mannable building tests it
    virtual void seatListHasNoPassengers();
    virtual void seatListIsEmpty();
    virtual void seatListIsFull();
    virtual void seatListGetSeat();
    virtual void seatListIsDriverSeatOccupied();
    virtual void seatListHasOccupiedGunSeat();
    virtual void seatListHasDriver();
    virtual void isSeatTaken();
    virtual void seatListGetRandomExitSeat();
    virtual void seatListPutInSeat(int slot, cNetObject* object, void* extra);
    virtual cNetObject* seatListRemoveUnitFromSeat(u8 slot);
    virtual void seatListFindFreeSeat();
    virtual void seatListIsSeatFree();
    virtual void seatListFindFreeSeatForVehicle();
    virtual void seatListFindOccupiedSeat();
    virtual void seatListGetVehicleSeatCount();
    virtual void seatListGetSeatUnitId();
    virtual cNetObject* seatListGetSeatUnit(s8 slot);

  u8 pad_14[0x14];
  cMsgQueue mQueue;            // messages for this object go through msgQueueDispatch
  u8 pad_2C[0x24];
  f32 mForward[4];               // four floats copied into the event
  u8 pad_60[0x28];
  void* pad_88;                // the cDestroyableMaterial base (part88())
  u8 pad_8C[0x21];
  u8 mTypeSlot;
    u8 pad_AE[0xE];
    u8 mRemote;                  // tested before the object is attached to a group
    u8 pad_BD[0x163];
  u8 mNetId;                  // index into cNetObjectTable
  u8 mSpawnCounter;                 // 4-bit counter, compared with (n + 1) & 0xF by the receivers
  u8 pad_222[0xA2];
  sColour mColour;            // the marker colour of the army
  u8 pad_2C8[0x18];
  u32 mContainerId;                // an object id looked up by the net code
  u32 mSeatIndex;
  u8 pad_2E8[0xC];
  u32 mMarkFlags;             // 0x1000: carries a co-op marker
  u8 pad_2F8[8];
  u32 mFlags;                 // 0x08: ignored by the score board
  u8 pad_304[0x14];
  sNetOwner* mpOwner;
  u8 pad_31C[0x10];
  u32 mDeathScore;
  u8 pad_330[0x10];
  s32 mOwner;                 // side, -1 for none
  u8 pad_344[0x1C];
  bool mbKilledInSeat;
#if BUILD_VERSION >= BW2_EU
  u8 pad_361[0xE7];               // EU: cUnit is 0x54 bigger (the network revive members)
#else
  u8 pad_361[0x93];
#endif
};

// A unit: cNetObject followed by the seat list (cUnitCarrier).
class cNetUnit : public cNetObject, public cSeatList {
};

#endif
