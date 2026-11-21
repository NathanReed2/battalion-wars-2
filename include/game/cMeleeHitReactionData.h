// A melee hit's reaction table: four hit sizes, each with a forward and a backward speed, a minimum time and two impulse scales.
#ifndef GAME_CMELEEHITREACTIONDATA_H
#define GAME_CMELEEHITREACTIONDATA_H

#include "game/cEntity.h"

struct cObjectCreateArgs;

class cMeleeHitReactionData : public cEntity {
public:
    REFLECT_DECLARE(cMeleeHitReactionData)

    cMeleeHitReactionData();
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    // member names are the registered property names
  f32 mMeleeStrikeDamageModifier;
  f32 mMeleeCollisionCapsuleRadius;
  f32 mSmallHitFwdSpeed;
  f32 mSmallHitBckSpeed;
  f32 mSmallHitMinTimeS;
  f32 mSmallHitImpulseScale;
  f32 mSmallHitBlockedImpulseScale;
  f32 mMediumHitFwdSpeed;
  f32 mMediumHitBckSpeed;
  f32 mMediumHitMinTimeS;
  f32 mMediumHitImpulseScale;
  f32 mMediumHitBlockedImpulseScale;
  f32 mBigHitFwdSpeed;
  f32 mBigHitBckSpeed;
  f32 mBigHitMinTimeS;
  f32 mBigHitImpulseScale;
  f32 mBigHitBlockedImpulseScale;
  f32 mKnockdownHitFwdSpeed;
  f32 mKnockdownHitBckSpeed;
  f32 mKnockdownHitMinTimeS;
  f32 mKnockdownHitImpulseScale;
  f32 mKnockdownHitBlockedImpulseScale;
};

#endif
