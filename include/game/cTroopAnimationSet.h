// A troop type's animations, blend times and the weights of its random idle, death and victory choices
// (cCharacterBase::mAnimationSet).
#ifndef GAME_CTROOPANIMATIONSET_H
#define GAME_CTROOPANIMATIONSET_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cAnimationResource;
class cContextSensitiveIdleList;
struct sIdleContext;

// The model's animation record table (cAnimatedModel's sRecordTable: recordTableClear clears it, recordTableInit sizes it,
// recordTableAddAnimation appends to it)
struct sAnimRecordTable {
  u8 pad_00[0xC];
  int mCount;
  u8 pad_10[8];
};

class cTroopAnimationSet : public cEntity {
public:
    REFLECT_DECLARE(cTroopAnimationSet)
    static cTypeList sBaseTypes;

    cTroopAnimationSet();
    virtual void onLevelLoaded();                                          // sizes the record table

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    void addAnimation(cAnimationResource* animation, int hierarchy);
    sAnimRecordTable* fillRecordTable(int hierarchy);
    u32 pickDeathAnimation();
    u32 pickVictoryAnimation();
    u32 pickVictoryType();
    f32 randomActiveIdleDelay();
    u32 pickIdleAnimation();
    int pickIdle(const sIdleContext* context, f32 idleTime);

  sAnimRecordTable mRecordTable;
  cContextSensitiveIdleList* mContextIdleList;
  cAnimationResource* mWalkAnimation;
  cAnimationResource* mRunAnimation;
  cAnimationResource* mRunStopAnimation;
  cAnimationResource* mChargeAnimation;
  cAnimationResource* mWalkBackAnimation;
  cAnimationResource* mRunBackAnimation;
  cAnimationResource* mStrafeRightAnimation;
  cAnimationResource* mStrafeLeftAnimation;
  cAnimationResource* mStrafeRightRunAnimation;
  cAnimationResource* mStrafeLeftRunAnimation;
  cAnimationResource* mTurnLeftAnimation;
  cAnimationResource* mTurnRightAnimation;
  cAnimationResource* mCombatRollLeftAnimation;
  cAnimationResource* mCombatRollRightAnimation;
  cAnimationResource* mForwardRollAnimation;
  cAnimationResource* mBackwardRollAnimation;
  cAnimationResource* mCombatDiveLeftAnimation;
  cAnimationResource* mCombatDiveRightAnimation;
  cAnimationResource* mBreathAnimation;
  cAnimationResource* mAlertBreathAnimation;
  cAnimationResource* mScratchAnimation;
  cAnimationResource* mAdjustHelmetAnimation;
  cAnimationResource* mAlertLook1Animation;
  cAnimationResource* mRelaxedLook1Animation;
  cAnimationResource* mRelaxedLook2Animation;
  cAnimationResource* mSaluteAnimation;
  cAnimationResource* mForwardFireAnimation;
  cAnimationResource* mFullForwardFireAnimation;
  cAnimationResource* mReloadAnimation;
  cAnimationResource* mGetupAnimation;
  cAnimationResource* mEnemySpottedAnimation;
    cAnimationResource* mClamberAnimation;
  cAnimationResource* mHillSlideAnimation;
  cAnimationResource* mHillSlideLeftAnimation;
  cAnimationResource* mHillSlideRightAnimation;
    cAnimationResource* mHillSlideBackwardAnimation;
  cAnimationResource* mJumpRiseAnimation;
  cAnimationResource* mJumpStaticAnimation;
  cAnimationResource* mJumpDropAnimation;
    cAnimationResource* mJumpRunLandAnimation;
  cAnimationResource* mWalkHopBackAnimation;
  cAnimationResource* mRunHopBackAnimation;
  cAnimationResource* mFallFlailAnimation;
    cAnimationResource* mHitGroundAnimation;
  cAnimationResource* mParachuteAnimation;
  cAnimationResource* mSwimAnimation;
  cAnimationResource* mSwimBackAnimation;
    cAnimationResource* mSwimJumpAnimation;
  cAnimationResource* mTreadWaterAnimation;
  cAnimationResource* mWaterDeathAnimation;
  cAnimationResource* mCrouchFireUpAnimation;
    cAnimationResource* mCrouchFireAnimation;
  cAnimationResource* mCrouchFireDownAnimation;
  cAnimationResource* mLeftCrouchTurnAnimation;
  cAnimationResource* mRightCrouchTurnAnimation;
  cAnimationResource* mCrouchIdleAnimation;
  cAnimationResource* mStand2CrouchAnimation;
  cAnimationResource* mCrouch2StandAnimation;
  cAnimationResource* mFireStraightAnimation;
  cAnimationResource* mFireUpAnimation;
  cAnimationResource* mFireDownAnimation;
  cAnimationResource* mSteerFrontAnimation;
  cAnimationResource* mSteerLeftAnimation;
  cAnimationResource* mSteerRightAnimation;
  cAnimationResource* mDriveStaticIdleAnimation;
  cAnimationResource* mDriveBreathAnimation;
  cAnimationResource* mDriveStaticBreathAnimation;
  cAnimationResource* mBlownUpAnimation;
  cAnimationResource* mDeath1Animation;
  cAnimationResource* mDeath2Animation;
  cAnimationResource* mDeath3Animation;
  cAnimationResource* mDeath4Animation;
  cAnimationResource* mDeath5Animation;
  cAnimationResource* mRaiseFlag;
  cAnimationResource* mPOWBreath;
  cAnimationResource* mPOWIdle;
  cAnimationResource* mStandOnFire;
  cAnimationResource* mVictory1Animation;
  cAnimationResource* mVictory2Animation;
  cAnimationResource* mVictory3Animation;
  cAnimationResource* mWeaponPowerUpAnimation;
  cAnimationResource* mWeaponMaxPowerAnimation;
  cAnimationResource* mWeaponFireAnimation;
  cAnimationResource* mLeanLeftAnimation;
  cAnimationResource* mLeanRightAnimation;
  cAnimationResource* mHorseRearUpAnimation;
  cAnimationResource* mUpperBodyAnimation_HighAim;
  cAnimationResource* mTurnHandle;
  cAnimationResource* mTurn180;
  cAnimationResource* mMeleeStrike1Animation;
  cAnimationResource* mMeleeStrike1UnlockedAnimation;
  cAnimationResource* mMeleeStrike2Animation;
  cAnimationResource* mMeleeStrike2UnlockedAnimation;
  cAnimationResource* mMeleeStrike3Animation;
  cAnimationResource* mMeleeStrike3UnlockedAnimation;
    cAnimationResource* mMeleeBlockBreakerAnimation;
  cAnimationResource* mMeleeBlockBreaker2Animation;
  cAnimationResource* mMeleeEvasionStrikeLeftAnimation;
  cAnimationResource* mMeleeEvasionStrikeRightAnimation;
    cAnimationResource* mMeleeRunningStrikeAnimation;
  cAnimationResource* mMeleePickupEnemyAnimation;
  cAnimationResource* mMeleeBePickedUpAnimation;
  cAnimationResource* mMeleeStrikeTransition1Animation;
    cAnimationResource* mMeleeStrikeTransition1UnlockedAnimation;
  cAnimationResource* mMeleeStrikeTransition2Animation;
  cAnimationResource* mMeleeStrikeTransition2UnlockedAnimation;
  cAnimationResource* mMeleeStrikeTransition3Animation;
    cAnimationResource* mMeleeStrikeTransition3UnlockedAnimation;
  cAnimationResource* mMeleeBlockBreakerTransitionAnimation;
  cAnimationResource* mMeleeRunningStrikeTransitionAnimation;
  cAnimationResource* mMeleeBlockAnimation;
    cAnimationResource* mMeleeBlockWalkLeftAnimation;
  cAnimationResource* mMeleeBlockWalkRightAnimation;
  cAnimationResource* mMeleeBlockWalkForwardAnimation;
  cAnimationResource* mMeleeBlockWalkBackwardAnimation;
    cAnimationResource* mMeleeBlockSkidAnimation;
  cAnimationResource* mMeleeEvasionLeftLockedAnimation;
  cAnimationResource* mMeleeEvasionRightLockedAnimation;
  cAnimationResource* mMeleeEvasionForwardLockedAnimation;
  cAnimationResource* mMeleeEvasionBackwardLockedAnimation;
  cAnimationResource* mMeleeBlockedStrikeReactionAnimation;
  cAnimationResource* mMeleeSmallHitReactionForwardAnimation;
  cAnimationResource* mMeleeSmallHitReactionBackwardAnimation;
  cAnimationResource* mMeleeBigHitReactionForwardAnimation;
  cAnimationResource* mMeleeBigHitReactionBackwardAnimation;
  cAnimationResource* mMeleeKnockdownHitReactionForwardAnimation;
  cAnimationResource* mMeleeKnockdownHitReactionBackwardAnimation;
  cAnimationResource* mMeleeSpearmanBraceAnimation;
  cAnimationResource* mMeleeSpearmanCowerAnimation;
  cAnimationResource* mWalkAnimation_meleeLocked;
  cAnimationResource* mRunAnimation_meleeLocked;
  cAnimationResource* mRunStopAnimation_meleeLocked;
  cAnimationResource* mWalkBackAnimation_meleeLocked;
  cAnimationResource* mRunBackAnimation_meleeLocked;
  cAnimationResource* mStrafeRightAnimation_meleeLocked;
  cAnimationResource* mStrafeLeftAnimation_meleeLocked;
  cAnimationResource* mStrafeRightRunAnimation_meleeLocked;
  cAnimationResource* mStrafeLeftRunAnimation_meleeLocked;
  cAnimationResource* mTurnLeftAnimation_meleeLocked;
  cAnimationResource* mTurnRightAnimation_meleeLocked;
  cAnimationResource* mForwardRollAnimation_meleeLocked;
  cAnimationResource* mBackwardRollAnimation_meleeLocked;
  cAnimationResource* mCombatMoveLeftAnimation_meleeLocked;
  cAnimationResource* mCombatMoveRightAnimation_meleeLocked;
  cAnimationResource* mIdleAnimation_meleeLocked;
  f32 mJumpLaunchBlendTime;
  f32 mJumpLandBlendTime;
  f32 mCombatDiveBlendTime;
  f32 mForwardRollBlendTime;
  f32 mWalkHopBackBlendTime;
  f32 mRunHopBackBlendTime;
  f32 mAimBlendInTime;
  f32 mAimBlendOutTime;
  f32 mJumpFallTime;
  f32 mLandWalkTime;
  f32 mRollWalkTime;
  f32 mWalkHopBackWalkTime;
  f32 mRunHopBackWalkTime;
  f32 mMaxLean;
    f32 mMaxLeanAnimAlpha;
  f32 mMinTimeBetweenActiveIdles;
  f32 mMaxTimeBetweenActiveIdles;
  f32 mMinimumAnimationTurnRate;
    u32 mIdle1Probability;
  u32 mIdle2Probability;
  u32 mIdle3Probability;
  u32 mIdle4Probability;
    u32 mIdle5Probability;
  u32 mDeath1Probability;
  u32 mDeath2Probability;
  u32 mDeath3Probability;
    u32 mDeath4Probability;
  u32 mDeath5Probability;
  u32 mVictory1Probability;
  u32 mVictory2Probability;
    u32 mVictory3Probability;
  u32 mVictoryDoNothingProbability;
  u32 mVictoryPlayAnimProbability;
  u32 mVictoryShootInAirProbability;
};

#endif
