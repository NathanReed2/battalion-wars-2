// The object interface the vehicle physics uses (a cUnit, cSurfaceVehicle or cDestroyableObject).
// Only the virtuals the vehicle physics calls have a signature; the others are named after cGroundVehicle's table.
#ifndef GAME_CPHYSICSOBJECT_H
#define GAME_CPHYSICSOBJECT_H

#include "game/cEntity.h"
#include "game/sVector4.h"
#include "game/sBounds.h"
#include "game/sSteerState.h"

class cSurfaceVehiclePhysics;
class cImpactReceiver;
struct sTransform;
struct sMatrix;
struct sUnitStats;
struct sAirVehicleImpactBase;
struct sCollisionShape;
struct sVehiclePart;
struct sUnitOwnerData;
struct sUnitTuning;
struct sContactNode;
struct sContactInfo;
struct sShapeOps;
class cSurfaceVehiclePhysicsBase;
struct sDriver;
struct sUnitLink;
struct sShapeBody;
class cMassComponent;
class cCollisionComponent;
class cMovingComponent;
class cHitHandler;
class cAnimatedModel;

class cPhysicsObject : public cEntity {
public:
    virtual void writeObjectProperties();
    virtual cImpactReceiver* getMaterial();
    virtual void getDamageSource();
    virtual void getProbeBody();
    virtual sTransform* getBody();                                       // matrix rows, then the position
    virtual cMassComponent* getMassComponent();
    virtual void getPhysicsComponent();
    virtual cCollisionComponent* getRenderable();
    virtual void getRenderableInterface();
    virtual void getHitTestInterface();
    virtual void getCameraData();
    virtual cMovingComponent* getVelocityInterface();
    virtual bool isTankCrushable();
    virtual bool decaysWhenDead();
    virtual bool isCrushableBy(cPhysicsObject* other);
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
    virtual cAnimatedModel* getReachModel();                                   // a model, its radius is the unit's reach
    virtual sCollisionShape* getModel();                                  // the unit's collision shape
    virtual void setModel();
    virtual void draw();
    virtual void setPolynodeDisplayListCommand();
    virtual void onUpdate();
    virtual void getDrawKey();
    virtual void getUpdateKey();
    virtual void clearVisibilityFlags();
    virtual void isVisibilityFlagSet();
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
    virtual void onWorldEvent();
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
    virtual void applyImpactDamage(cPhysicsObject* source, int attacker, int damage, int arg, f32 scale);
    virtual void cameraGetCamLookPos2();
    virtual f32 getImpactWeight();                                              // weight of the object (at least 1 is used)
    virtual void cameraGetPivotOffset();
    virtual void massTableOffset();
    virtual void massTypeInfo();
    virtual void massGetMass();
    virtual void writeUnitProperties();
    virtual sUnitOwnerData* getMoveController();
    virtual void getUnitSensor();
    virtual void getSeats();
    virtual void getVehicleSeats();
    virtual void getAnimationStateMachine();
    virtual void getAnimationVariant();
    virtual void getInfo();
    virtual void getSortKey();
    virtual int canMoveLocally();
    virtual void actionAllowsFiring();
    virtual void getFollowDistance();
    virtual void getExtraRadius();
    virtual void applyBlast();
    virtual void receiveImpulse(const sVector4* point, f32 strength, const sVector4* impulse);          // apply an impulse at a point
    virtual void applyRamForce();
    virtual void avoidApproachingUnit();
    virtual void getTypeFlags();
    virtual u32 getTouchShapeMask();                                              // the mask of the world's sphere queries
    virtual const sVector4* getVelocity();                               // velocity
    virtual void getUnitIcon();
    virtual int getGroupType();                                              // the unit's state, 2 and 3 are tested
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
    virtual void takeDamage(cPhysicsObject* source, int attacker, int damage, int arg, f32 scale);   // takes damage, as applyImpactDamage
    virtual void reduceHealth();
    virtual void onDamaged();
    virtual void getDamageTypeFactor();
    virtual void isFriendlyProjectile();
    virtual void getCollisionDamage();
    virtual void incrementWeaponCounter();
    virtual void getNumLeftBehindCollisionNodes();
    virtual void getBodyCentre();
    virtual void getPrimaryWeapon();
    virtual void getAlertState();
    virtual void findResponsibleUnit();
    virtual void turnWeaponToTarget();
    virtual void adjustAimPoint();
    virtual void onLateUpdate();
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual void unloadSeat();
    virtual void exitCarrier();
    virtual void getSeatData();
    virtual void updateController();
    virtual void hasCrushableShape();
    virtual void isTransferable();
    virtual void setState();
    virtual void onKilled();
    virtual void revive();
    virtual void setBehaviourFlag();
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
    virtual void getDetectionRange();
    virtual void getSightCone();
    virtual void getHearingRange();
    virtual void getFacing();
    virtual void hasSpecialAbility();
    virtual void canUseSpecialAbility();
    virtual void useSpecialAbility();
    virtual bool getUnitCategory();
    virtual void takeAboard();
    virtual void boardCarrier();
    virtual void getEffectiveArmy();
    virtual void teleport();
    virtual void findFreePlace();
    virtual void isHoldingPosition();
    virtual void canOverrideSeatLock();
    virtual void becomeRemote();
    virtual void becomeLocal();
    virtual void clearRemote();
    virtual void isVacant();
    virtual void getSprite();
    virtual void goInvisible();
    virtual void goVisible();
    virtual void getUnitHolder();
    virtual void clearOrderPoint();
    virtual void setOrderPointObject();
    virtual void setOrderPointPosition();
    virtual void usesSpecialRender();
    virtual void sprintModelName();
    virtual void sprintInfo();
    virtual void onModelSet();
    virtual void refreshModelPlacement();
    virtual void onTouchObject();
    virtual void setLightColour();
    virtual void updatePhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement();
    virtual void getOwner();
    virtual void getClassId();
    virtual void seatListTableOffset();
    virtual void seatListTypeInfo();
    virtual void seatListInitSeats();
    virtual void seatListGetCount();
    virtual void seatListGetSeatCount();
    virtual void seatListGetVehicleSeatCount();
    virtual void seatListGetPassengerCount();
    virtual f32 getMass();                                              // the mass
    virtual void seatListHasPassengers();
    virtual void seatListIsEmpty();
    virtual void seatListHasNoPassengers();
    virtual void seatListIsFull();
    virtual void seatListIsDriverSeatOccupied();
    virtual void seatListHasOccupiedGunSeat();
    virtual void seatListHasDriver();
    virtual void seatListIsTransferable();
    virtual void seatListGetSeat();
    virtual void seatListGetRandomExitSeat();
    virtual void seatListPutInSeat();
    virtual void seatListRemoveUnitFromSeat();
    virtual void seatListFindFreeSeat();
    virtual void seatListFindFreeSeatForVehicle();
    virtual void seatListFindOccupiedSeat();
    virtual void seatListGetBoardingSeat();
    virtual void seatListRefreshSeats();
    virtual void seatListUpdateSeatWeapons();
    virtual void seatListMoveDriverToFreeSeat();
    virtual void seatListTakeAboard();
    virtual void seatListSeatPassengers();
    virtual void seatListGetSeatUnitId();
    virtual void seatListGetSeatUnit();
    virtual void seatListGetSeatBase();
    virtual void seatListFindVehicleSeat();
    virtual void seatListGetSeatMatrix();
    virtual void seatListUnloadPassengers();
    virtual void seatListIsSeatFree();
    virtual void writeUnitCarrierProperties();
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
    virtual void getSeat();
    virtual void isDriverSeatOccupied();
    virtual void hasOccupiedGunSeat();
    virtual void hasDriver();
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
    virtual void onFilled();
    virtual void onEmptied();
    virtual void getBoardingSeat();
    virtual void restoreSeats();
    virtual void updateSeatWeapons();
    virtual void moveDriverToFreeSeat();
    virtual void onSeatTaken();
    virtual void onSeatVacated();
    virtual void seatPassengers();
    virtual void getSeatMatrix();
    virtual void getSeatBase();
    virtual void unloadPassengers();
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
    virtual cHitHandler* getSurfaceController();
    virtual void getMovementController();
    virtual sUnitStats* getSurfaceVehicleBase() const;

    virtual cSurfaceVehiclePhysicsBase* getCurrentPhysicsBase();                      // the unit's movement parameters
    virtual void getVehicleDeadModel();
    virtual cSurfaceVehiclePhysics* getPhysicsController();                                   // the physics controller
    virtual void getActivePhysics();
    virtual void getVehicleTakingDamageEffect();
    virtual void getVehicleDrowningEffect();
    virtual void getVehicleTakingHealingEffect();
    virtual void getVehicleSurface();
    virtual void getVehicleMass();
    virtual void getDraft();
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
    virtual void* getSteeringState();

  u8 pad_14[0x14];
  u8 mNetChannel[8];
  sVector4 mRight;                   // orientation matrix rows
  sVector4 mUp;
  sVector4 mForward;
  sVector4 mPosition;
  u8 pad_70[0xC];
  sCollisionShape* mpShape;
  u8 pad_80[0x34];
    cPhysicsObject* mpParentB4;
    u8 mDataB8[4];
    u8 mFlagBC;                        // tested with the game's network flag before a close object is announced
    u8 pad_BD[3];
    sVector4 mLastFreePosition;
    u8 pad_D0[0x60];
  u8 mDestroyed;
  u8 pad_131[7];
  sContactNode* mField138;          // the contact node the unit's own solid starts
  u8 pad_13C[0xEC];
  sVector4 mAngles;                 // rotation angles (unitGetRotationAngles)
  sVector4 mLocalVelocity;
  sVector4 mVec248;
  sVector4 mAngularVelocity;
  u8 pad_268[0x20];
  f32 mSpeed;
  u16 mHitCount;
  u8 pad_28E[0xA];
  sVector4 mBlockedDirection;                 // where the unit stopped its slide, the direction it was pushed back along
  sVector4 mLastContact;
  u8 pad_2B8[0x30];
  u8 mFlag2E8;
  u8 pad_2E9[3];
    u32 mFlags2EC;
  u8 pad_2F0[8];
  int mField2F8;
    u8 pad_2FC[0x1C];
  sDriver* mpDriver;
  u8 pad_31C[0x24];
  int mTeam;
  u8 pad_344[0x9E];
  u8 mCollidable;
  u8 pad_3E3[0x1E5];
  f32 mTimer5C8;                    // counts down while the unit tumbles
    u8 pad_5CC[4];
  sVehiclePart* mpPart;
  u8 pad_5D4[0x20];
  u32 mFlags5F4;
  u8 pad_5F8[0x2C];
  int mField624;
  u8 pad_628[8];
  f32 mDriveInput;                  // throttle, -1 to 1
  f32 mField634;
  f32 mField638;
  u8 pad_63C[0x910 - 0x63C];
  sAirVehicleImpactBase* mBase;                // air vehicles: the unit's tuning values

    const sVector4* getVec248();
    f32 getCollisionMass();
    void clearFlags5F4(u32 mask);
    u32 getFlags5F4();
    int getTeam();
    sContactNode* getField138();
    int getField624();
    u32 getFlag2E8();
    int getControllerFlag();
    f32 getDriveInput();
};

// A wheel (or track) slot of a vehicle part: where it sits, and the body that follows it.
struct sWheelBody {
  u8 pad_00[0x68];
  sVector4 mTransform;
};

struct sWheelSlot {
  sVector4 mLocal;
  u8 pad_10[0x10];
  sWheelBody* mpBody;
  u8 pad_24[0x1C];
};

// The part of a vehicle that does the driving.
struct sVehiclePart {
  sWheelSlot mSlots[12];            // two groups of six
  u8 pad_300[0x698 - 0x300];
  u8 mActive;
};

// Collision shape of an object: a bounding box, a bounding sphere and its flags.
struct sCollisionShape {
  u8 pad_00[0x10];
  sVector4 mBoundsMin;
  sVector4 mBoundsMax;
  sVector4 mPosition;                // the model's placement position
  u8 pad_40[0xC];
  f32 mLocalRadius;                        // above 0.1, a body-less shape is tested with its bounds
  sVector4 mSphere;                  // centre xyz, radius w
  u8 pad_60[8];
  u32 mModelFlags;                  // the model's flags
  u32 mFlags;                        // 8: a flat surface
  cPhysicsObject* mpOwner;
  sContactNode* mSolid;               // the solid tree
  sContactNode* mpTree;
  sShapeBody* mpBody;
  u8 pad_80[0x10];
  sShapeOps* mpOps;
};

// Operations table of a shape: the test takes the shape.
struct sShapeOps {
  u8 pad_00[0x10];
  bool (*mpTest)(sCollisionShape* shape);
};

// What a shape keeps for the intersection test: its bounds and the record of its body.
struct sShapeBody {
  u8 pad_00[0xC];
  f32 mSize;
  sBounds mBounds;
  sContactInfo* mpInfo;
};

// The unit's tuning scales (unitSelectWeapon).
struct sUnitTuning {
  u8 pad_00[0x4C];
  f32 TurretSlewRate;
  f32 BarrelSlewRate;
};

// What the unit's driver slot points to.
struct sDriver {
  u8 pad_00[0x18C8];
  int mOutOfBoundsState;
};

// The local players: the manager's second word points at the record that holds each player's unit.
struct sLocalPlayers {
  u8 pad_0000[0x188C];
  cPhysicsObject* mpUnit;
};
struct sPlayerManager {
  u8 pad_00[8];
  sLocalPlayers* mpPlayers;
};

// What getMoveController returns: the owner data of a unit.
struct sUnitOwnerData {
  u8 pad_00[0xDC];
    f32 mWaterHeight;
    u8 pad_E0[8];
    int mOwnerIdE8;                    // gNoObject when unset
    f32 getWaterHeight();                              // the float, -1 when the id is unset
};

// What unitGetActions returns: the unit's link to the object it follows.
struct sUnitLink {
    class cLinkedObject* mpObject;
};

// The object a unit is linked to; getKind gives its kind (0x2F is a special one).
class cLinkedObject {
public:
    virtual void s0(); virtual void s1(); virtual void s2(); virtual void s3(); virtual void s4(); virtual void s5();
    virtual void s6(); virtual void s7(); virtual void s8(); virtual void s9(); virtual void s10(); virtual void s11();
    virtual void s12(); virtual void s13(); virtual void s14(); virtual void s15(); virtual void s16(); virtual void s17();
    virtual void s18(); virtual void s19(); virtual void s20(); virtual void s21(); virtual void s22();
    virtual int getKind();
};

// getRenderable's object: owns the shape.
class cCollisionComponent {
public:
    virtual void draw(); virtual void setModel(); virtual void getDrawKey(); virtual void getReachModel();
    virtual sCollisionShape* getShape();
};

// getMassComponent's object.
class cMassComponent {
public:
    virtual f32 getMass();
};

// getVelocityInterface's object.
class cMovingComponent {
public:
    virtual const sVector4* getVelocity();
};

// getSurfaceController's object: takes the hits an object suffers.
class cHitHandler {
public:
    virtual void goToPosition(); virtual void turnTowardsPosition(); virtual void stop(); virtual void updateSteering();
    virtual void updateGroundContact(); virtual void applyMovement(); virtual void stepTurnRate(); virtual void updateTurning();
    virtual void isSwimming(); virtual void isJumping(); virtual void hasReachedFinalGoal(); virtual void hasReachedGoal();
    virtual void hasReachedGoalWithSize(); virtual void endOrder();
    virtual void resolveContact(cPhysicsObject* a, cPhysicsObject* b, int arg, sVector4* contact);
  u8 pad_04[0x30];
  f32 mSpeedRatio;
  u8 pad_38[0x198];
  cPhysicsObject* mpUnit;           // the controlled unit
  u8 pad_1D4[0x7C];
  sSteerState mHitList;             // what the hits write
  u8 pad_2C4[0x84];
  int mTuningIndex;                 // which hit tuning table entry the handler uses (hitGetTuning)
  u8 pad_34C[0x18];
  f32 mSteer364;
  f32 mSteer368;
};

// A 4x4 matrix: three axis rows and the position row.
struct sMatrix {
    sVector4 mRow[4];
};

// Where an object is: the rows of its orientation matrix and its position.
struct sTransform {
  u8 pad_00[0x30];
  sMatrix mMatrix;
};

// What getSurfaceVehicleBase returns: the unit's tuning values.
struct sUnitStats {
  u8 pad_000[0x90];
  f32 mRammingStrength;
  f32 mRammingResistance;
  u8 pad_098[0x2D4];
  int mPhysicsParam;
  u8 pad_370[0x3C];
    s8 mFlag3AC;
    u8 pad_3AD[3];
  s16 mScale3B0;                    // a scaled halfword
};

// What an air vehicle's mBase points to. Only two floats are read: the impact damage is
// the closing speed times mObjectCollisionDamageRate over mRammingResistance.
struct sAirVehicleImpactBase {
  u8 pad_00[0x94];
  f32 mRammingResistance;
  u8 pad_98[0x3E0 - 0x98];
  f32 mObjectCollisionDamageRate;
};

// Whoever takes damage from an impact.
class cImpactReceiver {
public:
    virtual void getMaterial();
    virtual void getHealthPercent();
    virtual void setHealthPercent();
    virtual void getMaxHealth();
    virtual void getHealth();
    virtual void addHealth();
    virtual void setFullHealth();
    virtual void isOnFire();
    virtual void getDamageTypes();
    virtual void getDamageFactors();
    virtual void getDefaultDamageFactor();
    virtual void hit(cPhysicsObject* source, int attacker, int damage, int arg, f32 scale);
    virtual void scaleDamage(); virtual void getMaterialFlags(); virtual void setMaterialFlags(); virtual void clearMaterialFlags(); virtual void getDeadModel();
    virtual void setBlastFlag(); virtual void setNetworkFlag(); virtual void hasNetworkFlag(); virtual void isDying(); virtual void setDamagedFlag();
    virtual void takeDamagedFlag(); virtual void setDestroyed(); virtual void isDestroyed(); virtual void setBurnt(); virtual void isBurnt();
    virtual s8 getSurface();                                                     // the effect kind of the unit's impacts
};

#endif
