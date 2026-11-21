// The table the named freelists are built in: 0x38-byte slots, a slot whose first word is zero is free
#ifndef GAME_SFREELISTSLOT_H
#define GAME_SFREELISTSLOT_H

#include "game/gtypes.h"

struct sFreelistSlot {
  s32 mUsed;
  u8 pad_04[0x34];
};
extern u8 gFreelistSlots[0x1000];    // sFreelistSlot table

// First free slot, marked used (-1); 0 when the table is full.
static inline sFreelistSlot* findFreeSlot() {
    for (u8* p = gFreelistSlots; p + sizeof(sFreelistSlot) <= gFreelistSlots + sizeof(gFreelistSlots); p += sizeof(sFreelistSlot)) {
        sFreelistSlot* slot = (sFreelistSlot*)p;
        if (slot->mUsed == 0) {
            slot->mUsed = -1;
            return slot;
        }
    }
    return 0;
}

#endif
