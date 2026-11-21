// The functions of tequilaMatrix.cpp that other files call.
#ifndef GAME_TEQUILAMATRIX_H
#define GAME_TEQUILAMATRIX_H

#include "game/gtypes.h"

struct sTequilaAxes;

extern "C" {
void tequilaAxesFromAxisAngle(sTequilaAxes* out, const f32* axis, f32 angle);  // tequilaMatrix
void tequilaSetQuantisationRegisters();
}

#endif
