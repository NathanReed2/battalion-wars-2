// Reflected class. The type
// data of the air vehicles.
// The camera vectors and the values after them are laid out as in cSurfaceVehicleBase.
#ifndef GAME_SAIRVEHICLEBASE_H
#define GAME_SAIRVEHICLEBASE_H

#include "game/cUnitCarrierBase.h"

class cAirVehiclePhysicsBase;
class cObjectCreateArgs;
class cAirVehicleSoundBase;
class cNodeHierarchy;
class cTequilaEffect;
class cTexture;
class sExplodeBase;

// The camera block as a second base without a vtable; it adds no destructor level.
struct sAirVehicleCamera {
    sAirVehicleCamera();
  sVector4Copy mCamPos;
  sVector4Copy mCamPos2;
  sVector4Copy mCamLookPos;
  sVector4Copy mCamLookPos2;
  sVector4Copy mCamCloseUpPos;
  sVector4Copy mMultiplayerCamPos;
  sVector4Copy mMultiplayerCamLookPos;
  sVector4Copy mMeleeCamPos;
  sVector4Copy mMeleeCamLookPos;
  sVector4Copy mMeleeCamCloseUpPos;
  sVector4Copy mPivotOffset;
  sVector4Copy mMeleePivotOffset;
  sVector4Copy mCamFocusOffset;
  f32 mLagFactor;
  f32 mMaximumCameraSpeed;
  f32 mCameraRotateFactor;                                        // 1.0 after construction
  f32 mMeleeCameraTimeout;                                        // 6.0 after construction
  f32 mVerticalMovementPitchFactor;
};

class sAirVehicleBase : public cUnitCarrierBase, public sAirVehicleCamera {
public:
    REFLECT_DECLARE(sAirVehicleBase)

    static cReflect* create(const cObjectCreateArgs* args);
    sAirVehicleBase();
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;
    virtual void onLevelLoaded();                                          // cUnitBase::onLevelLoaded, then normalises the three attack probabilities

  cNodeHierarchy* model;                              // "model"
  cNodeHierarchy* deadModel;                          // "deadModel"
  cTexture* mpScorchTexture;
  f32 flyByAttackProb;                                // divided by the sum of the three probabilities when the level loads
  f32 strafeAttackProb;
  f32 distAttackProb;
  f32 attackModeChangeTime;                           // raised to at least 2.0 when the level loads
  f32 minStrafeAttackRange;
  f32 maxStrafeAttackRange;
  f32 strafeFactor;
  f32 strafeChangeTime;
  f32 minDistAttackRange;
  f32 maxDistAttackRange;
  f32 flyOutDist;
  f32 wpEffectiveRange;
  f32 mPlayerOnlyPickupRange;
  u32 mCollideType;                                        // 0 after construction; armyGetMask(mArmy) | 0x80 when the level loads (cSurfaceVehicleBase::mCollideType gets | 0x40)
  u32 mCollideWith;                                        // 0 after construction; the flag mask when the level loads (cSurfaceVehicleBase::mCollideWith or-s it)
  f32 mDodgeTime;
  f32 mfGroundLightHeightFadeOff;
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  f32 mMissileLoseLockHeight;
  u16 mDamageStage;                                        // 0 after construction
  s16 critDamageLevel;                                // "critDamageLevel"
  s32 startState;                                     // "startState" (eAiUnitState); -1 after construction
  sExplodeBase* explodeType;                          // "explodeType"
  sExplodeBase* airExplodeType;                       // "airExplodeType"
  cAirVehiclePhysicsBase* mPhysicsBase;               // "mPhysicsBase"
  cAirVehicleSoundBase* mpSoundBase;                  // "mpSoundBase"
  f32 mObjectCollisionDamageRate;                     // both collision damage rates are multiplied by 10.0 when the level loads
  f32 mGroundCollisionDamageRate;
  cTequilaEffect* GroundDust[27];                     // by eSurfaceType; registered per entry as "GroundDust_<surface>", 18-22 (ARMOUR..SPECIALCASEBLOCKBREAKER) not registered
  f32 mLandingEffectMaxHeight;                        // "mLandingEffectMaxHeight"; 10.0 after construction
};

#endif
