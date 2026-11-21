// The locked cache view copy.
#include "game/gtypes.h"
#include "game/net/libc.h"
#include "revolution/OS.h"
#include "game/kuju_ps.h"
#include "game/sLockedCache.h"
#include "game/cViewer.h"

u8 gLockedCacheLoaded;

extern cViewer* gCurrentView;      // the current view

static inline void copyRow(sMatRow* d, const sMatRow* s) {
    *d = *s;
}

static inline void copyRowLo(sMatRowLo* d, const sMatRowLo* s) {
    *d = *s;
}

// The frustum by two pointer loops
void loadLockedCache() {
    cViewer* src = gCurrentView;
    sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
    gLockedCacheLoaded = 1;
    const sMatRows17& rows = *(const sMatRows17*)&src->mFrustum;
    sMatRow* rd = cache->m000.a;
    const sMatRow* rs = rows.a;
    sMatRow* re = rd + 8;
    do {
        copyRow(rd++, rs++);
    } while (rd < re);
    sMatRow* d2 = cache->m000.b;
    const sMatRow* s2 = rows.b;
    sMatRow* e2 = d2 + 6;
    do {
        copyRow(d2++, s2++);
    } while (d2 < e2);
    copyRow(&cache->m000.c[0], &rows.c[0]);
    copyRow(&cache->m000.c[1], &rows.c[1]);
    copyRow(&cache->m000.c[2], &rows.c[2]);
    memcpy(cache->m110, src->mViewMatrix, sizeof(cache->m110));
    memcpy(cache->m140, cache->m110, sizeof(cache->m140));
    f32* m = cache->m140;
    m[0] *= 0.0625f;
    m[1] *= 0.0625f;
    m[2] *= 0.0625f;
    m[4] *= 0.0625f;
    m[5] *= 0.0625f;
    m[6] *= 0.0625f;
    m[8] *= 0.0625f;
    m[9] *= 0.0625f;
    m[10] *= 0.0625f;
    const sMatRowLo* as = ((const sMatRows4*)&src->mAttach)->r;
    copyRowLo(&cache->m170.r[0], as++);
    copyRowLo(&cache->m170.r[1], as++);
    copyRowLo(&cache->m170.r[2], as++);
    copyRowLo(&cache->m170.r[3], as);
    cache->m1B0 = src->mId;
    f32* d = cache->m228;
    d[0] = 0.0625f;
    d[1] = 0.0f;
    d[2] = 0.0f;
    d[3] = 0.0f;
    d[4] = 0.0f;
    d[5] = 0.0625f;
    d[6] = 0.0f;
    d[7] = 0.0f;
    d[8] = 0.0f;
    d[9] = 0.0f;
    d[10] = 0.0625f;
    d[11] = 0.0f;
}

void clearLockedCacheLoaded() {
    gLockedCacheLoaded = 0;
}
