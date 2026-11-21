// cTroopAnimationSet (layout in game/cTroopAnimationSet.h): reflection, the model's animation record table, the
// weighted random idle / death / victory choices, and the unit's static initialiser.
#include "game/cTroopAnimationSet.h"
#include "game/cAnimationResource.h"
#include "game/cContextSensitiveIdle.h"
#include "game/cContextSensitiveIdleList.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "game/cAnimatedModel.h"
#include "game/cCubicCurve.h"

extern "C" {
void recordTableInit(sAnimRecordTable* table, u32 count, int heap);
int recordTableAddAnimation(int table, cAnimationResource* anim, int hierarchy, int heap);
}
extern int gCurrentMemoryFrame;                        // 1 or 2 while a level is being set up
extern u32 gVariationRandomSeed;                        // the random seed shared with the sound code

void cTroopAnimationSet::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTroopAnimationSet::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTroopAnimationSet::create(const cObjectCreateArgs* args) {
    cTroopAnimationSet* object = new (gReflectedTag, getPool()) cTroopAnimationSet;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTroopAnimationSet::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

REFLECT_RESOLVE(cTroopAnimationSet, cEntity)

const cClassDescriptor* cTroopAnimationSet::getClass() const {
    return &sClass;
}

const cFxString* cTroopAnimationSet::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cTroopAnimationSet, cEntity)

cTroopAnimationSet::cTroopAnimationSet() {
    recordTableClear(&mRecordTable);
    mContextIdleList = 0;
    mWalkAnimation = 0;
    mRunAnimation = 0;
    mRunStopAnimation = 0;
    mChargeAnimation = 0;
    mWalkBackAnimation = 0;
    mRunBackAnimation = 0;
    mStrafeRightAnimation = 0;
    mStrafeLeftAnimation = 0;
    mStrafeRightRunAnimation = 0;
    mStrafeLeftRunAnimation = 0;
    mTurnLeftAnimation = 0;
    mTurnRightAnimation = 0;
    mCombatRollLeftAnimation = 0;
    mCombatRollRightAnimation = 0;
    mForwardRollAnimation = 0;
    mBackwardRollAnimation = 0;
    mCombatDiveLeftAnimation = 0;
    mCombatDiveRightAnimation = 0;
    mBreathAnimation = 0;
    mAlertBreathAnimation = 0;
    mScratchAnimation = 0;
    mAdjustHelmetAnimation = 0;
    mAlertLook1Animation = 0;
    mRelaxedLook1Animation = 0;
    mRelaxedLook2Animation = 0;
    mSaluteAnimation = 0;
    mForwardFireAnimation = 0;
    mFullForwardFireAnimation = 0;
    mReloadAnimation = 0;
    mGetupAnimation = 0;
    mEnemySpottedAnimation = 0;
    mClamberAnimation = 0;
    mHillSlideAnimation = 0;
    mHillSlideLeftAnimation = 0;
    mHillSlideRightAnimation = 0;
    mHillSlideBackwardAnimation = 0;
    mJumpRiseAnimation = 0;
    mJumpStaticAnimation = 0;
    mJumpDropAnimation = 0;
    mJumpRunLandAnimation = 0;
    mWalkHopBackAnimation = 0;
    mRunHopBackAnimation = 0;
    mFallFlailAnimation = 0;
    mHitGroundAnimation = 0;
    mParachuteAnimation = 0;
    mSwimAnimation = 0;
    mSwimBackAnimation = 0;
    mSwimJumpAnimation = 0;
    mTreadWaterAnimation = 0;
    mWaterDeathAnimation = 0;
    mCrouchFireUpAnimation = 0;
    mCrouchFireAnimation = 0;
    mCrouchFireDownAnimation = 0;
    mLeftCrouchTurnAnimation = 0;
    mRightCrouchTurnAnimation = 0;
    mCrouchIdleAnimation = 0;
    mStand2CrouchAnimation = 0;
    mCrouch2StandAnimation = 0;
    mFireStraightAnimation = 0;
    mFireUpAnimation = 0;
    mFireDownAnimation = 0;
    mSteerFrontAnimation = 0;
    mSteerLeftAnimation = 0;
    mSteerRightAnimation = 0;
    mDriveStaticIdleAnimation = 0;
    mDriveBreathAnimation = 0;
    mDriveStaticBreathAnimation = 0;
    mBlownUpAnimation = 0;
    mDeath1Animation = 0;
    mDeath2Animation = 0;
    mDeath3Animation = 0;
    mDeath4Animation = 0;
    mDeath5Animation = 0;
    mRaiseFlag = 0;
    mPOWBreath = 0;
    mPOWIdle = 0;
    mStandOnFire = 0;
    mVictory1Animation = 0;
    mVictory2Animation = 0;
    mVictory3Animation = 0;
    mWeaponPowerUpAnimation = 0;
    mWeaponMaxPowerAnimation = 0;
    mWeaponFireAnimation = 0;
    mLeanLeftAnimation = 0;
    mLeanRightAnimation = 0;
    mHorseRearUpAnimation = 0;
    mUpperBodyAnimation_HighAim = 0;
    mTurnHandle = 0;
    mTurn180 = 0;
    mMeleeStrike1Animation = 0;
    mMeleeStrike1UnlockedAnimation = 0;
    mMeleeStrike2Animation = 0;
    mMeleeStrike2UnlockedAnimation = 0;
    mMeleeStrike3Animation = 0;
    mMeleeStrike3UnlockedAnimation = 0;
    mMeleeBlockBreakerAnimation = 0;
    mMeleeBlockBreaker2Animation = 0;
    mMeleeEvasionStrikeLeftAnimation = 0;
    mMeleeEvasionStrikeRightAnimation = 0;
    mMeleeRunningStrikeAnimation = 0;
    mMeleePickupEnemyAnimation = 0;
    mMeleeBePickedUpAnimation = 0;
    mMeleeStrikeTransition1Animation = 0;
    mMeleeStrikeTransition1UnlockedAnimation = 0;
    mMeleeStrikeTransition2Animation = 0;
    mMeleeStrikeTransition2UnlockedAnimation = 0;
    mMeleeStrikeTransition3Animation = 0;
    mMeleeStrikeTransition3UnlockedAnimation = 0;
    mMeleeBlockBreakerTransitionAnimation = 0;
    mMeleeRunningStrikeTransitionAnimation = 0;
    mMeleeBlockAnimation = 0;
    mMeleeBlockWalkLeftAnimation = 0;
    mMeleeBlockWalkRightAnimation = 0;
    mMeleeBlockWalkForwardAnimation = 0;
    mMeleeBlockWalkBackwardAnimation = 0;
    mMeleeBlockSkidAnimation = 0;
    mMeleeEvasionLeftLockedAnimation = 0;
    mMeleeEvasionRightLockedAnimation = 0;
    mMeleeEvasionForwardLockedAnimation = 0;
    mMeleeEvasionBackwardLockedAnimation = 0;
    mMeleeBlockedStrikeReactionAnimation = 0;
    mMeleeSmallHitReactionForwardAnimation = 0;
    mMeleeSmallHitReactionBackwardAnimation = 0;
    mMeleeBigHitReactionForwardAnimation = 0;
    mMeleeBigHitReactionBackwardAnimation = 0;
    mMeleeKnockdownHitReactionForwardAnimation = 0;
    mMeleeKnockdownHitReactionBackwardAnimation = 0;
    mMeleeSpearmanBraceAnimation = 0;
    mMeleeSpearmanCowerAnimation = 0;
    mWalkAnimation_meleeLocked = 0;
    mRunAnimation_meleeLocked = 0;
    mRunStopAnimation_meleeLocked = 0;
    mWalkBackAnimation_meleeLocked = 0;
    mRunBackAnimation_meleeLocked = 0;
    mStrafeRightAnimation_meleeLocked = 0;
    mStrafeLeftAnimation_meleeLocked = 0;
    mStrafeRightRunAnimation_meleeLocked = 0;
    mStrafeLeftRunAnimation_meleeLocked = 0;
    mTurnLeftAnimation_meleeLocked = 0;
    mTurnRightAnimation_meleeLocked = 0;
    mForwardRollAnimation_meleeLocked = 0;
    mBackwardRollAnimation_meleeLocked = 0;
    mCombatMoveLeftAnimation_meleeLocked = 0;
    mCombatMoveRightAnimation_meleeLocked = 0;
    mIdleAnimation_meleeLocked = 0;
    mJumpLaunchBlendTime = 0.3f;
    mJumpLandBlendTime = 0.3f;
    mCombatDiveBlendTime = 0.3f;
    mForwardRollBlendTime = 0.3f;
    mWalkHopBackBlendTime = 0.3f;
    mRunHopBackBlendTime = 0.1f;
    mAimBlendInTime = 0.2f;
    mAimBlendOutTime = 0.2f;
    mJumpFallTime = 0.8f;
    mLandWalkTime = 0.4f;
    mRollWalkTime = 0.7f;
    mWalkHopBackWalkTime = 0.7f;
    mRunHopBackWalkTime = 0.7f;
    mMaxLean = 0.3f;
    mMaxLeanAnimAlpha = 1.0f;
    mMinTimeBetweenActiveIdles = 20.0f;
    mMaxTimeBetweenActiveIdles = 60.0f;
    mMinimumAnimationTurnRate = 0.05f;
    mDeath1Probability = 1;
    mDeath2Probability = 1;
    mDeath3Probability = 1;
    mDeath4Probability = 1;
    mDeath5Probability = 1;
    mIdle1Probability = 1;
    mIdle2Probability = 1;
    mIdle3Probability = 1;
    mIdle4Probability = 1;
    mIdle5Probability = 1;
    mVictory1Probability = 1;
    mVictory2Probability = 0;
    mVictory3Probability = 0;
    mVictoryDoNothingProbability = 1;
    mVictoryPlayAnimProbability = 0;
    mVictoryShootInAirProbability = 0;
}

// room for every animation and every context-sensitive idle
void cTroopAnimationSet::onLevelLoaded() {
    recordTableInit(&mRecordTable, (mContextIdleList ? mContextIdleList->mCount : 0) + 146, gCurrentMemoryFrame);
}

int cTroopAnimationSet::getPool() {
    return 0;
}

void cTroopAnimationSet::endCreate() {
}

inline void cTroopAnimationSet::addAnimation(cAnimationResource* animation, int hierarchy) {
    recordTableAddAnimation((int)&mRecordTable, animation, hierarchy, gCurrentMemoryFrame);
}

// filled on the first call
sAnimRecordTable* cTroopAnimationSet::fillRecordTable(int hierarchy) {
    if (mRecordTable.mCount <= 0) {
        addAnimation(mWalkAnimation, hierarchy);
        addAnimation(mRunAnimation, hierarchy);
        addAnimation(mRunStopAnimation, hierarchy);
        addAnimation(mChargeAnimation, hierarchy);
        addAnimation(mWalkBackAnimation, hierarchy);
        addAnimation(mRunBackAnimation, hierarchy);
        addAnimation(mStrafeRightAnimation, hierarchy);
        addAnimation(mStrafeLeftAnimation, hierarchy);
        addAnimation(mStrafeRightRunAnimation, hierarchy);
        addAnimation(mStrafeLeftRunAnimation, hierarchy);
        addAnimation(mTurnLeftAnimation, hierarchy);
        addAnimation(mTurnRightAnimation, hierarchy);
        addAnimation(mCombatRollLeftAnimation, hierarchy);
        addAnimation(mCombatRollRightAnimation, hierarchy);
        addAnimation(mForwardRollAnimation, hierarchy);
        addAnimation(mBackwardRollAnimation, hierarchy);
        addAnimation(mCombatDiveLeftAnimation, hierarchy);
        addAnimation(mCombatDiveRightAnimation, hierarchy);
        addAnimation(mBreathAnimation, hierarchy);
        addAnimation(mAlertBreathAnimation, hierarchy);
        addAnimation(mScratchAnimation, hierarchy);
        addAnimation(mAdjustHelmetAnimation, hierarchy);
        addAnimation(mAlertLook1Animation, hierarchy);
        addAnimation(mRelaxedLook1Animation, hierarchy);
        addAnimation(mRelaxedLook2Animation, hierarchy);
        addAnimation(mSaluteAnimation, hierarchy);
        addAnimation(mForwardFireAnimation, hierarchy);
        addAnimation(mFullForwardFireAnimation, hierarchy);
        addAnimation(mReloadAnimation, hierarchy);
        addAnimation(mGetupAnimation, hierarchy);
        addAnimation(mEnemySpottedAnimation, hierarchy);
        addAnimation(mClamberAnimation, hierarchy);
        addAnimation(mHillSlideAnimation, hierarchy);
        addAnimation(mHillSlideLeftAnimation, hierarchy);
        addAnimation(mHillSlideRightAnimation, hierarchy);
        addAnimation(mHillSlideBackwardAnimation, hierarchy);
        addAnimation(mJumpRiseAnimation, hierarchy);
        addAnimation(mJumpStaticAnimation, hierarchy);
        addAnimation(mJumpDropAnimation, hierarchy);
        addAnimation(mJumpRunLandAnimation, hierarchy);
        addAnimation(mWalkHopBackAnimation, hierarchy);
        addAnimation(mRunHopBackAnimation, hierarchy);
        addAnimation(mFallFlailAnimation, hierarchy);
        addAnimation(mHitGroundAnimation, hierarchy);
        addAnimation(mParachuteAnimation, hierarchy);
        addAnimation(mSwimAnimation, hierarchy);
        addAnimation(mSwimBackAnimation, hierarchy);
        addAnimation(mSwimJumpAnimation, hierarchy);
        addAnimation(mTreadWaterAnimation, hierarchy);
        addAnimation(mWaterDeathAnimation, hierarchy);
        addAnimation(mCrouchFireUpAnimation, hierarchy);
        addAnimation(mCrouchFireAnimation, hierarchy);
        addAnimation(mCrouchFireDownAnimation, hierarchy);
        addAnimation(mLeftCrouchTurnAnimation, hierarchy);
        addAnimation(mRightCrouchTurnAnimation, hierarchy);
        addAnimation(mCrouchIdleAnimation, hierarchy);
        addAnimation(mStand2CrouchAnimation, hierarchy);
        addAnimation(mCrouch2StandAnimation, hierarchy);
        addAnimation(mFireStraightAnimation, hierarchy);
        addAnimation(mFireUpAnimation, hierarchy);
        addAnimation(mFireDownAnimation, hierarchy);
        addAnimation(mSteerFrontAnimation, hierarchy);
        addAnimation(mSteerLeftAnimation, hierarchy);
        addAnimation(mSteerRightAnimation, hierarchy);
        addAnimation(mDriveStaticIdleAnimation, hierarchy);
        addAnimation(mDriveBreathAnimation, hierarchy);
        addAnimation(mDriveStaticBreathAnimation, hierarchy);
        addAnimation(mBlownUpAnimation, hierarchy);
        addAnimation(mDeath1Animation, hierarchy);
        addAnimation(mDeath2Animation, hierarchy);
        addAnimation(mDeath3Animation, hierarchy);
        addAnimation(mDeath4Animation, hierarchy);
        addAnimation(mDeath5Animation, hierarchy);
        addAnimation(mRaiseFlag, hierarchy);
        addAnimation(mPOWBreath, hierarchy);
        addAnimation(mPOWIdle, hierarchy);
        addAnimation(mStandOnFire, hierarchy);
        addAnimation(mVictory1Animation, hierarchy);
        addAnimation(mVictory2Animation, hierarchy);
        addAnimation(mVictory3Animation, hierarchy);
        addAnimation(mWeaponPowerUpAnimation, hierarchy);
        addAnimation(mWeaponMaxPowerAnimation, hierarchy);
        addAnimation(mWeaponFireAnimation, hierarchy);
        addAnimation(mLeanLeftAnimation, hierarchy);
        addAnimation(mLeanRightAnimation, hierarchy);
        addAnimation(mHorseRearUpAnimation, hierarchy);
        addAnimation(mMeleeStrike1Animation, hierarchy);
        addAnimation(mMeleeStrike1UnlockedAnimation, hierarchy);
        addAnimation(mMeleeStrike2Animation, hierarchy);
        addAnimation(mMeleeStrike2UnlockedAnimation, hierarchy);
        addAnimation(mMeleeStrike3Animation, hierarchy);
        addAnimation(mMeleeStrike3UnlockedAnimation, hierarchy);
        addAnimation(mMeleeBlockBreakerAnimation, hierarchy);
        addAnimation(mMeleeBlockBreaker2Animation, hierarchy);
        addAnimation(mMeleeEvasionStrikeLeftAnimation, hierarchy);
        addAnimation(mMeleeEvasionStrikeRightAnimation, hierarchy);
        addAnimation(mMeleeRunningStrikeAnimation, hierarchy);
        addAnimation(mMeleePickupEnemyAnimation, hierarchy);
        addAnimation(mMeleeBePickedUpAnimation, hierarchy);
        addAnimation(mMeleeStrikeTransition1Animation, hierarchy);
        addAnimation(mMeleeStrikeTransition1UnlockedAnimation, hierarchy);
        addAnimation(mMeleeStrikeTransition2Animation, hierarchy);
        addAnimation(mMeleeStrikeTransition2UnlockedAnimation, hierarchy);
        addAnimation(mMeleeStrikeTransition3Animation, hierarchy);
        addAnimation(mMeleeStrikeTransition3UnlockedAnimation, hierarchy);
        addAnimation(mMeleeBlockBreakerTransitionAnimation, hierarchy);
        addAnimation(mMeleeRunningStrikeTransitionAnimation, hierarchy);
        addAnimation(mMeleeBlockAnimation, hierarchy);
        addAnimation(mMeleeBlockWalkLeftAnimation, hierarchy);
        addAnimation(mMeleeBlockWalkRightAnimation, hierarchy);
        addAnimation(mMeleeBlockWalkForwardAnimation, hierarchy);
        addAnimation(mMeleeBlockWalkBackwardAnimation, hierarchy);
        addAnimation(mMeleeBlockSkidAnimation, hierarchy);
        addAnimation(mMeleeEvasionLeftLockedAnimation, hierarchy);
        addAnimation(mMeleeEvasionRightLockedAnimation, hierarchy);
        addAnimation(mMeleeEvasionForwardLockedAnimation, hierarchy);
        addAnimation(mMeleeEvasionBackwardLockedAnimation, hierarchy);
        addAnimation(mMeleeBlockedStrikeReactionAnimation, hierarchy);
        addAnimation(mMeleeSmallHitReactionForwardAnimation, hierarchy);
        addAnimation(mMeleeSmallHitReactionBackwardAnimation, hierarchy);
        addAnimation(mMeleeBigHitReactionForwardAnimation, hierarchy);
        addAnimation(mMeleeBigHitReactionBackwardAnimation, hierarchy);
        addAnimation(mMeleeKnockdownHitReactionForwardAnimation, hierarchy);
        addAnimation(mMeleeKnockdownHitReactionBackwardAnimation, hierarchy);
        addAnimation(mMeleeSpearmanBraceAnimation, hierarchy);
        addAnimation(mMeleeSpearmanCowerAnimation, hierarchy);
        addAnimation(mWalkAnimation_meleeLocked, hierarchy);
        addAnimation(mRunAnimation_meleeLocked, hierarchy);
        addAnimation(mRunStopAnimation_meleeLocked, hierarchy);
        addAnimation(mWalkBackAnimation_meleeLocked, hierarchy);
        addAnimation(mRunBackAnimation_meleeLocked, hierarchy);
        addAnimation(mStrafeRightAnimation_meleeLocked, hierarchy);
        addAnimation(mStrafeLeftAnimation_meleeLocked, hierarchy);
        addAnimation(mStrafeRightRunAnimation_meleeLocked, hierarchy);
        addAnimation(mStrafeLeftRunAnimation_meleeLocked, hierarchy);
        addAnimation(mTurnLeftAnimation_meleeLocked, hierarchy);
        addAnimation(mTurnRightAnimation_meleeLocked, hierarchy);
        addAnimation(mForwardRollAnimation_meleeLocked, hierarchy);
        addAnimation(mBackwardRollAnimation_meleeLocked, hierarchy);
        addAnimation(mCombatMoveLeftAnimation_meleeLocked, hierarchy);
        addAnimation(mCombatMoveRightAnimation_meleeLocked, hierarchy);
        addAnimation(mIdleAnimation_meleeLocked, hierarchy);
        addAnimation(mRunAnimation, hierarchy);
        addAnimation(mUpperBodyAnimation_HighAim, hierarchy);
        addAnimation(mTurnHandle, hierarchy);
        addAnimation(mTurn180, hierarchy);
        if (mContextIdleList) {
            mContextIdleList->apply((int)&mRecordTable, hierarchy);
        }
    }
    return &mRecordTable;
}

// A weighted random choice: index i with probability weights[i] / the total
static inline u32 totalOf(const u32* weights, int count) {
    u32 total = 0;
    for (int i = 0; i < count; i++) {
        total += weights[i];
    }
    return total;
}

static inline u32 randomWeighted(const u32* weights, int count, u32 total) {
    u32 sum;
    if (total == 0) {
        return 0;
    }
    gVariationRandomSeed = gVariationRandomSeed * 1664525 + 1013904223;
    u32 roll = (gVariationRandomSeed >> 4) % total;
    sum = 0;
    for (int i = 0; i < count; i++) {
        sum += weights[i];
        if (roll < sum) {
            return i;
        }
    }
    return count - 1;
}

static inline u32 randomWeighted(const u32* weights, int count) {
    return randomWeighted(weights, count, totalOf(weights, count));
}

// the total is tested twice
u32 cTroopAnimationSet::pickDeathAnimation() {
    u32 total = totalOf(&mDeath1Probability, 5);
    if (total == 0) {
        return 0;
    }
    return randomWeighted(&mDeath1Probability, 5, total);
}

u32 cTroopAnimationSet::pickVictoryAnimation() {
    return randomWeighted(&mVictory1Probability, 3);
}

u32 cTroopAnimationSet::pickVictoryType() {
    return randomWeighted(&mVictoryDoNothingProbability, 3);
}

// [0, 1) from the top 28 bits of the shared seed
static inline f32 randomUnit() {
    gVariationRandomSeed = gVariationRandomSeed * 1664525 + 1013904223;
    return 3.7252903e-9f * (f32)(gVariationRandomSeed >> 4);
}

f32 cTroopAnimationSet::randomActiveIdleDelay() {
    f32 max = mMaxTimeBetweenActiveIdles;
    f32 min = mMinTimeBetweenActiveIdles;
    if (max <= min) {
        return max;
    }
    return max + (min - max) * randomUnit();
}

u32 cTroopAnimationSet::pickIdleAnimation() {
    return randomWeighted(&mIdle1Probability, 5);
}

// a context-sensitive idle by its probability, else one of the five idles (record 0x14 on)
int cTroopAnimationSet::pickIdle(const sIdleContext* context, f32 idleTime) {
    int result = -1;
    if (mContextIdleList) {
        cContextSensitiveIdle* idles[32];
        u32 indices[32];
        u32 count = 0;
        u32 total = mContextIdleList->collect(context, idles, indices, &count, 32, idleTime);
        if (count) {
            u32 roll = randomU32Below(total);
            for (u32 i = 0; i < count; i++) {
                if (roll < idles[i]->mProbability) {
                    return indices[i];
                }
                roll -= idles[i]->mProbability;
            }
        }
    } else {
        result = pickIdleAnimation() + 0x14;
    }
    return result;
}

// --- static initialiser: the class's name, type list, descriptor and "Default" group, then the properties ---

REFLECT_STATICS(cTroopAnimationSet, cEntity, cTroopAnimationSet::create, cTypeLink("cContextSensitiveIdleList"))

REFLECT_REGISTRAR_DIRECT(cTroopAnimationSetRegistrar, sTroopAnimationSetRegistrar)

// The animation member definition
inline cAnimationResource::cAnimationResource(const char* typeName, const char* name,
                                              void (*registerFn)(cPropertyDef*), int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define ANIMSET_PROPERTY(DefClass, TypeName, Member, Count, ElemSize) \
    REFLECT_PROPERTY(DefClass, cTroopAnimationSet, TypeName, Member, Count, ElemSize)

// cTroopAnimationSet's property definitions, called by its registrar's constructor
inline void registerTroopAnimationSetProperties() {
    ANIMSET_PROPERTY(cObjectPropertyDef, "cContextSensitiveIdleList", mContextIdleList, 1, 4);
    static cPropertyGroup sAnimations(cFxString("Animations"), DESCRIPTION("Animations"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWalkAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunStopAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mChargeAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWalkBackAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunBackAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeRightRunAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeLeftRunAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurnLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurnRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatRollLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatRollRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mForwardRollAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mBackwardRollAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatDiveLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatDiveRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mBreathAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mAlertBreathAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mScratchAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mAdjustHelmetAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mAlertLook1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRelaxedLook1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRelaxedLook2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSaluteAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mForwardFireAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mFullForwardFireAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mReloadAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mGetupAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mEnemySpottedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mClamberAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHillSlideAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHillSlideLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHillSlideRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHillSlideBackwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mJumpRiseAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mJumpStaticAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mJumpDropAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mJumpRunLandAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWalkHopBackAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunHopBackAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mFallFlailAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHitGroundAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mParachuteAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSwimAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSwimBackAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSwimJumpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTreadWaterAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWaterDeathAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCrouchFireUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCrouchFireAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCrouchFireDownAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mLeftCrouchTurnAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRightCrouchTurnAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCrouchIdleAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStand2CrouchAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCrouch2StandAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mFireStraightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mFireUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mFireDownAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSteerFrontAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSteerLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mSteerRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDriveStaticIdleAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDriveBreathAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDriveStaticBreathAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mBlownUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDeath1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDeath2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDeath3Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDeath4Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mDeath5Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRaiseFlag, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mPOWBreath, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mPOWIdle, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStandOnFire, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mVictory1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mVictory2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mVictory3Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWeaponPowerUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWeaponMaxPowerAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWeaponFireAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mLeanLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mLeanRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mHorseRearUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mUpperBodyAnimation_HighAim, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurnHandle, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurn180, 1, 4);
    static cPropertyGroupEnd sAnimationsEnd;
    static cPropertyGroup sMeleeCombatAnimations(cFxString("MeleeCombatAnimations"), DESCRIPTION("Melee Combat Animations"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrike1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrike2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrike3Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrike3UnlockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockBreakerAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockBreaker2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionStrikeLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionStrikeRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeRunningStrikeAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleePickupEnemyAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBePickedUpAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrikeTransition1Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrikeTransition2Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrikeTransition3Animation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeStrikeTransition3UnlockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockBreakerTransitionAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeRunningStrikeTransitionAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockWalkLeftAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockWalkRightAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockWalkForwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockWalkBackwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockSkidAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionLeftLockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionRightLockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionForwardLockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeEvasionBackwardLockedAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBlockedStrikeReactionAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeSmallHitReactionForwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeSmallHitReactionBackwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBigHitReactionForwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeBigHitReactionBackwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeKnockdownHitReactionForwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeKnockdownHitReactionBackwardAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeSpearmanBraceAnimation, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mMeleeSpearmanCowerAnimation, 1, 4);
    static cPropertyGroupEnd sMeleeCombatAnimationsEnd;
    static cPropertyGroup sLockedOnMeleeAnimations(cFxString("LockedOnMeleeAnimations"), DESCRIPTION("Locked on melee combat animations"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWalkAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunStopAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mWalkBackAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mRunBackAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeRightAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeLeftAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeRightRunAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mStrafeLeftRunAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurnLeftAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mTurnRightAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mForwardRollAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mBackwardRollAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatMoveLeftAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mCombatMoveRightAnimation_meleeLocked, 1, 4);
    ANIMSET_PROPERTY(cAnimationResource, "cAnimation", mIdleAnimation_meleeLocked, 1, 4);
    static cPropertyGroupEnd sLockedOnMeleeAnimationsEnd;
    static cPropertyGroup sBlendTimes(cFxString("BlendTimes"), DESCRIPTION("Blend Times"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mJumpLaunchBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mJumpLandBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mCombatDiveBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mForwardRollBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mWalkHopBackBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mRunHopBackBlendTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mAimBlendInTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mAimBlendOutTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mJumpFallTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mLandWalkTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mRollWalkTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mWalkHopBackWalkTime, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mRunHopBackWalkTime, 1, 4);
    static cPropertyGroupEnd sBlendTimesEnd;
    static cPropertyGroup sOtherSettings(cFxString("OtherSettings"), DESCRIPTION("Other Settings"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxLean, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxLeanAnimAlpha, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mMinTimeBetweenActiveIdles, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxTimeBetweenActiveIdles, 1, 4);
    ANIMSET_PROPERTY(cSFloatPropertyDef, "sFloat", mMinimumAnimationTurnRate, 1, 4);
    static cPropertyGroupEnd sOtherSettingsEnd;
    static cPropertyGroup sIdleProbabilities(cFxString("ReflectedIdleProbabilities"), DESCRIPTION("Reflected Idle Probabilities (probability of each item is the value for that item divided by the total of the values for all items)"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIdle1Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIdle2Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIdle3Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIdle4Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIdle5Probability, 1, 4);
    static cPropertyGroupEnd sIdleProbabilitiesEnd;
    static cPropertyGroup sDeathProbabilities(cFxString("ReflectedDeathProbabilities"), DESCRIPTION("Reflected Death Probabilities (probability of each item is the value for that item divided by the total of the values for all items)"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDeath1Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDeath2Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDeath3Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDeath4Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDeath5Probability, 1, 4);
    static cPropertyGroupEnd sDeathProbabilitiesEnd;
    static cPropertyGroup sVictoryAnimProbabilities(cFxString("ReflectedVictoryAnimProbabilities"), DESCRIPTION("Reflected Victory Anim Probabilities (probability of each item is the value for that item divided by the total of the values for all items)"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictory1Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictory2Probability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictory3Probability, 1, 4);
    static cPropertyGroupEnd sVictoryAnimProbabilitiesEnd;
    static cPropertyGroup sVictoryTypeProbabilities(cFxString("ReflectedVictoryTypeProbabilities"), DESCRIPTION("Reflected Victory Type Probabilities - i.e. whether to play anim, shoot in air, do nothing, etc. (probability of each item is the value for that item divided by the total of the values for all items)"),
        &cTroopAnimationSet::sClass);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictoryDoNothingProbability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictoryPlayAnimProbability, 1, 4);
    ANIMSET_PROPERTY(cSUInt32PropertyDef, "sUInt32", mVictoryShootInAirProbability, 1, 4);
    static cPropertyGroupEnd sVictoryTypeProbabilitiesEnd;
}

inline cTroopAnimationSetRegistrar::cTroopAnimationSetRegistrar() {
    registerTroopAnimationSetProperties();
}
