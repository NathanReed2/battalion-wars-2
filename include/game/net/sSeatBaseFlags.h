// The data behind cOrderUnit::getSeatData's record; only the flags are read.
#ifndef GAME_NET_SSEATBASEFLAGS_H
#define GAME_NET_SSEATBASEFLAGS_H

#include "game/gtypes.h"

struct sSeatBaseFlags {
  u8 pad_00[0x1C];
  u32 mFlags;
};

#endif
