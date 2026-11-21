// The view frustum (cRenderTarget).
#ifndef GAME_CFRUSTUM_H
#define GAME_CFRUSTUM_H

#include "game/gtypes.h"
#include "game/kuju_ps.h"

// four floats assigned as two float pairs (the game's vector assignment, as sMatRow)
struct sFrustumVec {
    f32 v[4];
    sFrustumVec& operator=(const sFrustumVec& other) {
        psCopyVec4(this, &other);
        return *this;
    }
};

// a plane (normal, distance) and the six of a frustum, classes of their own
struct sFrustumPlane {
    sFrustumVec r;
};
struct sFrustumPlanes {
    sFrustumPlane p[6];
};

class cFrustum {
public:
    cFrustum();                         // mMin (-1, -1, -1, 1), mMax (1, 1, 1, 1)
    ~cFrustum();                        // (nothing to free)

    // (x, y, z, w) each; the constructor sets only mMin and mMax (eight stores)
  sFrustumVec mCorners[8];    // 0-3 the near points, 4-7 the far points
  sFrustumPlanes mPlanes;
  sFrustumVec mMin;
  sFrustumVec mMax;
  sFrustumVec mBoundingSphere;
};

#endif
