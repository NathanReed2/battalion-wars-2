// TEV stage 0's colour and alpha inputs through the GX state cache: GXSetTevColorIn / GXSetTevAlphaIn only when the packed
// inputs changed.
#ifndef GAME_GXTEVCACHE_H
#define GAME_GXTEVCACHE_H

#include "game/sGraphicsState.h"

// The including file declares GXSetTevColorIn / GXSetTevAlphaIn first.

static inline void setTevColorIn(u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[0].mTevColorIn != packed) {
        gGraphicsState.mStage[0].mTevColorIn = packed;
        GXSetTevColorIn(GX_TEVSTAGE0, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[0].mTevAlphaIn != packed) {
        gGraphicsState.mStage[0].mTevAlphaIn = packed;
        GXSetTevAlphaIn(GX_TEVSTAGE0, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

#endif
