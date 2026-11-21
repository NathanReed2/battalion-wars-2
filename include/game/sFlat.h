// A position or direction on the ground (x, z), with the vector library's operators (unitSteering).
#ifndef GAME_SFLAT_H
#define GAME_SFLAT_H

#include "game/gtypes.h"

struct sFlat {
  f32 x;
  f32 z;
    void set(f32 px, f32 pz) {
        x = px;
        z = pz;
    }
    sFlat operator*(f32 s) const {
        sFlat r;
        r.x = x * s;
        r.z = z * s;
        return r;
    }
    sFlat operator+(const sFlat& o) const {
        sFlat r;
        r.x = x + o.x;
        r.z = z + o.z;
        return r;
    }
    sFlat operator-(const sFlat& o) const {
        sFlat r;
        r.x = x - o.x;
        r.z = z - o.z;
        return r;
    }
};

#endif
