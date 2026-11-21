// The functions of tequilaTables.cpp that other files call.
#ifndef GAME_TEQUILATABLES_H
#define GAME_TEQUILATABLES_H

#include "game/gtypes.h"

extern "C" {
void tequilaCopySinCosTable(void* block);
void tequilaFillSinCosTable();
}

#endif
