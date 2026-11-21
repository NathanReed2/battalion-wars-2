// Reflected class.
#ifndef GAME_CCHARACTER_H
#define GAME_CCHARACTER_H

#include "game/cUnit.h"
#include "game/sVector4Ret.h"
#include "game/sU8Color.h"

class cProjectile;

class sWeaponBase;

class cOrderUnit;

class cAnimatedModel;
class cMassInterface;
class cAIDodgeMessage;
class cJoint;
class cAttachedWeapon;
class cTequilaEffect;
class cTroopVoicePlayer;
class cNodeHierarchy;
struct sVector4Copy;

// what cUnit::mpPlayerWeapon points at
struct sPlayerWeaponData {
  u8 pad_00[0xC4];
  u8 mbDropped;                   // updateDying clears it
};

class cCharacter : public cUnit {
public:
    REFLECT_DECLARE(cCharacter)
    REFLECT_DECLARE_SUPER(cCharacter)

    cCharacter();
    bool onAIDodge(cAIDodgeMessage*);
    virtual ~cCharacter();
    static int getPool();                   // (cTroop's create calls it)
    static void endCreate();
    static cTypeList sBaseTypes;

    // overrides of base-class virtuals (cReflect, cEntity, cObject, cWorldObject, cUnit), in vtable order.
    // getInfo stays pure from cUnit.
    virtual void onPropertyChanged(const cFxString& name, int index);
    virtual void onLevelLoaded();                                                 // (overrides cEntity::onLevelLoaded)
    virtual void onLevelStart();
    virtual cUnitPartB4* getCameraData();                                         // the cUnitPartB4 base (null-checked)
    virtual void draw();
    virtual void setPolynodeDisplayListCommand(int);
    virtual int onUpdate();
    virtual int getDrawKey();                                                  // overrides cWorldObject::getDrawKey
    virtual int getUpdateKey();
    virtual int getAimPoint(sVector4*, cAttachedWeapon*, int);
    virtual cUnitSensor* getMoveController() { return 0; }
    virtual cUnitSensor* getNavigationController();                                        // returns 0
    virtual cTroopAnimationStateMachine* getAnimationStateMachine() = 0;                                   // 0 [cTroop]
    virtual int getUnitSortKey();
    virtual f32 getFollowDistance() = 0;                                             // 0 [cTroop]
    virtual void applyBlast(cReflect* source, f32 strength, sVector4* blast);
    virtual void applyRamForce(cUnit* other, const sVector4* position, f32 strength, sVector4* impulse);
    virtual void avoidApproachingUnit(cUnit* other);
    virtual u32 getTypeFlags();
    virtual u32 getTouchShapeMask();
    virtual int getTargetClassMask();
    virtual bool isOutOfAir();
    virtual f32 getAir();                                                  // 1.0 - getDrownFraction
    virtual f32 getDrownFraction();
    virtual f32 getHeading();
    virtual f32 getPitch();
    virtual int canWeaponHitTarget(cWeapon* weapon, cWorldObject* target, const sMatrix* muzzle, int useMuzzle);
    virtual void drawCarried(int, f32);
    virtual sMatrix getShadowQuad(f32, f32);
    virtual int getHelmetModel();
    virtual cNodeHierarchy* getModelResource();
    virtual void queueVoice(int);
    virtual bool isRadioLineActive();
    virtual void reduceHealth(int amount, cUnit* attacker);
    virtual void onDamaged(f32, cReflect*, int);                                  // damage, attacker
    virtual sVector4Ret getBodyCentre();
    virtual cAttachedWeapon* getPrimaryWeapon();
    virtual int turnWeaponToTarget(cWorldObject* target);
    virtual void exitCarrier(cUnit*, u8, const sVector3*, f32);
    virtual bool isTransferable();
    virtual void onKilled(cUnit* unit, int, int);
    virtual void revive(int);
    virtual void setScriptedFlag(int);
    virtual f32 getTurnDamping();
    virtual f32 getForwardSpeed();
    virtual f32 getBackwardSpeed();
    virtual f32 getStrafeSpeed();
    virtual f32 getMaxTurnRate();
    virtual f32 getPatrolSpeed();
    virtual int updateDying();
    virtual void updateDead();
    virtual int getPickupType();
    virtual int getMovementState(int);
    virtual cOrder* createDefaultOrder(int);
    virtual cOrder* createDodgeOrder(void* arg);
    virtual bool canDodge();
    virtual f32 getRetargetTime();
    virtual f32 getSightRange();
    virtual f32 getSightCone();
    virtual sVector4Ret getFacing();
    virtual int canBeTargeted();
    virtual int getUnitCategory();
    virtual int boardCarrier(cUnit*, int);
    virtual void teleport(cUnit*, sVector3*, f32, int);
    virtual bool isMovingInFormation();
    virtual void onModelSet();
    virtual void refreshModelPlacement(int);
    virtual void onTouchObject(cUnit* other, sVector4* hitSphere);
    virtual void setLightColour(u8* colourData, f32, f32);
    virtual void updateFlightPhysics();
    virtual void onAddToWorld();
    virtual void onRemoveFromWorld();
    virtual void getSpawnPlacement(sVector4*);                                       // the matrix rows
    virtual void* getClassId();                                            // cTroop reaches it through its base

    // new virtuals: cTroop overrides several; those with a name override a virtual of a secondary base
    virtual cMassInterface* getMassInterface();                                       // the cMassInterface base (null-checked)
    virtual cUnitSensor* getMovementSensor() = 0;                                    // cTroop: its movement controller
    virtual cUnitSensor* getSteeringSensor() = 0;                                    // cTroop: its movement controller
    virtual struct sUnitTypeData* getTypeData() const = 0;                     // 0 [cTroop: the type data]
    virtual cNodeHierarchy* getDeadModel();
    virtual void onAnimationKey();                                                // empty
    virtual f32 getMass();                                                 // cSurfaceVehicle: the type data's mass (the reflected member `mass` of cCharacterBase)
    virtual f32 getCollisionSphereRadius();                                                 // cTroop
    virtual f32 getCollisionSphereOffsetY();                                                 // cTroop
    virtual const u32* getDamageTypes(int cover);                          // cTroop (cover: the cover ones)
    virtual const f32* getDamageFactors(int cover);                        // cTroop
    virtual f32 getDefaultDamageFactor(int cover);                         // cTroop
    virtual u16 getMaxHealth();
    virtual sU8Color applyDrownTint(sU8Color);
    virtual f32 getMaxTimeInWater();
    virtual cTequilaEffect* getTakingDamageEffect();                       // the type data's mTakingDamageEffect
    virtual cTequilaEffect* getTakingDamageInCoverEffect();                                     // mTakingDamageInCoverEffect, else getTakingDamageEffect
    virtual cTequilaEffect* getDrowningEffect();                           // mDrowningEffect
    virtual cTequilaEffect* getTakingHealingEffect();                      // mTakingHealingEffect
    virtual s8 getSurface();                                               // mSurfaceType
    virtual s8 getBlockedImpactSurfaceType();                                                  // mBlockedImpactSurfaceType
    virtual f32 getSwimSpeed();
    virtual f32 getSwimBackSpeed();                                                 // from the animation controller
    virtual sVector4Ret getHeadPosition();                                         // a position (cTroop::hitsSegment reads its y through the hidden pointer)
    virtual sVector4Copy* getCamPos();                                     // cUnitPartB4's
    virtual sVector4Copy* getCamLookPos();
    virtual sVector4Copy* getCamPos2();
    virtual sVector4Copy* getCamLookPos2();
    virtual sVector4Copy* getCamFocusOffset() const;
    virtual sVector4Copy* getPivotOffset();
    virtual sVector4Copy* getMeleeCamPos();                                // the type data's mMeleeCamPos
    virtual sVector4Copy* getMeleeCamLookPos();                            // mMeleeCamLookPos
    virtual sVector4Copy* getMeleePivotOffset();                           // mMeleePivotOffset
    virtual cJoint* showSeatJoints(cUnit*);                                 // the vehicle (its seat table); returns a joint
    virtual void showAllJoints();
    virtual void drawAttachedModels();                                                // draws the attached models on their joints

    // the constructor sets these
  u8 pad_3F4[4];
  f32 mLastUpdateTime;                // a game time stamp (onUpdate stores the game time)
  f32 mLastDodgeTime;
  f32 mDodgeCooldown;
  s32 mDodgeDirection;
  u8 mbDodgeEnabled;
  u8 mbMeleeBlocking;
  u8 pad_40A[2];
    // models drawn with the unit (draw, drawCarried, drawAttachedModels: placed on a joint, modelDrawJoints); the weapon at the weapon-hand joint,
    // the helmet at mpJoint21, the backpack at mpJoint29 (flag mbShowBackpackModel), the far model at mpJoint2A
  cAnimatedModel* mpWeaponModel;
  cAnimatedModel* mpHelmetModel;
  cAnimatedModel* mpBackpackModel;
  cAnimatedModel* mpDistantModel;
    // joints of the model found by kind (onModelSet, jointFindByKind): the kinds 0x26, 0x25, 0x21 (0x22 when there is none), 0x29, 0x2A
  cJoint* mpJoint26;
  cJoint* mpJoint25;
  cJoint* mpJoint21;
  cJoint* mpJoint29;
  cJoint* mpJoint2A;
  u32 mAttachFlags;
  u8 mbModelsAttached;
  u8 pad_435[3];
  f32 mMeleeBlockAmount;                // the melee-block reader's value
  s8 mSurfaceType;
  u8 mHealthPercent;
  u8 mbWasInWater;
  u8 pad_43F;
  u32 mActionState;
  bool mbCannotFireWeapon;                // 0 when carried, else the result of unitCanFireSelectedWeapon == 0
  u8 mCarrierSeat;                 // the unit's seat when carried, else 0
  u8 pad_446[2];
  cUnit* mpCarrier;            // the unit that carries this one, else 0
  u32 mVoiceSoundHandle;
  u32 mSoundHandle;           // a voice handle: characterReleaseSoundHandle releases it (soundHandleRelease)
  u32 mFootstepSoundHandle;
  u32 mSwimSoundHandle;
  u32 mJumpSoundHandle;
  u32 mSlideSoundHandle;
  cTroopVoicePlayer* mpVoicePlayer;   // the troop's voice player (cTroopVoicePlayer.h: made for each troop); onUpdate updates it
  u32 mReticuleMode;
  u32 mPlayerReticuleMode;
  cAttachedWeapon* mpAttachedWeapon;     // the unit's attached weapon: onKilled gives it to weaponTableRemoveWeapon, turnWeaponToTarget asks the target for its aim position
  u32 mCharacterFlags;                // bit 31: cTroop::hitsSegment takes the box height from getHeadPosition
  f32 mAirTime;
  u8 mbShowWeaponModel;                 // updateDying sets both bytes when its timer runs out
  u8 mbShowBackpackModel;
  u8 pad_47E[2];
#if BUILD_VERSION >= BW2_EU   // the vector is 8-aligned: EU's bigger cUnit puts 4 bytes before it
    u8 pad_47E_eu[4];
#endif
  sVector4 mLastAimPosition;          // blends the aim position toward it by weaponUpdateCharacterStampFade

  f32 mLastAimTime;                // a game time stamp: weaponUpdateCharacterStampFade (the weapon's fade, cWeapon) compares it with the game time
  u8 mbInWater;
  u8 pad_495[3];
  f32 mTimeInWater;
  f32 mDrownPulsePhase;
  u8 mbGuardingCapturePoint;
  u8 mCameraFadeAlpha;                 // 255 (onUpdate copies it to mCurrentCameraFadeAlpha)
  u8 mCurrentCameraFadeAlpha;
  u8 pad_4A3;
};

extern "C" {
int characterAimAtUnitInFront(cOrderUnit* unit, cOrderUnit* target);
u32 characterGetReticuleMode(cCharacter* unit);
bool characterOrderInJump(cCharacter* unit);  // defined later in this file
bool characterOrderJumpFalling(cCharacter* unit);  // cCharacter
int characterGetCameraFadeAlpha(cCharacter* unit, cAnimatedModel* model);  // defined later in this file
void characterCreatePlayerWeapon(cCharacter* unit, sWeaponBase* type, cAnimatedModel* model);
void characterCreateWeapon(cCharacter* unit, sWeaponBase* type, cAnimatedModel* model);
void characterEndSlideSound(cCharacter* unit);  // (onUpdate calls it first)
void characterReleaseSoundHandle(cCharacter* unit);
void characterShutdownSound(cCharacter* unit);  // the same, a second entry (later in this file)
void characterStopSound(cCharacter* unit);  // releases the character's sound handle
void characterStopWeaponsAndSound(cCharacter* unit);  // (the destructor calls it)
void characterAddToWorldHook(cCharacter*);  // empty
void characterSetAnimUpdateLod(bool enabled);
int characterCanBlockProjectile(const cCharacter* unit, cProjectile* projectile);  // cCharacter
}

#endif
