// The out-of-line constructor of sVector4, shared by the physics and script call headers.
#ifndef GAME_SVECTOR4_CTOR_CALL_H
#define GAME_SVECTOR4_CTOR_CALL_H

#include "game/sVector4.h"

extern "C" sVector4 vec4Make(f32 x, f32 y, f32 z, f32 w);

#endif
