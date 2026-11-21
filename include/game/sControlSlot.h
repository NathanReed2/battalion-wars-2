// Per-control state kept between frames.
#ifndef GAME_SCONTROLSLOT_H
#define GAME_SCONTROLSLOT_H

#include "game/gtypes.h"

struct sControlSlot {
    enum {
        CHANGED = 0x1,          // the output differs from last frame's
        WAS_DOWN = 0x2,         // the value was above zero when the last chain ended
        HELD_OFF = 0x4          // the control stays at zero until it is released
    };

  f32 mOutput;
  u8 mFlags;
  u8 pad_5[3];
  f32 mHeldTime;
};

#endif
