#ifndef GAME_SPATHKEY_H
#define GAME_SPATHKEY_H

#include "game/gtypes.h"

// The key of a node of the path search: a kind (0 none, 1 tile, 2 path point) and the tile's cell number or
// the point's index. The same 8 bytes as sPathItem (orderPathSetItemKey stores a key into one).
struct sPathKey {
  s8 mType;
  int mId;
};

#endif
