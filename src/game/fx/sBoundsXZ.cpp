// Ground-plane rectangle (sBoundsXZ): growing it over points.
#include "game/sBoundsXZ.h"

extern sVectorXZ kVector2Zero;      // the point the global rectangle starts

// the unit rectangle (0, 0) - (1, 1); the decals' texture corners (cPlayerAim, cExplosion)
extern const f32 kDecalTexCorners[4] = {0.0f, 0.0f, 1.0f, 1.0f};
sBoundsXZ gBoundsXZAtOrigin(kVector2Zero);

void boundsXZGrowOverPoints(sBoundsXZ* bounds, const sVectorXZ* points, int count) {
    for (; count != 0; --count) {
        if (bounds->mMin.x > points->x) {
            bounds->mMin.x = points->x;
        }
        if (bounds->mMax.x < points->x) {
            bounds->mMax.x = points->x;
        }
        if (bounds->mMin.z > points->z) {
            bounds->mMin.z = points->z;
        }
        if (bounds->mMax.z < points->z) {
            bounds->mMax.z = points->z;
        }
        ++points;
    }
}

void boundsXZSetFromPoints(sBoundsXZ* bounds, const sVectorXZ* points, int count) {
    bounds->mMin.x = bounds->mMax.x = points->x;
    bounds->mMin.z = bounds->mMax.z = points->z;
    boundsXZGrowOverPoints(bounds, points + 1, count - 1);
}

void boundsXZGrowOverVector4Points(sBoundsXZ* bounds, const sVector4* points, int count) {
    for (; count != 0; --count) {
        if (bounds->mMin.x > points->x) {
            bounds->mMin.x = points->x;
        }
        if (bounds->mMax.x < points->x) {
            bounds->mMax.x = points->x;
        }
        if (bounds->mMin.z > points->z) {
            bounds->mMin.z = points->z;
        }
        if (bounds->mMax.z < points->z) {
            bounds->mMax.z = points->z;
        }
        ++points;
    }
}

void boundsXZSetFromVector4Points(sBoundsXZ* bounds, const sVector4* points, int count) {
    bounds->mMin.x = bounds->mMax.x = points->x;
    bounds->mMin.z = bounds->mMax.z = points->z;
    boundsXZGrowOverVector4Points(bounds, points + 1, count - 1);
}
