// A countdown in an explosion object: pending while it is armed and its time is not zero.
#ifndef GAME_CPOINTLIGHT_H
#define GAME_CPOINTLIGHT_H

#include "game/gtypes.h"

class cPointLight {
public:
    void setTime(f32);
    void disarm();
    bool isPending() const;

  u8 pad_00[0x14];
  f32 mTime;
  u32 pad_18;
  u8 mArmed;
};

#endif
