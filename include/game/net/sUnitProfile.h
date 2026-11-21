// The object cOrderUnit::getTypeData() returns.
#ifndef GAME_NET_SUNITPROFILE_H
#define GAME_NET_SUNITPROFILE_H

#include "game/gtypes.h"

class cEffectDef;
class sExplodeBase;

// What the profile's data pointer points to.
struct sProfileRange {
  u8 pad_00[0x28];
  f32 mReach;                      // a distance: the squared distance to the watched unit is compared with its square
};

struct sUnitProfile {
  u8 pad_000[0x364];
  cEffectDef* mpStunnedEffect;          // cStunnedOrder::update starts it as an effect
  u8 pad_368[0x10];
  f32 mBuoyancy;                    // cRemoteCharacterOrder::wantsSwimAnim takes it off 0.9 and scales the model's height by the result
  u8 pad_37C[0x14];
  f32 mStrafeSpeed;                    // scales the unit's mRight by it
  f32 mRollSpeed;                    // cCombatDiveOrder scales the unit's mRight by it (the move direction)
  u8 pad_398[0x58];
  s32 mMeleeWeapon;                    // tested against 0
  s32 mPlayerMeleeWeapon;                    // tested against 0
  sProfileRange* mpMeleeCombat;        // state 3
    f32 mDelayBetweenCombatMoves;                   // copied to the unit's own float
  s32 mCanDoEvasiveJump;                    // tested against 0
  f32 mStunTime;                   // a height
  sExplodeBase* mpExplodeType;       // updateDying starts it at the unit when the fall animation is over
  u8 pad_40C[4];
  void* mpJumpPrints;                // the effect set passes to impactPlayAtMatrix
  u8 pad_414[0x24];
  f32 mJumpHeight;                    // a height
  f32 mPlummetTime;                   // the time the unit may keep going
};

#endif
