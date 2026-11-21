// One of the 32 rumble effects of a player view (cPlayerInput).
#ifndef GAME_SRUMBLESLOT_H
#define GAME_SRUMBLESLOT_H

#include "game/gtypes.h"

struct sRumbleSlot {
  u8 mActive;
  u8 mEndStrength;
  u8 pad_02[2];
  f32 mStartTime;
  f32 mDuration;
  s32 mId;                 // -1 when free
};

#endif
