// An object id returned by value from a virtual (cUnit::unloadSeat).
#ifndef GAME_COBJECTIDREF_H
#define GAME_COBJECTIDREF_H

#include "game/gtypes.h"

struct cObjectIdRef {
    cObjectIdRef() {}
    cObjectIdRef(const cObjectIdRef& other) : mValue(other.mValue) {}
    explicit cObjectIdRef(const s32* id);
  u32 mValue;
};

#endif
