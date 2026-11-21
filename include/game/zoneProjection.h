// What cCoastZone's coastZoneProjectPosition and cNogoHintZone's nogoZoneProjectPosition share: the tile grid calls and the direction average.
#ifndef GAME_ZONEPROJECTION_H
#define GAME_ZONEPROJECTION_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sTileRef.h"
#include "game/cTileGrid.h"
#include "game/fastSqrt.h"

class cPathWorldQuery;

extern "C" {
sTileRef pathGridGetTileAtPosition(cTileGrid* grid, const sVector4* position);
void tileGridGetTileMiddle(cTileGrid* grid, sVector4* out, const sTileRef* tile, int adjust);
sTileRef tileGridSearchLineForTile(cTileGrid* grid, cPathWorldQuery* query, const sVector4* a, const sVector4* b, f32 value);
}

// xyz divided by n (to 0 when n is not above 1e-6); w is kept
static inline void divideXyz(sVector4& v, f32 n) {
    if (n > 1e-6f) {
        f32 scale = 1.0f / n;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// xyz scaled to length 1
static inline void normalizeXyz(sVector4& v) {
    divideXyz(v, fastSqrt(psLengthSq3(&v)));
}

#endif
