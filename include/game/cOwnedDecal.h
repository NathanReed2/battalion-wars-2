// An object released by its owner: the explosion object and the unit hold one. It
// carries the owner it was made for.
#ifndef GAME_COWNEDDECAL_H
#define GAME_COWNEDDECAL_H

#include "game/gtypes.h"

struct sOwnedDecalBase {
  u8 pad_00[0x18];
  const void* mpOwner;
  u8 pad_1C[0x34 - 0x1C];
};

class cOwnedDecal : public sOwnedDecalBase {
public:
    virtual void release(const void* owner);
    bool releaseFor(const void* owner);             // lets go of it when the owner is the one that made it
};

#endif
