// The functions of pathSearchKeys.cpp that other files call.
#ifndef GAME_PATHSEARCHKEYS_H
#define GAME_PATHSEARCHKEYS_H

#include "game/gtypes.h"

struct sPathItem;
struct sPathKey;
struct sVector4;

extern "C" {
f32 pathKeyGetDistance(const sPathKey* key, const sPathKey* previous);
void pathItemGetPosition(sPathItem* item, sVector4* out, int flag);  // the position of a path point
}

#endif
