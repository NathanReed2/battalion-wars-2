// The four corners of a square billboard (x, z per corner) around a centre, turned by an angle.
#ifndef GAME_SQUAD_H
#define GAME_SQUAD_H

#include "game/sVector2.h"
#include "game/sVector4.h"

struct sQuad {
    sQuad() {}                                                // the corners written by the caller
    sQuad(f32 size, f32 angle, const sVector4* centre);     // the corners are (+-h, +-h) with h = 0.707 * size

  sVector2 mCorner[4];
};

#endif
