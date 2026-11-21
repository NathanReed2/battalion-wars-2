#ifndef GAME_STEQUILAAXES_H
#define GAME_STEQUILAAXES_H

#include "game/gtypes.h"

// Three rows of four floats, the last of each row 0 (the camera's axes as the engine reads them)
struct sTequilaAxes {
    f32 m[3][4];
};

#endif
