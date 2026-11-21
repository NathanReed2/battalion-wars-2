// Reflected class: the type data of a character (cCharacter::getTypeData returns it); abstract.
// The destructor is the implicit one (no user code).
#ifndef GAME_CCHARACTERBASE_H
#define GAME_CCHARACTERBASE_H

#include "game/cUnitBase.h"
#include "game/sUnitCamera.h"

class cAnimationTriggeredEffectManager;
class cImpactTableBase;
class cMeleeCombatBase;
class cMeleeHitReactionData;
class cMeleeWeaponBase;
class cNodeHierarchy;
class cTroopAnimationSet;
class cTroopVoiceManagerBase;
class sExplodeBase;
class sWeaponBase;

class cCharacterBase : public cUnitBase, public sUnitCamera {   // the camera block (sUnitCamera.h)
public:
    REFLECT_DECLARE(cCharacterBase)                                 // getClass, getClassName, getProperty, setProperty,
    REFLECT_DECLARE_SUPER(cCharacterBase)
    static cTypeList sBaseTypes;

    cCharacterBase();
    virtual void onLevelLoaded();                  // (overrides cEntity::onLevelLoaded)
    virtual void onPropertyChanged(const cFxString& name, int index);

    // sUnitCamera
  cNodeHierarchy* mBAN_Model;
  cTroopAnimationSet* mAnimationSet;
  cNodeHierarchy* mDistantLowResModel;
  cNodeHierarchy* mModel;
  cNodeHierarchy* mWeaponModel;
  s32 meHoldWeaponInLeftHand;     // eBoolean
  cNodeHierarchy* mHelmetModel;
  cNodeHierarchy* mBkPackModel;
  f32 mfDrawDistLowestLODModel;
  f32 mfDrawDistExtraModels;
  f32 mfDrawDistPassenger;
  cAnimationTriggeredEffectManager* mAnimationTriggeredEffectManager;
  cTequilaEffect* mStunnedEffect;
  cTequilaEffect* mTakingDamageInCoverEffect;
  f32 mYOffset;
  f32 mass;
  f32 mImpactMass;
  f32 buoyancy;               // sTroopBase::onLevelLoaded sets it to 0.25
  f32 driveAccln;
  f32 brakingAccln;
  f32 maxSlope;
  f32 ForwardSpeed;
  f32 BackwardSpeed;
  f32 StrafeSpeed;
  f32 RollSpeed;
  f32 swimSpeed;
  f32 walkAnimSpeed;
  f32 runAnimSpeed;
  f32 BackwardsAnimSpeed;
  f32 walkRunTransitionSpeed;
  f32 mEvasiveCircleStrafeSpiralFactor;
  cMeleeHitReactionData* mpAIHitReactionData;
  cMeleeHitReactionData* mpPlayerHitReactionData;
  f32 mfMeleeProjectileBlockMaxAngle;
  f32 mMeleeBlockEffectRampUpTime;
  f32 mMeleeBlockEffectRampDownTime;
  f32 velDamping;
  f32 maxTurnRate;
  f32 turnAccln;
  f32 turnDamping;
  f32 mTurnDampingScale;
  u32 mTypeFlags;             // not registered; cCharacter::getTypeFlags returns it, onAddToWorld gives it to modelSetShapeFlags
  u32 mTouchShapeMask;                // stores a constant flag mask
  f32 mCollisionUpkickScale;
  f32 mWpEffectiveRange;
  sWeaponBase* mWeaponLoads;
  sWeaponBase* mPlayerWeaponLoads;
  cMeleeWeaponBase* mMeleeWeapon;
  cMeleeWeaponBase* mPlayerMeleeWeapon;
  cMeleeCombatBase* mMeleeCombat;
  f32 mDelayBetweenCombatMoves;
  s32 meCanDoEvasiveJump;     // eBoolean
  f32 mStunTime;
  sExplodeBase* mExplodeType;
  cImpactTableBase* mFootPrints;
  cImpactTableBase* mJumpPrints;
  cImpactTableBase* mMeleeBlockDuskKickup;
  u32 mBlockedImpactSurfaceType;   // eSurfaceType
  u32 mBlockedImpactEffect;
  u32 mBlockedImpactSound;
  cSoundBase* mJumpSoundBase;
  cSoundBase* mKilledSoundBase;
  cSoundBase* mSlideSoundBase;
  cSoundBase* mMeleeBlockSound;
  cTroopVoiceManagerBase* mTroopVoiceManagerBase;
  f32 mJumpHeight;
  f32 mPlummetTime;
  u8 pad_440[4];              // not stored by the constructor
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  f32 mDodgeConfusionTime;
  f32 mMaxTimeInWater;
  f32 mMaxDrownTime;
  u16 mDrownDamageRate;       // mMaxHealth / mMaxDrownTime (mMaxHealth when mMaxDrownTime <= 0); not registered
  u8 pad_45A[2];
};

#endif
