#ifndef GAME_COBJECTHEADER_H
#define GAME_COBJECTHEADER_H

#include "game/gtypes.h"

// Common first bytes of every reflected object.
class cObjectHeader {
public:
  cObjectHeader* mpNext;       // link in the manager's list of its id
  cObjectHeader* mpPrev;
  cObjectHeader* mpNextInClass;   // link in its class descriptor's chain of objects
  s32 mId;
};

#endif
