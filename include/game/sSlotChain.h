// Ten timed slots, each walking a chain of nodes (slotChainClearSlots clears the counts, slotChainHandOutSteps hands out the steps).
#ifndef GAME_SSLOTCHAIN_H
#define GAME_SSLOTCHAIN_H

#include "game/gtypes.h"

struct sSlotNode {
  sSlotNode* mpNext;
  u8 pad_04[4];
  u8 mDue;               // marked by a whole step
  u8 pad_09[3];
  u32 mPeriod;              // the divisor of the slot's count
};

struct sSlot {
  sSlotNode* mpNode;
  f32 mTime;
  u32 mCount;
};

#endif
