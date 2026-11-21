// The functions of collisionContact.cpp that other files call.
#ifndef GAME_COLLISIONCONTACT_H
#define GAME_COLLISIONCONTACT_H

#include "game/gtypes.h"

struct sSphere;

extern "C" {
void sphereConstruct(sSphere*);  // the sphere's empty constructor
}

#endif
