// One kind of radio message (an event a unit can speak about), as a player's settings hold it.
#ifndef GAME_SRADIOKIND_H
#define GAME_SRADIOKIND_H

#include "game/gtypes.h"

// eight per player
struct sRadioKind {
  u8 pad_00[4];
  u8 mNumLines;            // spoken variants (the player's list for the kind holds that many); 0: the kind is off
  u8 mPriority;            // the queue keeps the lower value first; a queued line of a lower value than the new one blocks it
  u8 pad_06[2];
  f32 mWait;               // seconds a queued line stays valid
  f32 mCooldown;           // seconds after the line is spoken before the kind may repeat
  f32 mChance;             // probability that the line is queued
  u16 mFlags;              // bit 0: any recent line of the kind blocks it, not only one of the same speaker
  u8 pad_16[2];
};

#endif
