// The unit holds the particle sets (a texture and a draw device each, the definitions drawn through them) and
// the draw calls that go to GX.
#include "game/tequila.h"
#include "game/tequilaCalls.h"
#include "game/tequilaFile.h"
#include "game/tequilaAlloc.h"
#include "game/cTequilaTexture.h"
#include "game/cParticleInterface.h"
#include "game/cTequilaVertexBuffer.h"
#include "game/sVector4.h"
#include "game/sLockedCache.h"
#include "revolution/OS.h"
#include "game/gx_fifo.h"
#include "revolution/GX.h"
#include "game/tequilaParticleSet.h"

static inline sLockedCache* lockedCache() {
    return (sLockedCache*)OS_CACHE_BASE;
}

struct sTequilaQuad;
extern "C" {
char* strcpy(char* dst, const char* src);
int stricmp(const char* a, const char* b);
unsigned long strlen(const char*);
void tequilaDrawQuad(sTequilaNodeList*, sTequilaQuad*);
}

extern cParticleInterface* gParticleInterface;

u32 gTequilaFogColour = 0xFFFFFFFF;          // the fog colour as a word (tequilaDrawState)

// A sprite as the engine collects it: its centre, two half extents, the texture rectangle (u0 v0 u1 v1) and the colour (RGBA)
struct sTequilaQuad {
  sVector4 mCentre;
  sVector4 mExtentA;
  sVector4 mExtentB;
  f32 mUv[4];
  u32 mColour;                 // the alpha is the last byte
};

static inline void writeVertex(f32 x, f32 y, f32 z, u32 colour, f32 u, f32 v) {
    gGxFifo.f = x;
    gGxFifo.f = y;
    gGxFifo.f = z;
    gGxFifo.ui = colour;
    gGxFifo.f = u;
    gGxFifo.f = v;
}

typedef __vec2x32float__ f32x2;

// a float pair to the write-gather pipe; volatile: the pipe is the GPU's
// FIFO port, so every store has to happen
static inline void writePair(f32x2 pair) {
    *(volatile f32x2*)&gGxFifo = pair;
}

// a vertex's z through a getter's named local
static inline f32 vertexZ(const sTequilaStripVertex& vertex) {
    f32 z = vertex.mPosition[2];
    return z;
}

// a strip vertex to the pipe as float pairs
static inline void writeVertexPairs(const sTequilaStripVertex& vertex) {
    f32x2 xy = psLoadPairVec(vertex.mPosition);
    f32 z = vertexZ(vertex);
    u32 colour = vertex.mColour;
    f32x2 uv = psLoadPairVec(vertex.mUv);
    writePair(xy);
    gGxFifo.f = z;
    gGxFifo.ui = colour;
    writePair(uv);
}

static inline void writeVertex(const sTequilaStripVertex& vertex) {
    writeVertex(vertex.mPosition[0], vertex.mPosition[1], vertex.mPosition[2], vertex.mColour, vertex.mUv[0], vertex.mUv[1]);
}

sTequilaNodeList* gTequilaNodeSetList;              // the sets, newest first
sTequilaNodeList* gTequilaDefaultNodeSet;              // the set made last
sTequilaNodeList* gTequilaDrawSet;              // the set the next draw call goes to
int gTequilaDrawSetQuads;                       // 1 when that set draws quads

extern "C" {

// value held to low .. high
static inline f32 clampFade(f32 value, f32 low, f32 high) {
    f32 t = high - value;
    if (t < 0.0f) {
        value = high;
    }
    t = value - low;
    if (t < 0.0f) {
        value = low;
    }
    return value;
}

void tequilaFadeColourByDistance(f32 distance, u8* colour, int flag) {
    sLockedCache* cache = lockedCache();
    f32 end = cache->mFadeEnd;
    f32 rate = cache->mFadeRate;
    if (distance < end) {
        f32 fade = rate * (end - distance);
        f32 amount = clampFade(fade, 0.0f, 1.0f);
        if (flag) {
            psScaleColourRgb(colour, 1.0f - amount);
        } else {
            psScaleByteU8(colour + 3, 1.0f - amount);
        }
    }
}

void tequilaResetSets() {
    tequilaFreeSets();
    sTequilaNodeList* set = (sTequilaNodeList*)sTequilaAllocated::operator new(sizeof(sTequilaNodeList));
    if (set) {
        set->mpDevice = 0;
        set->mBufferLocked = 0;
        set->mBufferSize = 0;
        set->mVertexCount = 0;
        set->mPendingCount = 0;
        set->mbVisible = 1;
        set->mpNext = 0;
        set->mpFirst = 0;
        set->mpLast = 0;
        set->mpIter = 0;
    }
    gTequilaDefaultNodeSet = set;
    if (set) {
        set->mpTexture = 0;
        strcpy(gTequilaDefaultNodeSet->mName, "***DUMMY***");
        strcpy(gTequilaDefaultNodeSet->mFileName, "***DUMMY***");
        gTequilaDefaultNodeSet->mpNext = gTequilaNodeSetList;
        gTequilaNodeSetList = gTequilaDefaultNodeSet;
        tequilaEnsureSetDevice(gTequilaDefaultNodeSet);
    }
}

void tequilaFreeSets() {
    sTequilaNodeList* set = gTequilaNodeSetList;
    while (set) {
        if (set->mBufferLocked && set->mpDevice) {
            set->mpDevice->unlock();
        }
        gParticleInterface->destroyVertexBuffer(set->mpDevice);
        gParticleInterface->destroyTexture(set->mpTexture);
        sTequilaNodeList* next = set->mpNext;
        if (set) {
            tequilaFree(set);
        }
        set = next;
    }
    gTequilaNodeSetList = 0;
    gTequilaDefaultNodeSet = 0;
}

sTequilaNodeList* tequilaFindOrCreateSet(const char* name, int mode) {
    sTequilaNodeList* set = gTequilaNodeSetList;
    while (set) {
        if (stricmp(name, set->mName) == 0 && mode == set->mBlendMode) {
            break;
        }
        set = set->mpNext;
    }
    if (set) {
        return set;
    }
    set = (sTequilaNodeList*)sTequilaAllocated::operator new(sizeof(sTequilaNodeList));
    if (set) {
        set->mpDevice = 0;
        set->mBufferLocked = 0;
        set->mBufferSize = 0;
        set->mVertexCount = 0;
        set->mPendingCount = 0;
        set->mbVisible = 1;
        set->mpNext = 0;
        set->mpFirst = 0;
        set->mpLast = 0;
        set->mpIter = 0;
    }
    if (set) {
        set->mBlendMode = mode;
        set->mpTexture = gParticleInterface->createTexture(name);
        strcpy(set->mName, name);
        // the file name after the last backslash
        int i;
        for (i = strlen(name) - 1; i >= 0; i--) {
            if (name[i] == '\\') {
                break;
            }
        }
        strcpy(set->mFileName, &name[i + 1]);
        set->mpNext = gTequilaNodeSetList;
        gTequilaNodeSetList = set;
        tequilaEnsureSetDevice(set);
    }
    return set;
}

void tequilaFlushSet(sTequilaNodeList* set) {
    if (set->mPendingCount > 0 && set->mpTexture && set->mpDevice) {
        if (set->mpDevice->canDraw()) {
            if (set->mBufferLocked) {
                set->mpDevice->unlock();
                set->mBufferLocked = 0;
            }
            tequilaApplySetBlendMode(set);
            if (set->mpTexture) {
                set->mpTexture->bind();
                set->mpDevice->setDrawCount(set->mPendingCount);
            }
            if (set->mpTexture) {
                set->mpDevice->drawBuffer();
            }
            set->mPendingCount = 0;
        }
    }
}

void tequilaFlushAllSets() {
    for (sTequilaNodeList* set = gTequilaNodeSetList; set; set = set->mpNext) {
        if (set->mpDevice && set->mPendingCount > 0 && set->mpTexture) {
            if (set->mBufferLocked) {
                set->mpDevice->unlock();
                set->mBufferLocked = 0;
            }
            tequilaApplySetBlendMode(set);
            if (set->mpTexture) {
                set->mpTexture->bind();
                set->mpDevice->setDrawCount(set->mPendingCount);
            }
            if (set->mpTexture) {
                set->mpDevice->drawBuffer();
            }
            set->mPendingCount = 0;
        }
    }
}

void tequilaEnsureSetDevice(sTequilaNodeList* set) {
    if (!set->mpDevice) {
        int size = gParticleInterface->getVertexBufferSize();
        set->mpDevice = gParticleInterface->createVertexBuffer(size);
        set->mBufferSize = size;
        set->mBufferLocked = 0;
    }
}

void tequilaDrawQuad(sTequilaNodeList* set, sTequilaQuad* quad) {
    u32 colour = quad->mColour;
    tequilaFadeColourByDistance(quad->mCentre.y, (u8*)&colour, set->mBlendMode == 1);
    u32 faded = colour;
    if (set->mBlendMode != 1) {
        sLockedCache* cache = lockedCache();
        f32 depth = psPlaneDepthZw(&quad->mCentre, &cache->mViewPlane[0], &cache->mViewPlane[2]);
        f32 start = cache->mFadeStartDepth;
        f32 far = cache->mFarDepth;
        if (depth > far || depth < -4.0f) {
            return;
        }
        if (depth >= start) {
            f32 alpha = psLoadU8DepthFade((u8*)&quad->mColour + 3, cache->mDepthFadeRate, far, depth);
            if (alpha <= 0.0f) {
                return;
            }
            psStoreU8(&cache->mAlphaByte, alpha);
            faded = (faded & 0xFFFFFF00) | cache->mAlphaByte;
        }
    } else if ((faded >> 8) == 0) {
        return;
    }
    psQuadToFifo(quad, faded);
    lockedCache()->mVerticesWritten += 4;
    if (lockedCache()->mVerticesWritten >= lockedCache()->mVertexCount) {
        tequilaEndQuadDrawCall();
        tequilaOpenQuadDrawCall(set, lockedCache()->mVertexCount);
    }
}

// the two kept strip vertices to the pipe again, the older first.
// The index is read once (the pipe stores would kill a second read), and each vertex goes through a named reference.
static inline void writeKeptStripPair(sLockedCache* cache) {
    u32 next = cache->mStripNext;
    const sTequilaStripVertex& older = cache->mStrip[next];
    writeVertexPairs(older);
    const sTequilaStripVertex& newer = cache->mStrip[next == 0];
    writeVertexPairs(newer);
}

// writeVertexPairs' uv through psLoadPairVec
void tequilaAddStripVertex(sTequilaNodeList* set, sTequilaStripVertex* vertex) {
    f32 start;
    u32 colour = vertex->mColour;
    tequilaFadeColourByDistance(vertex->mPosition[1], (u8*)&colour, set->mBlendMode == 1);
    u32 faded = colour;
    if (set->mBlendMode != 1) {
        sLockedCache* cache = lockedCache();
        f32 depth = psPlaneDepth(vertex, &cache->mViewPlane[0], &cache->mViewPlane[2]);
        f32 far = cache->mFarDepth;
        start = cache->mFadeStartDepth;
        if (depth > far || depth < 0.0f) {
            faded = 0;
        } else if (depth >= start) {
            f32 alpha = psLoadU8DepthFade((u8*)&vertex->mColour + 3, cache->mDepthFadeRate, far, depth);
            if (alpha <= 0.0f) {
                faded = 0;
            } else {
                psStoreU8(&cache->mAlphaByte, alpha);
                faded = (faded & 0xFFFFFF00) | cache->mAlphaByte;
            }
        }
    }
    sLockedCache* cache = lockedCache();
    f32x2 xy = psLoadPairVec(vertex->mPosition);
    f32 z = vertexZ(*vertex);
    f32x2 uv = psLoadPairVec(vertex->mUv);
    sTequilaStripVertex* kept = &cache->mStrip[cache->mStripNext];
    cache->mStripNext = (cache->mStripNext + 1) & 1;
    psStorePairVec(kept->mPosition, xy);
    kept->mPosition[2] = z;
    kept->mColour = faded;
    psStorePairVec(kept->mUv, uv);
    writePair(xy);
    gGxFifo.f = z;
    gGxFifo.ui = faded;
    writePair(uv);
    cache->mVerticesWritten++;
    if (cache->mVerticesWritten >= cache->mVertexCount) {
        tequilaEndStripDrawCall();
        tequilaOpenStripDrawCall(set, cache->mVertexCount);
        writeKeptStripPair(cache);
        cache->mVerticesWritten += 2;
    }
}

void tequilaSetAppendNode(sTequilaNodeList* set, cTequilaNode* node) {
    cTequilaNode* last = set->mpLast;
    if (!last) {
        set->mpLast = node;
        set->mpFirst = node;
        node->mpSetPrev = 0;
        node->mpSetNext = 0;
    } else {
        last->mpSetNext = node;
        node->mpSetPrev = set->mpLast;
        set->mpLast = node;
    }
}

void tequilaSetUnlinkNode(sTequilaNodeList* set, cTequilaNode* node) {
    if (!node->mpSetPrev) {
        set->mpFirst = node->mpSetNext;
    } else {
        node->mpSetPrev->mpSetNext = node->mpSetNext;
    }
    if (!node->mpSetNext) {
        set->mpLast = node->mpSetPrev;
    } else {
        node->mpSetNext->mpSetPrev = node->mpSetPrev;
    }
    node->mpSetPrev = 0;
    node->mpSetNext = 0;
}

void tequilaBeginDrawCall(sTequilaNodeList* set, int quads, int count) {
    if (!gTequilaDrawSet) {
        if (quads) {
            tequilaOpenQuadDrawCall(set, count);
        } else {
            tequilaOpenStripDrawCall(set, count);
        }
        gTequilaDrawSetQuads = quads;
        lockedCache()->mVerticesWritten = 0;
        gTequilaDrawSet = set;
    } else if (gTequilaDrawSet != set || gTequilaDrawSetQuads != quads) {
        if (gTequilaDrawSetQuads) {
            tequilaEndQuadDrawCall();
        } else {
            tequilaEndStripDrawCall();
        }
        if (quads) {
            tequilaOpenQuadDrawCall(set, count);
        } else {
            tequilaOpenStripDrawCall(set, count);
        }
        gTequilaDrawSet = set;
        gTequilaDrawSetQuads = quads;
    }
}

void tequilaApplySetBlendMode(sTequilaNodeList* set) {
    int mode = set->mBlendMode;
    if (mode == 1) {
        gParticleInterface->setAdditiveBlend();
    } else if ((u32)(mode - 2) <= 1) {
        gParticleInterface->setAlphaBlend();
    } else if (mode == 4) {
        gParticleInterface->applyEffectMode(mode - 4);
    }
}

void tequilaOpenStripDrawCall(sTequilaNodeList* set, int count) {
    lockedCache()->mVertexCount = count;
    tequilaApplySetBlendMode(set);
    if (set->mpTexture) {
        set->mpTexture->bind();
    }
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, (u16)count);
    lockedCache()->mVerticesWritten = 0;
}

// uv through psLoadPairVec as the unit's other strip code, count and total as initialised locals
void tequilaEndStripDrawCall() {
    sLockedCache* cache = lockedCache();
    u32 count = cache->mVerticesWritten;
    u32 total = cache->mVertexCount;
    u32 colour;
    if (count < total) {
        u32 owed;
        u32 i;
        i = 0;
        owed = total - count;
        const sTequilaStripVertex& last = cache->mStrip[cache->mStripNext == 0];
        colour = (last.mColour << 8) | (last.mColour >> 24);
        f32x2 xy = psLoadPairVec(last.mPosition);
        f32 z = vertexZ(last);
        f32x2 uv = psLoadPairVec(last.mUv);
        for (; i < owed; i++) {
            writePair(xy);
            gGxFifo.f = z;
            gGxFifo.ui = colour;
            writePair(uv);
        }
    }
    cache->mVerticesWritten = 0;
}

void tequilaOpenQuadDrawCall(sTequilaNodeList* set, int count) {
    lockedCache()->mVertexCount = count;
    tequilaApplySetBlendMode(set);
    if (set->mpTexture) {
        set->mpTexture->bind();
    }
    GXBegin(GX_QUADS, GX_VTXFMT6, (u16)count);
    lockedCache()->mVerticesWritten = 0;
}

void tequilaEndQuadDrawCall() {
    sLockedCache* cache = lockedCache();
    u32 count = cache->mVerticesWritten;
    u32 total = cache->mVertexCount;
    if (count < total) {
        f32 zero = 0.0f;
        f32x2 pair = psSplatPairMerged(zero);
        u32 owed = total - count;
        for (u32 i = 0; i < owed; i++) {
            writePair(pair);
            gGxFifo.f = zero;
            gGxFifo.ui = 0xFFFFFFFF;
            writePair(pair);
        }
    }
    cache->mVerticesWritten = 0;
}

void tequilaEndDrawCall() {
    if (gTequilaDrawSetQuads) {
        tequilaEndQuadDrawCall();
    } else {
        tequilaEndStripDrawCall();
    }
    gTequilaDrawSetQuads = 0;
    gTequilaDrawSet = 0;
}

}

sVector4 gTequilaParticleSetZeroVector(0.0f, 0.0f, 0.0f, 0.0f);
