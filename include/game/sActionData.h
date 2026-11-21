// The action data cLevelSettings::getActionData hands out.
#ifndef GAME_SACTIONDATA_H
#define GAME_SACTIONDATA_H

#include "game/gtypes.h"

struct sActionData {
  u8 pad_00[0x14];
  u32 mFlags;                  // bit 0x200 tested by cStopAndGuardOrder::update
  f32 mPSRangeOverride;                  // a range: takes it when it is above the type's mPersonalSpaceRange
  u8 pad_1C[0x6C - 0x1C];
};

#endif
