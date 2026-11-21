#ifndef GAME_FRAME_TIME_H
#define GAME_FRAME_TIME_H

#include "game/gtypes.h"

extern f32 gFrameTime;                        // one frame (1/60 s)
extern f32 gGameTime;                        // the game time (seconds)

// one frame's time, read where it is used
inline f32 frameTime() { return gFrameTime; }

#endif
