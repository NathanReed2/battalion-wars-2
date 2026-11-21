// The type data of a unit (what cUnit::getInfo returns): the registered properties of cUnitBase. The enum
// members are s32; the constructor sets the army and unit class to -1.
#ifndef GAME_CUNITBASE_H
#define GAME_CUNITBASE_H

#include "game/cDamageableBase.h"
#include "game/cSurfaceVehiclePhysics.h"

class cRevConScrollRegionBase;
class cSoundBase;
class cSprite;
class cTequilaEffect;
class cTexture;
struct sSprite;
class sPickupBase;

class cUnitBase : public cDamageableBase {
public:
    REFLECT_DECLARE(cUnitBase)
    REFLECT_DECLARE_SUPER(cUnitBase)
    static cTypeList sBaseTypes;

    cUnitBase();
    virtual void onLevelLoaded();

  sVector4Copy lagFactor;
  sVector4Copy initialLagFactor;
  f32 lagInterpolationTime;
  u8 mIdleTurnProbabilityPcent;
  u8 mBanterChance;
  u8 pad_C6[0x2];
  f32 mBanterFrequency;
  f32 mDefensiveRadius;
  f32 mRetargetRange;
  f32 mPersonalSpaceRange;
  f32 mAllyRegroupRadius;
  f32 mAllySupportRadius;
  f32 mHearingRange;
  f32 mEnemyNotificationRange;
  f32 mIgnoreNotificationRange;
  sPickupBase* mPickupDropped;
  sVector4Copy mPickupLaunchVelocity;
  s32 mDefaultPickupLaunchVelocity;   // eBoolean
  f32 mConsiderPickupRange;
  s32 mArmy;   // eArmy
  s32 mGhostArmy;   // eArmy
  u32 mMaxAttackers;
  s32 unitIcon;   // eSpriteIndex
  s32 mUnitSubType;   // eUnitClass
  s32 mKWUnitClass;   // eKWUnitClass
  s16 mMaxHealth;
  u8 pad_122[0x2];
  u32 mDamageType[10];   // eDamageType
  f32 mDamageFactor[10];
  cTexture* mShadowTexture;
  sSprite* mpShadowSprite;        // not registered: made from mShadowTexture when the level loads
  f32 mShadowScaleFactor;
  u32 mShadowFlags;                    // cSurfaceVehicleBase sets bit 2 when the level loads
  u32 mUnitFlags;
  u8 mFreeAttackFlags;                    // 0xFF after construction
  u8 pad_189[0x3];
  f32 mRetargetTime;
  f32 mSightRange;
  f32 mSightCone;
  s32 mInvisType;   // eInvisType
  u8 mDetectInvisType;
  u8 pad_19D[0x3];
  f32 mInvisDetectedTime;
  f32 mAttackInvisDistance;
  f32 mMovementSightRange;
  cSprite* mUnitSprite;           // registered by cBuildingImpBase
  f32 mBlurSpeed;
  f32 mBlurAmount;
  f32 mTargetingDistance;
  f32 mRadarRange;
  s32 mDisplayNameStringID;
  s32 mDisplayFullNameStringID;
  s32 mNoRadar;   // eBoolean
  s32 mNoMap;   // eBoolean
  s32 mAppearNeutral;   // eBoolean
  s32 mDontUseNeutralColour;   // eBoolean
  f32 mReviveTime;
  s32 mReviveCost;
  s32 mNonTargetable;   // eBoolean
  f32 mAlternateTargetRange;
  s32 mCanDoPassingAttacks;   // eBoolean
  s32 mPathFindingMaxGradient;   // ePathingGradient
  s32 mPathFindingMinWaterDepth; // ePathingWaterDepth
  s32 mPathFindingMaxWaterDepth;  // ePathingWaterDepth
  s32 mIgnoreNogo;              // eBoolean
  cTequilaEffect* mSpawningEffect;
  cSoundBase* mSpawningSound;
  cTequilaEffect* mDeathScoreEffect;
  cRevConScrollRegionBase* mRevConScrollRegion;
  cRevConScrollRegionBase* mRevConScrollRegionUp;
  cRevConScrollRegionBase* mRevConScrollRegionDown;
  f32 mRevConCameraAngleUp;
  f32 mRevConCameraAngleDown;
  cRevConScrollRegionBase* mRevConScrollRegionAdvanced;
  cRevConScrollRegionBase* mRevConScrollRegionUpAdvanced;
  cRevConScrollRegionBase* mRevConScrollRegionDownAdvanced;
  f32 mRevConCameraAngleUpAdvanced;
  f32 mRevConCameraAngleDownAdvanced;
  f32 mSteeringClampAngle;
  f32 mSteeringClampAngleLocked;
  s32 mDisableStrafeWhenNotLocked;   // eBoolean
  u16 mScore;
  u8 pad_23E[0x2];
  s32 mPlayerDamageOnly;   // eBoolean
  u8 mMaxDamageRumble;
  u8 mMinDamageRumble;
  u8 pad_246[0x2];
  f32 mMaxDamageRumbleTime;
  f32 mMinDamageRumbleTime;
};

#endif
