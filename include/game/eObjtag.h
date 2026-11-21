// The functions of eObjtag.cpp that other files call.
#ifndef GAME_EOBJTAG_H
#define GAME_EOBJTAG_H

#include "game/gtypes.h"

extern "C" {
u8 objtagCollideFlag(int tag);
u8 objtagCoverFlag(int tag);
}

#endif
