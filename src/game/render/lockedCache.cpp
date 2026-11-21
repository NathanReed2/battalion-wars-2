// The view state in the locked cache.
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
#include "game/cViewer.h"
#include "game/lockedCache.h"

u8 sLockedCacheViewStateLoaded;

extern cViewer* gCurrentView;              // the current view (cShoreGrids)

// the frustum's rows by two pointer loops and three rows
void lockedCacheLoadViewState() {
    cViewer* view = gCurrentView;
    sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
    sLockedCacheViewStateLoaded = 1;
    const sMatRows17& rows = *(const sMatRows17*)&view->mFrustum;
    sMatRow* d = cache->m000.a;
    const sMatRow* s = rows.a;
    sMatRow* e = d + 8;
    do {
        *d++ = *s++;
    } while (d < e);
    sMatRow* d2 = cache->m000.b;
    const sMatRow* s2 = rows.b;
    sMatRow* e2 = d2 + 6;
    do {
        *d2++ = *s2++;
    } while (d2 < e2);
    cache->m000.c[0] = rows.c[0];
    cache->m000.c[1] = rows.c[1];
    cache->m000.c[2] = rows.c[2];
    memcpy(cache->m110, view->mViewMatrix, sizeof(cache->m110));
    sCacheViewBlock* block = (sCacheViewBlock*)cache->m140;
    block->matrices = *(const sMatRows4*)&view->mAttach;
    block->mViewNumber = view->mId;
    block->mZoomInverse = view->mZoomInverse;
    block->m190 = *(const sMatRow*)view->mPlane;
    block->mOne = 1.0f;
    for (int i = 0; i < 10; i++) {
        cache->mFormats[i] = kVertexFormats[i];
    }
    cache->mClearedBonesLow = 0;
    cache->mClearedBonesHigh = 0;
}

void lockedCacheClearViewStateFlag() {
    sLockedCacheViewStateLoaded = 0;
}
