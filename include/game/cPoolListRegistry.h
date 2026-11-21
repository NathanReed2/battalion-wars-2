// The functions of cPoolListRegistry.cpp that other files call.
#ifndef GAME_CPOOLLISTREGISTRY_H
#define GAME_CPOOLLISTREGISTRY_H

#include "game/gtypes.h"

extern "C" {
void cullListsClear();
void cullListsInit();
void cullListsReset();
void cullListsClose();
void cullListsCullFirst();
void cullListsCullSecondAndFourth();
void cullListsCullThird();
void cullListsFillFromPools();
void objectsRunByDistance();
void pausedUpdateHandlesUpdateAll();
void poolGroup3UpdateAll();
void unitPoolPostPhysicsUpdateAll();
void poolsDeleteAll();
void poolsInit();
}

#endif
