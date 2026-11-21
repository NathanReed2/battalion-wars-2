// The draw-state flags byte: the engine's depth test, as gxSetDepthTest(enable, function, update) sets it.
#ifndef GAME_SDRAWFLAGS_H
#define GAME_SDRAWFLAGS_H

#include "game/gtypes.h"

// bit 7 and bit 6, then the function
struct sDrawFlags {
    u8 mFlag7 : 1;      // depth update
    u8 mFlag6 : 1;      // depth enable
    u8 mFunction : 6;   // depth function
};
extern sDrawFlags gDrawFlags;

#endif
