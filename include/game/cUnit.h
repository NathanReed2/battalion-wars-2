#ifndef GAME_CUNIT_H
#define GAME_CUNIT_H

#include "game/version.h"
#if BUILD_VERSION >= BW2_EU
#include "game/sReviveSpot.h"
#endif
#include "game/cScriptable.h"
#include "game/cDestroyableMaterial.h"
#include "game/cVelocityInterface.h"
#include "game/cUnitPartB4.h"
#include "game/cMassInterface.h"
#include "game/cFollowLink.h"
#include "game/cTimedUnitList.h"
#include "game/cHandleBase.h"
#include "game/cMatrix4x4.h"
#include "game/sU8Color.h"
#include "game/eArmy.h"
#include "game/sU8ColorInit.h"
#include "game/sUnitGroup.h"
#include "game/sTileMarker.h"
#include "game/sVector3.h"

class cActionStack;
class cWorldObject;
struct sTargetRef;

struct cProbeHit;

class cNetObject;
class cPickup;
struct sRadarShapeHit;
struct sVector4;

struct cObjectId;
struct cObjectIdRef;
struct sVector4Ret;
struct sU8Color;
class cSpawnMessage;
class cDespawnMessage;
class cAIAttackStyleMessage;
class cAIMoveStyleMessage;
class cCapturePointTakenMessage;
class cNetDamageMessage;
class cNetProjectileShotMessage;
class cNetScatterShotMessage;
struct sMatrix;
struct sVector3;
class cNodeHierarchy;
class cUnitBase;
class cUnitHolder;
class cSprite;
class cUnit;
struct sPlayerWeaponData;
class cSeatBase;
class cWeapon;
class cOrder;                  // the order object createDefaultOrder creates
class cBuildingNetState;
class cUnitNetSender;
class cNetDamageSender;
class cTroopAnimationStateMachine;
class cWaypoint;
class sPageEntry;
struct sUnitBrainData;
class cUnitSensor;
struct sScriptPlayerController;

class cOrderUnit;
class cKeptDecal;
class cSeatList;                    // the seats of a carrier (cUnitCarrier)

// The handle members: their destructors are called with a null check on the address and the flag 0.
struct sUnitHandle : public cHandleBase {
};
struct cModelNode;

struct sSeatAttach {
  u8 pad_00[0x18];
  sVector4 mMatrix[3];             // the seat's placement matrix (three axis rows, then mPosition): cSurfaceVehicle::updatePlacement copies it into the unit
  sVector4 mPosition;
};

// A seat of a carrier: cUnitCarrier has ten (cSeatList::getSeat).
struct sSeat {
    sSeat();
    ~sSeat();
    void reset();                               // as the constructor

  u32 mFlags;                       // the seat base's SeatFlags (initSeats): SEATFLAG_ACTIVE 0x1, SOLDIER 0x2, VEHICLE 0x4,
                                                // AUTOMATIC 0x20, PHANTOM 0x40, UNLOCKED 0x80, NO_EXIT 0x100
  cModelNode* mpAttachParent;       // the parent of mpAttach (initSeats collects both, tag 10 + seat)
  sSeatAttach* mpAttach;            // where the seat is
    cUnit* mpUnit;            // the unit in the seat, or 0
  sSeatAttach* mpView;             // the node of tag 0x17 under mpAttach (DisplayType != 0), else mpAttach; getSeatMatrix's first choice
  cModelNode* mpViewParent;
  cWeapon* mpData;          // the seat's weapon instance
  cWeapon* mpPlayerWeapon;    // created from the seat base's PlayerWeaponType (weaponCreateFromType)
  u32 mOccupantId;
  u16 mExitDelay;
  s8 mMasterSeat;                  // the seat base's MasterSeatIndex (-1: none)
  u8 pad_27;
};

// The base of every unit: a scriptable world object with a material (health and damage), a velocity,
// camera data and a mass.
class cUnit : public cScriptable, public cDestroyableMaterial, public cVelocityInterface, public cUnitPartB4, public cMassInterface {
public:
    cUnit();
    eArmy getArmy() const { return (eArmy)mOwnerArmy; }
    virtual ~cUnit();
    virtual void onLevelLoaded();
    virtual void onLevelStart();                                         // overrides cEntity::onLevelStart
    virtual void draw();                                         // overrides cWorldObject::draw
    virtual u8 getLifeState();                                           // overrides cWorldObject::getLifeState
    virtual int saveCheckpoint(s8);                                       // overrides cWorldObject::saveCheckpoint
    virtual int restoreCheckpoint(s8);                                       // overrides cWorldObject::restoreCheckpoint
    virtual u8* getGroundLightColour();                                         // overrides cWorldObject::getGroundLightColour
    virtual int isTankCrushable();                                          // overrides cWorldObject::isTankCrushable; cBuildingImp's table holds it
    virtual sProbeMaterial* getMaterial();                         // overrides cObject::getMaterial
    virtual void* getVelocityInterface();                                        // overrides cObject::getVelocityInterface
    virtual int decaysWhenDead();                                          // overrides cObject::decaysWhenDead
    virtual bool isCrushableBy(cPhysicsObject*);                          // overrides cObject::isCrushableBy
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);   // overrides cWorldObject::hitsSegment
    REFLECT_DECLARE(cUnit)
    REFLECT_DECLARE_SUPER(cUnit)
    static cTypeList sBaseTypes;
    // the unit's own virtuals
    virtual cUnitSensor* getMoveController();
    virtual cUnitSensor* getNavigationController();
    virtual cSeatList* getSeats();
    virtual cSeatList* getVehicleSeats();
    virtual cTroopAnimationStateMachine* getAnimationStateMachine();                               // the soldier animation controller (cTroop)
    virtual int getSpecialState();
    virtual cUnitBase* getInfo() = 0;
    virtual int getUnitSortKey() = 0;
    virtual int canApplyMovement();
    virtual int canAvoidUnits();
    virtual f32 getFollowDistance();
    virtual f32 getExtraRadius();
    virtual void applyBlast(cReflect* source, f32 strength, sVector4* blast);
    virtual void receiveImpulse(const sVector4* point, f32 strength, const sVector4* impulse);
    virtual void applyRamForce(cUnit* other, const sVector4* position, f32 strength, sVector4* impulse);
    virtual void avoidApproachingUnit(cUnit* other);
    virtual u32 getTypeFlags() = 0;                                // TestFlags
    virtual u32 getTouchShapeMask() = 0;
    virtual const sVector4* getVelocity();                         // mVelocity
    virtual int getUnitIcon();                                         // compared with cUnitGroupFilter::mType
    virtual int getGroupType();                                    // TestFlags
    virtual const char* getGroupTypeName();
    virtual int getGroupClass();                                         // 0-4 or -1
    virtual const char* getGroupClassName();
    virtual int getTargetClassMask() = 0;                                     // cWeaponTable masks with it
    virtual int getTargetGroupType(cWorldObject* other);
    virtual sU8Color adjustArmyColour(sU8Color colour);
    virtual bool isOutOfAir();
    virtual f32 getAir();                                          // a submarine's air, 0 to 1
    virtual f32 getDrownFraction();
    virtual f32 getHeading() = 0;
    virtual f32 getPitch() = 0;
    virtual int canWeaponHitTarget(cWeapon* weapon, cWorldObject* target, const sMatrix* muzzle, int useMuzzle);   // 0 without a weapon, else weaponCanHitTarget
    virtual void drawCarried(int, f32);
    virtual bool adjustPlacement(void* arg);
    virtual f32 getInvisibilityAlpha();                                         // surfaceVehicleDraw multiplies mFade by it
    virtual sMatrix getShadowQuad(f32, f32);                             // the shadow quad from the unit's placement
    virtual int getHelmetModel();
    virtual cNodeHierarchy* getModelResource() = 0;
    virtual void queueVoice(int);                                     // cCharacter queues the voice line
    virtual bool isRadioLineActive() = 0;
    virtual int takeDamage(f32, cObject*, int, int, f32*);         // overrides sProbeMaterial::takeDamage
    virtual void reduceHealth(int amount, cUnit* attacker) = 0;
    virtual void onDamaged(f32 damage, cReflect* attacker, int type) = 0;   // takeDamage passes the damage type
    virtual f32 getActionDamageScale(int type);                          // overrides cDestroyableMaterial::getActionDamageScale
    virtual bool isFriendlyProjectile(void* arg);
    virtual f32 getCollisionDamage();
    virtual void incrementWeaponCounter(int, class cAttachedWeapon* weapon);         // weaponTableIncrementWeaponCounter when the unit has weapons
    virtual u32 getNumLeftBehindCollisionNodes();                  // overrides sProbeMaterial
    virtual sVector4Ret getBodyCentre() = 0;
    virtual cAttachedWeapon* getPrimaryWeapon() = 0;                           // cCharacter: mpAttachedWeapon
    virtual int hasTurretWeapon();
    virtual cUnit* findUnitForObject(cReflect* object);                      // the unit that deals with the object
    virtual int turnWeaponToTarget(cWorldObject* target);                     // weaponTurnTowardTarget(weapon, target) or 0
    virtual int adjustAimPoint(sVector4* aim);                            // 1 with a weapon node
    virtual void postPhysicsUpdate();                                         // also cUpdatable's slotC1
    virtual void onPlayerLeaving();
    virtual void onPlayerEntered();
    virtual cObjectIdRef unloadSeat(u8, const sVector3*, f32, u8);    // gNoObject by default
    virtual void exitCarrier(cUnit*, u8, const sVector3*, f32);
    virtual cSeatBase** getSeatData();                                 // cSurfaceVehicle and cBuildingImp return the seat data array; passed to a carrier's putInSeat
    virtual void updateController();
    virtual bool canBeCrushed();
    virtual bool isTransferable() = 0;
    virtual void setState(s32 value);                               // SetAutoTransferable
    virtual void onKilled(cUnit* unit, int, int);                   // SpawnUnitInCarrier calls it with 0, 0, 0 on a unit it could not put in the carrier
    virtual void revive(int revive);                              // revives the dead unit; cStrategicInstallation::reviveUnit passes 0
    virtual void setScriptedFlag(int);
    virtual f32 getTurnDamping();
    virtual f32 getForwardSpeed();                                         // scales the forward input
    virtual f32 getBackwardSpeed();
    virtual f32 getStrafeSpeed();                                         // scales the sideways input
    virtual f32 getMaxTurnRate();                                         // read by cFollowWaypointOrder
    virtual f32 getPatrolSpeed();                                         // read by cFollowWaypointOrder
    virtual f32 getGroupSpeed();                                         // the default of a negative argument
    virtual int getPathFindingMaxGradient();                                         // the controller's getMaxGradient
    virtual int getPathFindingMinWaterDepth();                                         // the controller's getMinWaterDepth
    virtual int getPathFindingMaxWaterDepth();                                         // the controller's getMaxWaterDepth
    virtual int updateDying() = 0;
    virtual void updateDead() = 0;                                    // starts the dead model's fade (mFadeTimer)
    virtual bool isWithinPickupRange(cWorldObject* other);         // the squared distance against getInfo()->mConsiderPickupRange squared
    virtual int getPickupType();                                         // -1 by default; cCharacter returns 2
    virtual int getMovementState(int) = 0;                         // GetMovementState
    virtual int getActionState();                                  // GetActionState
    virtual int getPrimaryActionState();                           // GetPrimaryActionState
    virtual cOrder* createDefaultOrder(int);                            // 0 by default; cCharacter, cSurfaceVehicle and cBuilding create the order object
    virtual cOrder* createIdleOrder(cUnitBase*, f32);                // the unit's type data and its range (mWpEffectiveRange)
    virtual cOrder* createAttackOrder(cReflect* object, int kind, const sVector4* position);   // new cAttackOrder(this, kind, object, position)
    virtual cOrder* createDodgeOrder(void* arg);                      // cCharacter and cAirVehicle create an order
    virtual bool canDodge();
    virtual void scanForUnits(struct sUnitScanQuery*);                    // fills the lists of a unit query
    virtual f32 getStaggerDelay();                                         // starts the behaviour's clock with it
    virtual f32 getRetargetTime();
    virtual f32 getSightRange();
    virtual f32 getEngageRange();
    virtual f32 getSightCone();
    virtual f32 getHearingRange();
    virtual sVector4Ret getFacing();
    virtual int isHiddenFromRadar();
    virtual int canBeTargeted();
    virtual int toggleDive();
    virtual int getUnitCategory() = 0;                                     // cCharacter 1, cBuildingImp 3
    virtual int takeAboard(cUnit*);                                   // cUnitCarrier takes the unit aboard
    virtual int boardCarrier(cUnit*, int);
    virtual int getEffectiveArmy();
    virtual void teleport(cUnit*, sVector3*, f32, int) = 0;   // puts the unit there (Teleport); position not const: the overrides read it after their stores
    virtual int findFreePlace(sVector3*, f32, int, int);           // Teleport goes on when nonzero
    virtual bool isMovingInFormation();
    virtual int isTeleporting();
    virtual void becomeRemote();                                   // mRemote 0 -> 1: unitRestartActionsForRemote(mpBrain), unitCreateDamageSender(this)
    virtual void becomeLocal();                                    // mRemote 1 -> 0: unitRestartActions(mpBrain)
    virtual void clearRemote();                                    // mRemote cleared with no side effect
    virtual bool canTransferControl();
    virtual cSprite* getSprite();                                  // unitGetSprite
    virtual int goInvisible();                                         // sets mbInvisible, returns 1
    virtual int goVisible();                                         // clears mbInvisible, returns 1
    virtual cUnitHolder* getUnitHolder();
    virtual void clearOrderPoint();                                        // clears the order point
    virtual int setOrderPointObject(int);                                      // the order point is an object
    virtual int setOrderPointPosition(sVector4* position);                       // the order point is a position
    virtual bool isIndestructible();                                         // also cRenderableInterface's slotB6
    virtual void sprintModelName(char* buffer);                    // the model's name
    virtual void sprintInfo(char* buffer);                         // the model's name, the unit's state (finished / triggered / not triggered), its passengers / seats and its ID
    virtual void onModelSet() = 0;
    virtual void refreshModelPlacement(int);                                     // cCharacter / cSurfaceVehicle call it with 0 or 1
    virtual void onTouchObject(cUnit* other, sVector4* hitSphere) = 0;   // cSurfaceVehicle: this touches another unit
    virtual void setLightColour(u8* colourData, f32, f32);                // objectSetLightColourFromColour
    virtual void updateFlightPhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();                                        // unitStopWeapons
    virtual void getSpawnPlacement(sVector4* matrix) = 0;                    // the unit's matrix
    virtual void* getOwner();
    virtual void* getClassId();                                    // gUnitMsgClassId; cCharacter overrides it

    // the handlers of the unit's message list
    bool onSpawn(cSpawnMessage* msg);
    bool onDespawn(cDespawnMessage* msg);
    bool onAIAttackStyle(cAIAttackStyleMessage* msg);
    bool onAIMoveStyle(cAIMoveStyleMessage* msg);
    bool onCapturePointTaken(cCapturePointTakenMessage* msg);
    bool onNetDamage(cNetDamageMessage* msg);
    bool onNetProjectileShot(const cNetProjectileShotMessage* msg);
    bool onNetScatterShot(cNetScatterShotMessage* msg);

    // the aim search's scorers (tAimScore, cAimTargetSearch.h)
    f32 aimScoreAngle(class cAimTargetSearch* search);
    f32 aimScoreAnglePreferred(class cAimTargetSearch* search);
    f32 aimScoreDistance(class cAimTargetSearch* search);

    // the bases: cDestroyableMaterial (mAlpha = the dead model's fade 0 to 255, mFadeTimer = seconds since it began (updateDead),
    // mEffects.mRadius = the unit's radius), cVelocityInterface, cUnitPartB4, cMassInterface
    // "0" in a comment below is the constructor's value; gOrigin = the zero vector, gNoObject = the "no object" id.
    bool mRemote;                    // another machine has authority over the unit
    u8 pad_BD[0x3];
    sVector4 mLastFreePosition;   // the body's position row
    cMatrix4x4 spawnMatrix;          // the constructor copies gIdentityMatrix into it, onLevelLoaded the placement matrix
  f32 mLockY;   // the y that mLockToSurface locked (onPropertyChanged)
  cKeptDecal* mpShadowDecal;          // made by unitUpdateShadow, released by unitReleaseShadow
  u8 mDrawAlpha;                   // surfaceVehicleDraw stores (u8)alpha
  u8 pad_119;
  u16 mRadioVoiceDelay;
  s8 mRadioVoice;
  u8 pad_11D[3];
  cWaypoint* mStartWaypoint;     // cStrategicInstallation::reviveUnit stores its muster point here
  f32 mSeatRefreshTimer;
  u8 mUpdateLod;                    // 1 or 2: how often the controller works
  u8 pad_129[3];
  s32 mLifePhase;
  cUnit* mpExitedCarrier;               // a unit the controller does not push against
  u8 mbExitedCarrierTouched;                     // set by unitTouchQueryCallback when mpExitedCarrier is touched; unitTouchUnitsInRadius clears it
  u8 mPromptSelected;         // cUnitGroupSelector::setSelected sets it on the selected unit, clearSelected clears it
  u8 pad_136[2];
  f32 mBottomActionTime;
  cFollowLink mOrderLink;
  f32 mCameraDistance;
  sUnitBrainData* mpBrain;              // new cUnitBrain
  s32 mAttackStyle;               // eAttackStyle; 0
  s32 mMoveStyle;                 // eMoveStyle; 0
  cTimedUnitList mAttackers;           // timed unit table, cleared by the constructor
  cTimedUnitList mTargetedUnits;           // the second table, cleared by the constructor
  f32 mLastAttackTime;
    u8 pad_1FC[4];
  sTileMarker mCache200;         // tileMarkerMoveTo's / tileMarkerClearApplied's cache
  u8 pad_21C[4];
  u8 mObjectId;                  // the id the network messages name the unit by
  u8 mSpawnCounter;                   // copied into the state message
  u8 pad_222[2];
  cUnit* mpLastAttacker;                    // SetHealthPercent clears it
  sVector4 mRotationAngles;
  sVector4 mLocalVelocity;              // the velocity in the unit's own frame; z > 0 forwards
  sVector4 mVelocity;              // the velocity
  sVector4 mAngularVelocity;              // gOrigin
  sVector4 mAcceleration;              // a point of the unit, taken through its matrix
  sVector3 mFlightAngles;              // kVec3Zero; the air controller sets (0, heading, 0)
  f32 mGroundHeight;
  f32 mSpeed;                    // read by the movement controller (cSurfaceVehicleController state 2)
  u16 mContactCount;
  u8 pad_28E[2];
  f32 mContactRadius;
  u8 pad_294[4];
  sVector4 mBlockedPoint;              // gOrigin
  sVector4 mLastContactNormal;              // gOrigin
  s32 mPlaceOnPlatform;           // eBoolean; 0
    sU8Color mDamageFlashColour;               // the damage flash's start colour
  sU8ColorDefault mDamageFlashEndColour;              // copied byte by byte from gProbeColour
  sU8Color mMarkerColour;               // the marker colour unitDrawFlaggedMarker draws with
  f32 mDamageFlashStart;
    f32 mDamageFlashLength;
  f32 mRecentHitTimer;                    // recordInBoundsPosition wants it not above zero
  bool mInvulnerable;             // SetUnitInvulnerable
  u8 pad_2D5[3];
  s32 mKillerId;                  // GetKiller
    s32 mCaptorId;                    // gNoObject
  s32 mContainerId;               // what carries the unit (GetContainerOf)
  s32 mSeatIndex;                    // -1 when the unit is in no seat (PutUnitInVehicle)
  u8 mFlags2E8;                  // bits 0-1 == 1: skipped by the map view; as cPageItem::mFlags2E8
  u8 pad_2E9[0x3];
    u32 mUnitFlags;   // or'ed with the type data's mUnitFlags
  u32 mStateFlags;
  u32 mDrawFlags;
  s32 State;                      // eAiUnitState; SetAutoTransferable needs it set, Spawn clear
    sUnitGroup mUnitGroup;
  u32 mUnitInstanceFlags;
  bool mbTransferAllowed;                   // ForceUnitTransfer needs it set on the player's unit
  u8 pad_305[0x3];
  sVector4 mAimAngles;             // a copy of mRotationAngles
  sScriptPlayerController* mpPlayer;   // the player commanding it
  sUnitHandle mDeathScoreEffectHandle;
  sUnitHandle mSpawnEffectHandle;
  u32 mDeathScore;
  u8 mbDeathScoreShown;
  u8 pad_331[3];
  u32 mPickedByPlayerMask;                    // flag bits
  u32 mDeathScoreFlags;
  sPageEntry* mpPageEntry;           // new sPageEntry(this)
  s32 mOwnerArmy;                    // compared with a local player's army (CountRemainingPlayerTroops); -1
  struct sPlayerWeaponData* mpPlayerWeapon;     // updateDying clears a byte of it
  f32 mPlayerDistanceSq;                    // FLT_MAX
  f32 mMarkerFadeTimer;
  u32 mpZone;
  f32 mOutOfBoundsTimer;
  u8 mbOutOfBoundsReturning;
  u8 pad_359[3];
  f32 mOutOfBoundsWarnTime;
  u8 mbRemovedFromPage;
  u8 pad_361[3];
  s32 mVehicleOccupant;           // eBoolean; 0
  s32 mEnemyTargetableOnly;       // eBoolean; 0
  bool mTickScriptWhenDead;       // SetTickScriptWhenDead
  bool mTickScriptWhenDespawned;  // SetTickScriptWhenDespawned
  u8 pad_36E[2];
  s32 mArmy;                      // compared with cHUDUnitSelector::mArmy by the HUD widgets; 1
  u8 pad_374[4];
  sVector4 mCheckpointPosition;              // gOrigin
  cUnitNetSender* mpNetSender;         // the network state object cBuilding / cMorphingBuilding (cBuildingNetState) and cAmphibVehicle (cAmphibVehicleNetState) create in a network game
  cNetDamageSender* mpDamageSender;         // new cNetDamageSender(this) when 0
  f32 mNextReviveTime;
  s32 mRevivable;                 // eBoolean; cleared by cBuildingImp::onLevelLoaded
  s32 mDontRegisterBirth;         // eBoolean; 0
  u8 mbInvisible;                    // tested by cProjectile
  u8 pad_39D[3];
  f32 mLastDetectTime;                    // the game time (gGameTime); onLevelLoaded clears it
  f32 mInvisDetectedAt[7];                 // cleared by onLevelLoaded
  u32 mpNearestHostile;                    // cleared by onLevelLoaded
  f32 mNearestHostileDistSq;                    // cleared by onLevelLoaded
  s32 mOrderPointKind;                    // 0; 2 picks the cStopAndGuardOrder order
    cUnit* mpOrderPointObject;                // 0; the target of that order
  sVector4 mOrderPointPosition;              // gOrigin; the order's position argument
  u8 mbPOW;                     // the neutral marker colour when set
  u8 mbKeepOnMap;                     // the map view shows the unit when this or State is set
  u8 mCollidable;                 // 0: every contact pushes; 1
  u8 pad_3E3;
  f32 mKeptLightScale;
  sU8ColorDefault mKeptLightColour;              // copied byte by byte from gProbeColour
    f32 mNextDespawnResendTime;
  u8 mDespawnResendCount;
  u8 pad_3F1[3];
#if BUILD_VERSION >= BW2_EU
    // EU: a network revive that failed is kept and retried by unitCarrierUpdate (cNetObjectTable, carrierRevive)
  u8 pad_3F4[4];                              // the block below is 8-aligned (the spot's paired copy)
  bool mbRevivePending;                       // carrierRevive clears it when it succeeds
  f32 mReviveRetryTime;                       // gGameTime + 0.3 after a failed try
  const sReviveSpot* mpReviveSpot;            // 0, or &mReviveSpot
  u8 pad_404[4];
  sReviveSpot mReviveSpot;
  u32 mReviveCount;
  cUnit* mRevivePassengers[10];               // cNetCarrierReviveMessage's 10 unit ids
  u8 pad_444[4];
#endif
};

#if BUILD_VERSION >= BW2_EU
typedef char cUnit_size_check[sizeof(cUnit) == 0x448 ? 1 : -1];
#else
typedef char cUnit_size_check[sizeof(cUnit) == 0x3F4 ? 1 : -1];   // cUnit is abstract; the derived classes' members start at its end
#endif

extern "C" u32 unitGetKindMask(cUnit*);  // NumItemsInWorld
#if BUILD_VERSION >= BW2_EU
extern "C" void unitSetRevivePending(cUnit* unit, const sReviveSpot* spot, u32 count, cUnit** passengers);
#endif

extern "C" {
int unitArmiesAreEqualOrArmy5(cOrderUnit* object, cOrderUnit* unit, int flag);
void unitSetArmy(cUnit* unit, int army);  // SetUnitAllegiance (script_calls.h)
void unitStartDeathScoreEffect(cUnit* unit, u32 score);
cUnit* unitGivePlayerControl(int index, const cObjectId* id);  // the unit with the id
void unitDrawHudMarker(cUnit* unit);
int unitIsInvisDetectedByArmy(cUnit* unit, int army);
int unitIsSelectedByLocalPlayer(cUnit* unit);
bool unitDetectQueryCallback(sRadarShapeHit* hit, void* data);
f32 unitGetInvisAlpha(cUnit* unit);
int unitCanRevive(cUnit* unit);
int unitCanTakeDamage(cUnit* unit);
int unitCanTransferToArmy(cUnit* unit, int army, const char** reason);
int unitDrawFlaggedMarker(cUnit* unit);
int unitDrawRemotePlayerMarker(cUnit* unit);
int unitOtherStandsAboveOnObject(cUnit* unit, cUnit* other);
int unitOwnersAreHostile(cNetObject* a, cNetObject* b);
int unitPickupNeed(cUnit* unit, cPickup* pickup);
void unitCheckPathPosition(cUnit* unit);
void unitComputeMarkerPosition(cUnit* unit, sVector4* position);
void unitCreateDamageSender(cUnit* unit);
void unitDeactivate(cUnit* unit);
void unitDetectInvisUnits(cUnit* unit);
void unitDrawMarkerSprite(cUnit* unit, cSprite* sprite);
void unitDrawMarkerSpriteColoured(cUnit* unit, cSprite* sprite, sU8Color colour);
void unitMoveMuzzleEffect(cUnit* unit);
void unitPlaceOnGround(cUnit* unit, int once);
void unitRefreshInvisDetection(cUnit* unit, int army);
void unitResendDeactivate(cUnit* unit);
void unitSetLightColour(cUnit* unit, const u8* colourData, f32 strength, f32 blend);
void unitStopWeapons(cUnit* unit);
void unitTakeDamageZoneDamage(cUnit* unit);
void unitTryRevive(cUnit* unit);
void unitUpdate(cUnit* unit);
void unitUpdateDeathScoreEffect(cUnit* unit);
void unitUpdatePlayerDistance(cUnit* unit);
void unitUpdateScript(cUnit* unit);
void unitUpdateShadow(cUnit* unit);
int unitIsCarrierGroup(cUnit* unit);
void unitSetLightColourFromProbeHit(cUnit* unit, cProbeHit* hit, f32 strength, f32 blend);
void unitSetShadowDistance(f32 distance);  // the unit shadow distance
int unitOwnersAreAllied(cNetObject* a, cNetObject* b);
int unitOwnersAreAlliedCopy(cNetObject* a, cNetObject* b);
int armyGetPlayerId(int army);
int unitWillReviveInGuard(cUnit* unit);
void armySetPlayerId(s32 player, s32 army);
bool unitMayRecordInBoundsPosition(cUnit* unit);
cActionStack* unitGetActionStack(cUnit* unit);
cUnit* unitFindOfArmy(int army, u8 type, u32 occupant);
const sTargetRef* unitGetCurrentActionTarget(cUnit* unit);
f32 unitSignedAngleTo(cUnit* unit, const sVector4* direction);  // cUnit
int unitActivate(cUnit* unit);
int unitIgnoresBounds(cUnit* unit);
int unitSendBottomOrderTo(cUnit* unit, cWorldObject* object);  // (this unit, the unit of the order that takes over)
int unitSetModel(cUnit* unit, int kind, u32 shapeFlags, int animated);
u8 unitGetHealthSteps(cUnit* unit, u8 percent);
void unitTouchUnitsInRadius(cUnit* unit, f32 distance);
}

#endif
