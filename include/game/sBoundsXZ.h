// A rectangle in the ground plane given by its two corners, grown over lists of points.
#ifndef GAME_SBOUNDSXZ_H
#define GAME_SBOUNDSXZ_H

#include "game/sVectorXZ.h"
#include "game/sVector4.h"

struct sBoundsXZ {
    sBoundsXZ() {}
    // builds the global one from a point (min = max = point)
    sBoundsXZ(const sVectorXZ& point) {
        mMin.z = point.z;
        f32 x = point.x;
        mMin.x = x;
        mMax.x = x;
        mMax.z = point.z;
    }

  sVectorXZ mMin;
  sVectorXZ mMax;
};

extern "C" {
void boundsXZGrowOverPoints(sBoundsXZ* bounds, const sVectorXZ* points, int count);
void boundsXZSetFromPoints(sBoundsXZ* bounds, const sVectorXZ* points, int count);
void boundsXZGrowOverVector4Points(sBoundsXZ* bounds, const sVector4* points, int count);
void boundsXZSetFromVector4Points(sBoundsXZ* bounds, const sVector4* points, int count);
}

#endif
