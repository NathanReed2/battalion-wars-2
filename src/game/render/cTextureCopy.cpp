// The draw-sync check and cTextureCopy, the render target's copy of the EFB into a texture, with the texture format
// helpers it uses.
#include "game/texture_layer_calls.h"
#include "game/skinning_calls.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/gamefile_calls.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTextureCopy.h"
#include "game/cTextureGroup.h"
#include "game/cTextureCacheARAM.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/libc.h"
#include "game/net/cArmyTextureFilter.h"
#include "game/sLockedCache.h"
#include "revolution/OS.h"
#include "revolution/GX.h"
#include "game/sMeshVertices.h"
#include "game/textureLayer.h"
#include "game/video.h"

volatile u16 gDrawSyncToken = 1;                // the draw-sync token the next GXSetDrawSync sets; volatile with gLastDrawSync: gxHasDrawSyncPassed and
                                                // videoInit compare them with GXReadDrawSync's token, which the GPU advances
volatile u16 gLastDrawSync;                      // the last token GXReadDrawSync returned

int gxHasDrawSyncPassed(u16 token) {
    u32 sync = GXReadDrawSync();
    gLastDrawSync = sync;
    if (gDrawSyncToken >= sync) {
        return token <= gLastDrawSync || token > gDrawSyncToken;
    }
    return token > gDrawSyncToken && token <= gLastDrawSync;
}

// the object with the vtable (the render target's viewport and data: cTextureRenderTarget embeds it)
cTextureCopy::cTextureCopy() {
    mbUseCurrentCopyFilter = 0;
    mX = 0;
    mY = 0;
    mWidth = 0;
    mHeight = 0;
    mpData = 0;
    mCopyWidth = 0;
    mCopyHeight = 0;
    mCopyFormat = 1;
    mEnabled = 0;
}

cTextureCopy::~cTextureCopy() {
}

void cTextureCopy::setCopyRect(s32 x, s32 y, s32 width, s32 height) {
    mX = x;
    mY = y;
    mWidth = width;
    mHeight = height;
}

void cTextureCopy::setCopyTexture(sTexture* texture) {
    setCopyDestination(textureGetTexels(texture), texture->mWidth, texture->mHeight, texture->mFormat);
}

void cTextureCopy::setCopyDestination(void* data, u32 width, u32 height, u32 format) {
    int unsupported = 0;
    if (!textureIsFormatSupported(format)) {
        unsupported = 1;
    }
    if (unsupported) {
        mCopyFormat = format;
        mpData = 0;
        mCopyWidth = 0;
        mCopyHeight = 0;
    } else {
        mpData = data;
        mCopyFormat = format;
        mCopyWidth = width;
        mCopyHeight = height;
    }
}

void cTextureCopy::setUseCurrentCopyFilter(int enabled) {
    mbUseCurrentCopyFilter = enabled;
}

// the halves doubled by shifts
// copies the render target to its texels (EFB to texture), then syncs and invalidates by flags
int cTextureCopy::copyToTexture(u32 clear, u32 pixModeSync, u32 invalidate) {
    if ((mCopyWidth << 1) == mWidth && (mCopyHeight << 1) == mHeight) {
        mEnabled = 1;
    } else {
        mEnabled = 0;
    }
    if (mbUseCurrentCopyFilter == 0) {
        GXSetCopyFilter(0, 0, 0, 0);
    }
    GXSetTexCopySrc(mX, mY, mWidth, mHeight);
    GXSetTexCopyDst(mCopyWidth, mCopyHeight, (GXTexFmt)mCopyFormat, mEnabled);
    GXCopyTex(mpData, clear);
    gxSyncAndInvalidateTextures(pixModeSync, invalidate);
    if (mbUseCurrentCopyFilter == 0) {
        GXRenderModeObj* mode = gRenderMode;
        GXSetCopyFilter(mode->aa, mode->sample_pattern, 1, mode->vfilter);
    }
    return 1;
}

void gxSyncAndInvalidateTextures(int pixModeSync, int invalidate) {
    if (pixModeSync) {
        GXPixModeSync();
    }
    if (invalidate) {
        GXInvalidateTexAll();
    }
}

int textureIsFormatSupported(int format) {
    switch (format) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
    case 17: case 19: case 22: case 32: case 34: case 35:
    case 39: case 40: case 41: case 42: case 43: case 44:
    case 48: case 57: case 58: case 60:
        return 1;
    }
    return 0;
}

int textureFindBlockHeight(int bitsPerTexel) {
    switch (bitsPerTexel) {
    case 4:
        return 8;
    case 8:
    case 16:
    case 32:
        return 4;
    }
    return 0;
}

int textureFindBlockWidth(int bitsPerTexel) {
    switch (bitsPerTexel) {
    case 4:
    case 8:
        return 8;
    case 16:
    case 32:
        return 4;
    }
    return 0;
}

int textureFindBlockBytes(int bitsPerTexel) {
    switch (bitsPerTexel) {
    case 4:
    case 8:
    case 16:
        return 0x20;
    case 32:
        return 0x40;
    }
    return 0;
}
