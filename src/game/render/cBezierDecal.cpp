// Engine support code: the chain of display objects with their pool, the bezier decals, and the pool of 0x14-byte
// entries.
#include "game/cFreelist.h"
#include "game/cBezierDecal.h"
#include "game/cFlatDecal.h"
#include "game/net/cBackgroundThread.h"
#include "game/net/os_types.h"
#include <stdio.h>
#include <string.h>
#include "game/net/placement_new.h"
#include "game/kuju_ps.h"
#include "game/engine_unit_calls.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "revolution/VI.h"
#include "game/sHeapArena.h"
#include "game/engine_core_calls.h"
#include "game/sSprite.h"
#include "game/sFreelistSlot.h"
#include "game/sGraphicsState.h"
#include "game/cViewer.h"
#include "game/cTerrainPatch.h"
#include "game/sVector4.h"
#include "game/sVector2.h"
#include "game/sBoundsXZ.h"
#include "game/sQuad.h"
#include "game/sTextLayout.h"
#include "game/cWorld.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "game/drawState.h"
#include "game/cBatchArrayPool.h"
#include "game/cShoreGrids.h"
#include "game/video.h"
#include "game/cLog.h"

extern "C" {
void* memset(void*, int, unsigned long);
struct sSpriteBasetype;
}

// the pool of 0x14-byte entries (a 0x10-byte header and a payload): init / exit callbacks run on the payload
struct sBezierDecalPoolEntry {
  sBezierDecalPoolEntry* mpNext;           // next free entry
  u32 mStamp;                 // frame the entry was given back
  int mState;                // 0 free, 1 in use, 2 its release is queued
  void* mpUsed;               // set while the payload is in use
  u32 mPayload;
};

// a pool of T
template <class T> struct cDeferredReleasePool {
    cDeferredReleasePool();
    ~cDeferredReleasePool();
  T* mpEntries;
  u32 mCount;
  T* mpFree;
  void (*mpTake)(void*, void*);         // on the payload when the entry is taken from the free chain
  void (*mpInit)(void*, void*);
  void (*mpExit)(void*, void*, void*);
  u32 mFreeCount;
  void* mpArg;
  int mHeap;
};

// the pools of the three kinds
static cDeferredReleasePool<sBezierDecalPoolEntry> gPoolKind0;
static cDeferredReleasePool<sBezierDecalPoolEntry> gPoolKind1;
static cDeferredReleasePool<sBezierDecalPoolEntry> gPoolKind2;
extern u8 gAlphaTestMode;
extern u8 gAlphaCompareReference;
extern u32 gFrameCounter;               // frame counter

cFreelist* gBezierDecalPool;             // the pool of the objects
int gBezierDecalFreeCount;                    // objects taken from it
cDecal* gBezierDecalFirst;                 // first and last object of the chain
cDecal* gBezierDecalLast;
u32 gBezierPatchArenaStart;                    // arena: start, size, next free byte
u32 gBezierPatchArenaSize;
u32 gBezierPatchArenaNext;

extern "C" {
void entryPoolShutDown(cDeferredReleasePool<sBezierDecalPoolEntry>* pool);
void entryPoolRelease(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, u32* payload, int delay);
}

extern "C" void* objectPoolTake(u32 size) {
    void* object = freelistTake(gBezierDecalPool, 0);
    if (object) {
        gBezierDecalFreeCount--;
    }
    return object;
}

extern "C" void objectPoolReleaseDeferred(cDecal* object) {
    if (object->mStamp + 2 < gFrameCounter) {
        freelistRelease(gBezierDecalPool, object);
    } else if (!queuedCallsPush((void (*)(void*, void*))freelistReleaseSwapped, object, gBezierDecalPool, gFrameCounter + 2)) {
        freelistRelease(gBezierDecalPool, object);
    }
    gBezierDecalFreeCount++;
}

extern "C" void objectDelete(cDecal* object) {
    delete object;
}

// deletes the objects of this group
void cBezierDecal::deleteGroup() {
    u32 group = mGroup;
    cDecal* object = this;
    while (object && object->mGroup == group) {
        cDecal* next = (cDecal*)object->mpNext;
        delete object;
        object = next;
    }
}

cBezierDecal::~cBezierDecal() {
    objectReleasePayload(this);
    objectCellSlotRemove(this);
    linkedListUnlinkNode(this, &gBezierDecalFirst, &gBezierDecalLast);
}

// the objects' fades, group by group: past the group's fade start (seconds since it was made) its colour fades
// to the end (the alpha scaled for sprites of blend 2 or 3, else the rgba), past the end the group is deleted
extern f32 gVideoFrameSeconds;                    // seconds per frame
extern u32 gRetracesPerFrame;                    // frames per update

extern "C" void bezierDecalsUpdateFades() {
    cDecal* object = gBezierDecalFirst;
    while (object) {
        f32 rate = gVideoFrameSeconds * (f32)gRetracesPerFrame;
        u32 frames = gFrameCounter - object->mBorn;
        f32 age = (f32)frames * rate;
        u32 group = object->mGroup;
        cDecal* next = (cDecal*)object->mpNext;
        while (next && next->mGroup == group) {
            next = (cDecal*)next->mpNext;
        }
        if (object->mbFades && age > object->mFadeStart) {
            if (age > object->mFadeEnd) {
                object->deleteGroup();
            } else {
                f32 left = (object->mFadeEnd - age) / (object->mFadeEnd - object->mFadeStart);
                u16 alpha = (u16)(256.0f * left);
                sU8Color colour;
                switch (((sSprite*)object->mpOwner28)->mBlendStyle) {
                case 1:
                default:
                    colour.r = object->mBaseColour.r;
                    colour.g = object->mBaseColour.g;
                    colour.b = object->mBaseColour.b;
                    colour.a = (object->mBaseColour.a * alpha) >> 8;
                    break;
                case 2:
                case 3:
                    colour.r = object->mBaseColour.r;
                    colour.g = object->mBaseColour.g;
                    colour.b = object->mBaseColour.b;
                    colour.a = object->mBaseColour.a;
                    psScaleColourRgba(&colour, left);
                    break;
                }
                object->setGroupColour(&colour);
            }
        }
        object = next;
    }
}

extern "C" int objectChainDeleteOldestGroup(u32 priority) {
    cDecal* object = gBezierDecalLast;
    while (object) {
        u32 group = object->mGroup;
        if (object->mPriority <= priority) {
            while (object->mpPrev && object->mpPrev->mGroup == group) {
                object = object->mpPrev;
            }
            ((cDecal*)object)->deleteGroup();
            return 1;
        }
        while (object && object->mGroup == group) {
            object = object->mpPrev;
        }
    }
    return 0;
}

extern "C" void objectCellSlotInsert(cBezierDecal* object, s16 (*table)[4]) {
    object->mpSlot = &table[object->mCellZ % 4][object->mCellX % 4];
    object->mNextSlot = *object->mpSlot;
    *object->mpSlot = ((u8*)object - gBezierDecalPool->mpElements) / gBezierDecalPool->mElementSize;
}

extern "C" void objectCellSlotRemove(cBezierDecal* object) {
    s16 next;
    const cFreelist* pool = gBezierDecalPool;
    s16 index = ((u8*)object - pool->mpElements) / pool->mElementSize;
    s16* link = object->mpSlot;
    while ((next = *link) >= 0) {
        if (next == index) {
            *link = object->mNextSlot;
            object->mNextSlot = -1;
            object->mpSlot = 0;
            return;
        }
        link = (s16*)(pool->mpElements + pool->mElementSize * next + 0x14C);
    }
}

extern "C" void wordsCalcByteSize(u32* size, int count) {
    *size = (count * 4 + 3) & ~3;
}

extern "C" void arenaTakeWordsForSlot(u32* slot, int count) {
    u32 size = 0;
    wordsCalcByteSize(&size, count);
    if (gBezierPatchArenaNext + size < gBezierPatchArenaStart + gBezierPatchArenaSize && *slot == 0) {
        *slot = gBezierPatchArenaNext;
        gBezierPatchArenaNext += size;
    }
}

extern "C" void entryPoolClearSlot(u32* slot) {
    *slot = 0;
}

extern "C" void bezierDecalPayloadExit(cBezierDecal* object) {
    object->mpPayload = 0;
    for (int i = 4; i >= 0; i--) {
        object->mByte[i] = 0;
    }
}

// sets up the objects: the "Bezier Decal" freelist (count + 50 objects), the three kinds' entry pools (each
// payload a patch's (n + 1)^2 words, taken from one arena on first use) and that arena; 1 when the freelist was made
extern u32 gBatchArrayPatchSizes[3];                 // the patch sizes n of the three kinds (cBatchArrayPool)

extern "C" int entryPoolInit(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, u32 count, void (*take)(void*, void*), void (*init)(void*, void*),
                             void (*exit)(void*, void*, void*), void* arg, int heap);
extern "C" u32 entryPoolGetCount(cDeferredReleasePool<sBezierDecalPoolEntry>* pool);

extern "C" int bezierDecalsInit(u32 count) {
    u32 objects = count + 50;
    gBezierDecalFirst = 0;
    gBezierDecalLast = 0;
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x150, objects, 1, "Bezier Decal", 10);
    }
    gBezierDecalPool = freelist;
    entryPoolInit(&gPoolKind0, 800, (void (*)(void*, void*))arenaTakeWordsForSlot, (void (*)(void*, void*))entryPoolClearSlot,
                  (void (*)(void*, void*, void*))bezierDecalPayloadExit, (void*)((gBatchArrayPatchSizes[0] + 1) * (gBatchArrayPatchSizes[0] + 1)), 1);
    entryPoolInit(&gPoolKind1, 50, (void (*)(void*, void*))arenaTakeWordsForSlot, (void (*)(void*, void*))entryPoolClearSlot,
                  (void (*)(void*, void*, void*))bezierDecalPayloadExit, (void*)((gBatchArrayPatchSizes[1] + 1) * (gBatchArrayPatchSizes[1] + 1)), 1);
    entryPoolInit(&gPoolKind2, 50, (void (*)(void*, void*))arenaTakeWordsForSlot, (void (*)(void*, void*))entryPoolClearSlot,
                  (void (*)(void*, void*, void*))bezierDecalPayloadExit, (void*)((gBatchArrayPatchSizes[2] + 1) * (gBatchArrayPatchSizes[2] + 1)), 1);
    gBezierPatchArenaSize = 0;
    u32 size;
    wordsCalcByteSize(&size, (gBatchArrayPatchSizes[0] + 1) * (gBatchArrayPatchSizes[0] + 1));
    gBezierPatchArenaSize += size * entryPoolGetCount(&gPoolKind0);
    wordsCalcByteSize(&size, (gBatchArrayPatchSizes[1] + 1) * (gBatchArrayPatchSizes[1] + 1));
    gBezierPatchArenaSize += size * entryPoolGetCount(&gPoolKind1);
    wordsCalcByteSize(&size, (gBatchArrayPatchSizes[2] + 1) * (gBatchArrayPatchSizes[2] + 1));
    gBezierPatchArenaSize = (gBezierPatchArenaSize + size * entryPoolGetCount(&gPoolKind2) + 0x3F) & ~0x3F;
    heapAlignTop(0x40, 1, 10);
    gBezierPatchArenaStart = (u32)heapAlloc(gBezierPatchArenaSize, 1, 10);
    gBezierPatchArenaNext = gBezierPatchArenaStart;
    gBezierDecalFreeCount = count + 50;
    return gBezierDecalPool != 0;
}

// the chain's first object read through a reference: the caller then loads the head again
static inline cDecal* headOf(cDecal* const& head) { return head; }

extern "C" void objectChainShutdown() {
    while (gBezierDecalFirst) {
        delete headOf(gBezierDecalFirst);
    }
    queuedCallsRunMatching((void (*)(void*, void*))freelistReleaseSwapped, gBezierDecalPool);
    entryPoolShutDown(&gPoolKind0);
    entryPoolShutDown(&gPoolKind1);
    entryPoolShutDown(&gPoolKind2);
    if (gBezierPatchArenaStart) {
        heapReleaseNoop((void*)gBezierPatchArenaStart, gBezierPatchArenaSize, 1, 10);
    }
    gBezierPatchArenaNext = 0;
    gBezierPatchArenaStart = 0;
    gBezierPatchArenaSize = 0;
    if (gBezierDecalPool) {
        freelistForEach(gBezierDecalPool, (cFreelistVisitor)objectDelete, 0);
        queuedCallsRunMatching((void (*)(void*, void*))freelistReleaseSwapped, gBezierDecalPool);
        freelistDestroy(gBezierDecalPool, 1);
        gBezierDecalPool = 0;
    }
    gBezierDecalFirst = 0;
    gBezierDecalLast = 0;
}

extern "C" void bezierDecalClearPayload(cBezierDecal* object) {
    object->mpPayload = 0;
    for (int i = 4; i >= 0; i--) {
        object->mByte[i] = 0;
    }
}

extern int gPatchLevelArrayKind[];
extern "C" void objectReleasePayload(cBezierDecal* object) {
    if (object->mpPayload) {
        switch (gPatchLevelArrayKind[object->mKind]) {
        case 0:
            entryPoolRelease(&gPoolKind0, object->mpPayload, 0);
            break;
        case 1:
            entryPoolRelease(&gPoolKind1, object->mpPayload, 0);
            break;
        case 2:
        default:
            entryPoolRelease(&gPoolKind2, object->mpPayload, 0);
            break;
        }
        object->mpPayload = 0;
    }
}

// sets the colour of the objects of this group
void cBezierDecal::setGroupColour(const sU8Color* colour) {
    u32 group = mGroup;
    cDecal* object = this;
    while (object && object->mGroup == group) {
        cBezierDecal* decal = (cBezierDecal*)object;
        decal->mColour = *colour;
        object = object->mpNext;
    }
}

// the first object after this group
cDecal* cBezierDecal::getNextGroup() {
    u32 group = mGroup;
    cDecal* object = this;
    while (object && object->mGroup == group) {
        object = object->mpNext;
    }
    return (cDecal*)object;
}

// the texture coordinates of the object over the patch: when the patch's edge levels changed, the payload of
// the largest level's pool kind (the old one given back after 2 frames), then (level + 1)^2 s16 pairs from the object's
// control points by the patch's curve weights, each clamped to the s16 range; 1 when the payload has its array
// The four bytes are stored before the levels are read.
extern "C" {
u32* entryPoolTake(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, void* user);
}
extern const sVector4* gCurveWeightTables[10][10];    // the curve weight tables by level and step count (cBatchArrayPool)
extern const f32 kS16MaxF;                  // 32767 and -32768, the s16 range (HeightFieldShape reads them too)
extern const f32 kS16MinF;

// the larger of two levels, compared as s16
static inline int maxS16(int a, int b) {
    return (s16)a > (s16)b ? a : b;
}

// the curve weights of a side with `steps` points at this level
static inline const sVector4* curveWeights(u32 level, u32 steps) {
    const sVector4* weights = gCurveWeightTables[level][steps];
    return weights;
}

// the payload of this level's pool kind; the old one is given back after 2 frames
static inline void decalSetLevel(cBezierDecal* object, u32 level) {
    if (level != object->mKind) {
        if (object->mpPayload) {
            switch (gPatchLevelArrayKind[object->mKind]) {
            case 0:
                entryPoolRelease(&gPoolKind0, object->mpPayload, 2);
                break;
            case 1:
                entryPoolRelease(&gPoolKind1, object->mpPayload, 2);
                break;
            case 2:
            default:
                entryPoolRelease(&gPoolKind2, object->mpPayload, 2);
                break;
            }
            object->mpPayload = 0;
        }
        switch (gPatchLevelArrayKind[level]) {
        case 0:
            object->mpPayload = entryPoolTake(&gPoolKind0, object);
            break;
        case 1:
            object->mpPayload = entryPoolTake(&gPoolKind1, object);
            break;
        case 2:
        default:
            object->mpPayload = entryPoolTake(&gPoolKind2, object);
            break;
        }
        object->mKind = level;
    }
}

extern "C" int bezierDecalUpdatePatchTexCoords(cBezierDecal* object, const cTerrainPatch* patch) {
    s16* coords;
    s16 level;
    u32 col;
    if (patch->mByte104[0] != object->mByte[0] || patch->mByte104[1] != object->mByte[1] ||
        patch->mByte104[2] != object->mByte[2] || patch->mByte104[3] != object->mByte[3]) {
        object->mByte[0] = patch->mByte104[0];
        object->mByte[1] = patch->mByte104[1];
        object->mByte[2] = patch->mByte104[2];
        object->mByte[3] = patch->mByte104[3];
        level = maxS16(maxS16(maxS16(patch->mByte104[0], patch->mByte104[1]), patch->mByte104[2]), patch->mByte104[3]);
        decalSetLevel(object, level);
        u32* payload = object->mpPayload;
        if (payload) {
            coords = (s16*)payload[0];
            if (coords) {
                const sVector4* topWeights = curveWeights(level, patch->mByte104[0]);
                const sVector4* bottomWeights = curveWeights(level, patch->mByte104[2]);
                const sVector4* inner = curveWeights(level, level);
                const sVector4* leftWeights = curveWeights(level, patch->mByte104[1]);
                const sVector4* rightWeights = curveWeights(level, patch->mByte104[3]);
                u32 size = level;
                for (u32 row = 0; row < size + 1; row++) {
                    sVector4 rows[4];
                    patchSumColumnsBy3(rows, (const sVector4*)object->pad_38, &rightWeights[row], &inner[row], &leftWeights[row]);
                    const sVector4* columns;
                    if (row == 0) {
                        columns = topWeights;
                    } else if (row == level) {
                        columns = bottomWeights;
                    } else {
                        columns = inner;
                    }
                    col = 0;
                    if (size + 1 != 0) {
                        for (; col < size + 1; col++) {
                            u32 index = col + row * (object->mKind + 1);
                            sVector4 point;
                            patchCubicSumPoints(&point, rows, &columns[col]);
                            s16* out = &coords[index * 2];
                            point.x = clampInPlace(point.x, kS16MinF, kS16MaxF);
                            point.y = clampInPlace(point.y, kS16MinF, kS16MaxF);
                            out[0] = (s16)point.x;
                            out[1] = (s16)point.y;
                        }
                    }
                }
            }
        }
    }
    if (object->mpPayload) {
        switch (gPatchLevelArrayKind[object->mKind]) {
        case 0:
            entryStampFrame(object->mpPayload);
            break;
        case 1:
            entryStampFrame(object->mpPayload);
            break;
        case 2:
        default:
            entryStampFrame(object->mpPayload);
            break;
        }
    }
    return object->mpPayload[0] != 0;
}

// the objects' draw state: one colour channel (the vertex colour, unlit), one texture coordinate, one TEV stage
// (texture 0 times the vertex colour), the vertex format 6 (s16 position, colour, s16 texture coordinate in 1/4096), the view's projection
// (viewSetWaterTexMatrix), the sprites' state reset and the depth pulled in to 0.999; pass is unread
extern cViewer* gCurrentView;          // the view being drawn

extern "C" void bezierDecalsSetDrawState(int pass) {
    GXSetCurrentMtx(0);
    if (gGraphicsState.mNumChans != 1) {
        gGraphicsState.mNumChans = 1;
        GXSetNumChans(1);
    }
    if (gGraphicsState.mNumTexGens != 1) {
        gGraphicsState.mNumTexGens = 1;
        GXSetNumTexGens(1);
    }
    if (gGraphicsState.mNumTevStages != 1) {
        gGraphicsState.mNumTevStages = 1;
        GXSetNumTevStages(1);
    }
    if (gGraphicsState.mNumIndStages != 0) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    if (gGraphicsState.mStage[0].mTevOrder != 0x80000) {
        gGraphicsState.mStage[0].mTevOrder = 0x80000;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    }
    if (gGraphicsState.mTexCoordGen[0] != 0x1F47841) {
        gGraphicsState.mTexCoordGen[0] = 0x1F47841;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    }
    if (gGraphicsState.mStage[0].mTevColorIn != 0xF0A080F) {
        gGraphicsState.mStage[0].mTevColorIn = 0xF0A080F;
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    }
    if (gGraphicsState.mStage[0].mTevAlphaIn != 0x7050407) {
        gGraphicsState.mStage[0].mTevAlphaIn = 0x7050407;
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    }
    if (gGraphicsState.mStage[0].mTevColorOp != 0x200) {
        gGraphicsState.mStage[0].mTevColorOp = 0x200;
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[0].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[0].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_S16, 12);
    if (gGraphicsState.mChan[0].mCtrl != 0x8004 || gGraphicsState.mChan[2].mCtrl != 0x8004) {
        gGraphicsState.mChan[0].mCtrl = 0x8004;
        gGraphicsState.mChan[2].mCtrl = 0x8004;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    viewSetWaterTexMatrix(gCurrentView, 0x76);
    spriteResetDrawState();
    GXSetZScaleOffset(0.999f, 0.0f);
    gxResetMaterialColor();
}

extern "C" void gxResetZScaleOffsetAndAlphaCompare() {
    GXSetZScaleOffset(1.0f, 0.0f);
    if (gAlphaTestMode || gAlphaCompareReference) {
        gxSetAlphaCompareMode(0, 0);
    }
}

// draws the object: its colour times the owner's light colour
extern "C" void patchDrawDirect(void* b, void* a, u32 payload, int count, const u8* colour);

// The colour pointer is the fifth argument of patchDrawDirect, which reads the four bytes as one word
extern "C" void bezierDecalDraw(cBezierDecal* object, void* a, void* b, int) {   // callers pass a fourth word, unread
    object->mStamp = gFrameCounter;
    if (!(object->mFlags & 1)) {
        bezierDecalUpdatePatchTexCoords(object, (cTerrainPatch*)b);
        u32* payload = object->mpPayload;
        if (payload && payload[0]) {
            sU8Color colour = object->mColour;
            psModulateColourPairs(colour, (u8*)object->mpOwner28 + 0x34);
            patchDrawDirect(b, a, object->mpPayload[0], 4, &colour.r);
        }
    }
}

// the same, behind a jump
extern "C" void bezierDecalDrawPatch(cBezierDecal* object, void* a, void* b, int d) {
    bezierDecalDraw(object, a, b, d);
}

extern "C" {
void entryPoolBuildFreeChain(cDeferredReleasePool<sBezierDecalPoolEntry>* pool);
void entryPoolReset(cDeferredReleasePool<sBezierDecalPoolEntry>* pool);
void entryPoolPushFree(sBezierDecalPoolEntry* entry, cDeferredReleasePool<sBezierDecalPoolEntry>* pool);
}

// a decal laid piece by piece over the ground: one object per 16 x 16 patch under the quad (the patches its
// four edges do not all clear, inside the 64 x 64 grid of chunks, 4 x 4 patches each), each a 4 x 4 grid of control
// points with the texture coordinates of the quad's corner nearest to the point and its two neighbours, weighted by the
// point's place in their triangle (in 1/4096); the objects make one group, filed in their chunk's slot table. Waits for
// 50 free objects first (deleting older groups of at most the priority); the last object made, or null
int sQuadCornerNext[4] = {1, 3, 0, 2};         // corner k's neighbour along the edge after it (0 -> 2 -> 3 -> 1)
int sQuadCornerPrev[4] = {2, 0, 3, 1};         // and before it

// a line of the quad's outline: a x + c z = d
struct sEdgeLine {
  f32 a;
  f32 d;
  f32 c;
};

// the 2-D operators of the decal pieces: each result is a local of its own, returned by value
static inline sVector2 operator+(const sVector2& a, const sVector2& b) {
    sVector2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}
static inline sVector2 operator-(const sVector2& a, const sVector2& b) {
    sVector2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}
static inline sVector2 operator*(const sVector2& v, f32 s) {
    sVector2 r;
    r.x = v.x * s;
    r.y = v.y * s;
    return r;
}
static inline f32 lengthSq(sVector2 v) {
    return v.x * v.x + v.y * v.y;
}
static inline f32 cross(const sVector2& a, const sVector2& b) {
    return a.x * b.y - a.y * b.x;
}
static inline sEdgeLine operator-(const sEdgeLine& e) {
    sEdgeLine r;
    r.a = -e.a;
    r.d = -e.d;
    r.c = -e.c;
    return r;
}

// the line through p and q, its normal turned away from the centre
static inline void setEdge(sEdgeLine& e, const sVector2& p, const sVector2& q, const sVector2& centre) {
    e.a = p.y - q.y;
    e.c = q.x - p.x;
    e.d = e.a * p.x + e.c * p.y;
    if (centre.x * e.a + centre.y * e.c > e.d) {
        sEdgeLine n = -e;
        e.a = n.a;
        e.d = n.d;
        e.c = n.c;
    }
}

extern u16 gSpriteFlagMask;                    // sprite flag mask (sSprite)

// a * s into d, a read through a reference
static inline void scaleTo(sVector4* d, const sVector4& a, f32 s) {
    psScaleVec4(d, &a, s);
}
// the vector (xy, zw) * s by value
template <class V> static inline V scaledPairs(f32 xy, f32 zw, f32 s) {
    V t;
    psStoreVec4Pairs(&t, psScalePair(xy, s), psScalePair(zw, s));
    V r = t;
    return r;
}
// a * s, both pairs loaded first
template <class V> static inline V scaledLoadedFirst(const V& a, f32 s) {
    return scaledPairs<V>(psLoadPair(&a.x), psLoadPair(&a.z), s);
}
// the weights of p in the triangle origin, nearest, after (barycentric, by the cross products)
static inline void triangleWeights(f32* weights, const sVector2& p, const sVector2& origin, const sVector2& nearest, const sVector2& after) {
    sVector2 toNearest = nearest - origin;
    sVector2 toAfter = after - origin;
    f32 inverse = 1.0f / cross(toNearest, toAfter);
    sVector2 toPoint = p - origin;
    weights[2] = inverse * (toPoint.y * toNearest.x - toPoint.x * toNearest.y);   // cross(toNearest, toPoint), each product's operands turned
    weights[1] = inverse * cross(toPoint, toAfter);
    weights[0] = 1.0f - (weights[1] + weights[2]);
}
extern "C" int bezierDecalCreateOnGround(void* owner, cWorld* world, u32 sprite, const sQuad* quad, const void* colour, u8 flags) {
    cBezierDecal* last = 0;
    sSprite* spr = (sSprite*)spriteFromIndex(sprite);
    const sTextRect* rect = (const sTextRect*)colour;
    sEdgeLine edges[4];
    sVector4 uvs[4];
    uvs[0].x = uvs[2].x = rect->mMin.x;
    uvs[0].y = uvs[1].y = rect->mMax.y;
    uvs[1].x = uvs[3].x = rect->mMax.x;
    uvs[2].y = uvs[3].y = rect->mMin.y;
    uvs[3].z = uvs[3].w = 0.0f;
    uvs[2].z = uvs[2].w = 0.0f;
    uvs[1].z = uvs[1].w = 0.0f;
    uvs[0].z = uvs[0].w = 0.0f;
    sBoundsXZ bounds;
    boundsXZSetFromPoints(&bounds, (const sVectorXZ*)quad->mCorner, 4);
    int x0 = (s16)(0.0625f * (bounds.mMin.x - -2048.0f));
    int z0 = (s16)(0.0625f * (bounds.mMin.z - -2048.0f));
    int x1 = (s16)(0.0625f * (bounds.mMax.x - -2048.0f));
    int z1 = (s16)(0.0625f * (bounds.mMax.z - -2048.0f));
    const sVector2* corner = quad->mCorner;
    sVector2 centre = (((corner[0] + corner[1]) + corner[2]) + corner[3]) * 0.25f;
    setEdge(edges[0], corner[0], corner[2], centre);
    setEdge(edges[1], corner[2], corner[3], centre);
    setEdge(edges[2], corner[3], corner[1], centre);
    setEdge(edges[3], corner[1], corner[0], centre);
    gFlatDecalGroup++;
    while ((u32)gBezierDecalFreeCount < 50) {
        if (!objectChainDeleteOldestGroup(flags)) {
            return 0;
        }
    }
    cWorldCell* cell;
    int chunkZ;
    cWorldCell* row;
    int x;
    int z;
    for (z = z0; z <= z1; z++) {
        int zShift = (s16)z << 4;
        chunkZ = z / 4;
        row = world->mCells[(u8)chunkZ];
        for (x = x0; x <= x1; x++) {
            sBoundsXZ box;
            f32 origin = -2048.0f;
            f32 minX = origin + (f32)((s16)x << 4);
            f32 minZ = origin + (f32)zShift;
            box.mMin.x = minX;
            box.mMin.z = minZ;
            box.mMax.x = 16.0f + minX;
            box.mMax.z = 16.0f + minZ;
            sEdgeLine* edge;
            int outside;
            outside = 0;
            edge = edges;
            for (u32 i = 0; !outside && i < 4; i++) {
                sVector2 near;
                near.x = edge->a > 0.0f ? box.mMin.x : box.mMax.x;
                near.y = edge->c > 0.0f ? box.mMin.z : box.mMax.z;
                if (near.x * edge->a + near.y * edge->c > edge->d) {
                    outside = 1;
                }
                edge++;
            }
            if (!outside) {
                u8 cellX = x / 4;
                u8 cellZ = chunkZ;
                if (x < 0 || cellX >= 64 || z < 0 || cellZ >= 64) {
                    outside = 1;
                }
            }
            if (outside) {
                continue;
            }
            cell = &row[(u8)(x / 4)];
            cBezierDecal* object = new cBezierDecal((u32)owner);
            if (!object) {
                continue;
            }
            object->mPriority = flags;
            object->mCellX = x;
            last = object;
            object->mCellZ = z;
            sVector2 points[4][4];
            for (u32 i = 0; i < 4; i++) {
                for (u32 j = 0; j < 4; j++) {
                    points[i][j].x = 16.0f * ((f32)j / 3.0f) + box.mMin.x;
                    points[i][j].y = 16.0f * ((f32)i / 3.0f) + box.mMin.z;
                }
            }
            u32 i;
            sVector4* out = (sVector4*)object->pad_38;
            for (i = 0; i < 4; i++) {
                for (u32 j = 0; j < 4; j++) {
                    const sVector2& p = points[i][j];
                    u32 nearest = 0;
                    f32 best = lengthSq(p - corner[0]);
                    for (u32 k = 1; k < 4; k++) {
                        if (lengthSq(p - corner[k]) < best) {
                            nearest = k;
                        }
                    }
                    f32 weights[3];
                    triangleWeights(weights, p, corner[sQuadCornerPrev[nearest]], corner[nearest], corner[sQuadCornerNext[nearest]]);
                    // the first corner's pairs loaded before the products, the others through vec_ops' scaled
                    sVector4 uv;
                    scaleTo(&uv, psAdd3(psAdd3(scaledLoadedFirst(uvs[sQuadCornerPrev[nearest]], weights[0]), scaled(uvs[nearest], weights[1])), scaled(uvs[sQuadCornerNext[nearest]], weights[2])), 4096.0f);
                    out->x = uv.x;
                    out->y = uv.y;
                    out->z = 0.0f;
                    out->w = 0.0f;
                    out++;
                }
            }
            object->mpOwner28 = spr;
            spr->mFlags = (spr->mFlags & gSpriteFlagMask) | 2;
            object->mColour = object->mBaseColour;
            objectCellSlotInsert(object, (s16 (*)[4])cell);
        }
    }
    return (int)last;
}

extern "C" int entryPoolInit(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, u32 count, void (*take)(void*, void*), void (*init)(void*, void*), void (*exit)(void*, void*, void*), void* arg, int heap) {
    pool->mpTake = take;
    pool->mCount = count;
    pool->mpInit = init;
    pool->mpExit = exit;
    pool->mpArg = arg;
    pool->mHeap = heap;
    pool->mpEntries = (sBezierDecalPoolEntry*)heapAlloc(count * sizeof(sBezierDecalPoolEntry), heap, 10);
    if (pool->mpEntries) {
        entryPoolBuildFreeChain(pool);
        return 1;
    }
    return 0;
}

extern "C" void entryPoolShutDown(cDeferredReleasePool<sBezierDecalPoolEntry>* pool) {
    entryPoolReset(pool);
    heapReleaseNoop(pool->mpEntries, pool->mCount * sizeof(sBezierDecalPoolEntry), pool->mHeap, 10);
    pool->mCount = 0;
    pool->mpEntries = 0;
    pool->mpFree = 0;
    pool->mFreeCount = 0;
    pool->mpTake = 0;
    pool->mpInit = 0;
    pool->mpExit = 0;
    pool->mpArg = 0;
}

extern "C" void entryPoolReset(cDeferredReleasePool<sBezierDecalPoolEntry>* pool) {
    queuedCallsRunMatching((void (*)(void*, void*))entryPoolPushFree, pool);
    for (u32 i = 0; i < pool->mCount; i++) {
        if (pool->mpEntries[i].mpUsed) {
            pool->mpExit(pool->mpEntries[i].mpUsed, &pool->mpEntries[i].mPayload, pool->mpArg);
        }
        pool->mpInit(&pool->mpEntries[i].mPayload, pool->mpArg);
        pool->mpEntries[i].mpNext = 0;
        pool->mpEntries[i].mStamp = 0;
        pool->mpEntries[i].mState = 0;
        pool->mpEntries[i].mpUsed = 0;
    }
    entryPoolBuildFreeChain(pool);
}

// takes an entry for user: a free one (its payload initialised), else the in-use entry given back
// longest ago (its payload exited from its user first); 0 when none is in use
extern "C" u32* entryPoolTake(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, void* user) {
    sBezierDecalPoolEntry* entry = pool->mpFree;
    if (entry) {
        pool->mpFree = entry->mpNext;
        entry->mpNext = 0;
        pool->mpTake(&entry->mPayload, pool->mpArg);
        pool->mFreeCount--;
    } else {
        entry = 0;
        for (u32 i = 0; i < pool->mCount; i++) {
            sBezierDecalPoolEntry* candidate = &pool->mpEntries[i];
            if (candidate->mState == 1 && (!entry || candidate->mStamp < entry->mStamp)) {
                entry = candidate;
            }
        }
        if (!entry) {
            return 0;
        }
        pool->mpExit(entry->mpUsed, &entry->mPayload, pool->mpArg);
    }
    entry->mpUsed = user;
    entry->mState = 1;
    entry->mStamp = 0;
    return &entry->mPayload;
}

extern "C" void entryPoolRelease(cDeferredReleasePool<sBezierDecalPoolEntry>* pool, u32* payload, int delay) {
    sBezierDecalPoolEntry* entry = (sBezierDecalPoolEntry*)((u8*)payload - 0x10);
    u32 now = gFrameCounter;
    if (entry->mStamp + delay < now) {
        entryPoolPushFree(entry, pool);
    } else if (queuedCallsPush((void (*)(void*, void*))entryPoolPushFree, entry, pool, now + delay)) {
        entry->mState = 2;
        entry->mpUsed = 0;
    } else {
        entryPoolPushFree(entry, pool);
    }
}

extern "C" void entryStampFrame(u32* payload) {
    ((sBezierDecalPoolEntry*)((u8*)payload - 0x10))->mStamp = gFrameCounter;
}

extern "C" u32 entryPoolGetCount(cDeferredReleasePool<sBezierDecalPoolEntry>* pool) {
    return pool->mCount;
}

extern "C" void entryPoolPushFree(sBezierDecalPoolEntry* entry, cDeferredReleasePool<sBezierDecalPoolEntry>* pool) {
    entry->mpNext = pool->mpFree;
    entry->mpUsed = 0;
    entry->mState = 0;
    pool->mpFree = entry;
    pool->mFreeCount++;
}

extern "C" void entryPoolBuildFreeChain(cDeferredReleasePool<sBezierDecalPoolEntry>* pool) {
    pool->mFreeCount = pool->mCount;
    memset(pool->mpEntries, 0, pool->mCount * sizeof(sBezierDecalPoolEntry));
    pool->mpFree = pool->mpEntries;
    for (u32 i = 0; i < pool->mFreeCount - 1; i++) {
        pool->mpEntries[i].mpNext = &pool->mpEntries[i + 1];
        pool->mpEntries[i].mState = 0;
    }
    pool->mpEntries[pool->mFreeCount - 1].mpNext = 0;
    pool->mpEntries[pool->mFreeCount - 1].mState = 0;
}

// out of line
template <class T> cDeferredReleasePool<T>::cDeferredReleasePool() {
    mpEntries = 0;
    mpFree = 0;
    mCount = 0;
}

template <class T> cDeferredReleasePool<T>::~cDeferredReleasePool() {
    entryPoolShutDown(this);
}

// defined after their reader
const f32 kS16MaxF = 32767.0f;
const f32 kS16MinF = -32768.0f;
