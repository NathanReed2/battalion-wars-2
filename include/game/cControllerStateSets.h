// The functions of cControllerStateSets.cpp that other files call.
#ifndef GAME_CCONTROLLERSTATESETS_H
#define GAME_CCONTROLLERSTATESETS_H

#include "game/gtypes.h"

extern "C" {
void* controllerStateSetGet0();
void* controllerStateSetGet1();  // the four sets (cControllerStateSets)
void* controllerStateSetGet2();
void* controllerStateSetGet3();
}

#endif
