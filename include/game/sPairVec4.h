// A vector copied in and out by float pairs (psCopyVec4).
#ifndef GAME_SPAIRVEC4_H
#define GAME_SPAIRVEC4_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"

struct sPairVec4 {
    f32 x, y, z, w;
    sPairVec4() {}
    sPairVec4(const sVector4& v) { psCopyVec4(this, &v); }
    sPairVec4& operator=(const sVector4& v) {
        psCopyVec4(this, &v);
        return *this;
    }
};

// v copied into d by float pairs
inline void copyPairs(sVector4* d, const sVector4& v) {
    psCopyVec4(d, &v);
}

#endif
