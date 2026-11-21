// The vector-through-rotation helper, shared by the physics and script call headers.
#ifndef GAME_VECTOR_MATRIX_CALLS_H
#define GAME_VECTOR_MATRIX_CALLS_H

#include "game/sVector4.h"

struct sMatrix;

extern "C" void matrixTransformDirection(const sVector4*, const sMatrix*, sVector4*);   // (v, matrix, out) v.x * row0 + v.y * row1 + v.z * row2 (local to world)

#endif
