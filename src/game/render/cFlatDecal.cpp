// Engine start-up / shut-down and the "Flat Decal" objects.
#include "game/engine_unit_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/sTextLayout.h"
#include "game/gamefile_calls.h"
#include "game/sFreelistSlot.h"
#include "game/cFreelist.h"
#include "game/cGameFile.h"
#include "game/cFont.h"
#include "game/cFlatDecal.h"
#include "game/vsprintf.h"
#include "game/net/libc.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/skinning_calls.h"
#include "game/sprite_calls.h"
#include "game/kuju_ps.h"
#include "game/sSprite.h"
#include "game/cMatrix4x4.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/sSpriteTextureRequest.h"
#include "game/cTextureGroup.h"
#include "game/boot_screens_calls.h"
#include "game/scalar_ops.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/sHeapArena.h"
#include "game/textureLayer.h"
#include "game/cBatchArrayPool.h"
#include "game/cBucketSortQueue.h"
#include "game/cDiscErrorScreenFont.h"
#include "game/cRenderTarget.h"
#include "game/cScreenCopyTarget.h"
#include "game/video.h"
#include "game/cTextureRenderTarget.h"

// the engine set-up block's defaults (main copies them and changes the sprite and texture counts)
sEngineInit gEngineInitDefaults = {5, 0x400, 4, 100, 0xAF, 0x200, 0x100};

extern cViewer* gCurrentView;          // the current view
extern u16 gSpriteFlagMask;                    // sprite flag mask (sSprite)
extern u32 gRetracesPerFrame;                    // frames per update
extern f32 gVideoFrameSeconds;                    // seconds per frame
extern u32 gFrameCounter;                    // frame counter
extern const f32 kS16MaxF;              // 32767 (cBezierDecal): the right edge of an unbounded box

// the larger of two s16
static inline s16 maxS16(s16 a, s16 b) {
    if (a > b) {
        b = a;
    }
    return b;
}

// the difference through its own inline
static inline f32 diffOf(f32 a, f32 b) {
    return a - b;
}

// min / max writing the kept operand's register (the if form keeps the result in place)
static inline f32 minfInPlace(f32 a, f32 b) {
    f32 d = diffOf(a, b);
    if (d >= 0.0f) {
        a = b;
    }
    return a;
}

static inline f32 maxfInPlace(f32 a, f32 b) {
    f32 d = diffOf(a, b);
    if (d >= 0.0f) {
        b = a;
    }
    return b;
}

extern "C" {
s32 textureGroupGetCount(void* group);
}

cFreelist* gFlatDecalPool;                    // the "Flat Decal" freelist
s32 gFlatDecalFreeCount;                           // free elements left in it
cFlatDecal* gFlatDecalFirst;                 // list of the live objects
cFlatDecal* gFlatDecalLast;
f32 gHudOffset[2];

void engineStart(int mode, const sEngineInit* init, int size, int p6) {
    videoInit(mode, size);
    textureLayerStart(init->mTextureGroupCount, init->mTextureCount);
    spriteCreateFreelist(init->mSpriteCount);
    createRenderTargetList(init->mRenderTargetCount);
    viewCreateFreelist(init->mViewerCount);
    queuedCallsInit();
    nodeHierarchyStartUp();
    gxSetUpFastCasts();
    bucketPoolAllocate();
    bucketBufferAllocate();
    drawQueueAllocTables(0x400);
    patchBuildDrawLists();
    profilerInit();
    heapReportFailure();
    rendererInitGXState(p6);
    screenInitFont(gDiscErrorScreen);
    targetPassStart();
    screenCopyStartUp();
    textAllocateBuffers();
    backgroundThreadAllocStack();
}

void engineShutDown() {
    bucketPoolRelease();
    modelDrawShutDown();
    nodeHierarchyShutDown();
    queuedCallsRunAll();
    viewDeleteAll();
    spriteDestroyFreelist();
    textureLayerStop();
    destroyRenderTargetList();
    videoShutDownStub();
    targetPassStop();
    screenCopyShutDown();
}

int decalCreateFreelist(u32 count) {
    gFlatDecalGroup = 0;
    gFlatDecalFirst = 0;
    gFlatDecalLast = 0;
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0xC8, count, 1, "Flat Decal", 10);
    }
    gFlatDecalPool = freelist;
    if (freelist) {
        gFlatDecalFreeCount = count;
        return 1;
    }
    return 0;
}

void decalDeleteAll() {
    while (gFlatDecalFirst) {
        delete gFlatDecalFirst;
    }
    if (gFlatDecalPool) {
        freelistForEach(gFlatDecalPool, (cFreelistVisitor)decalDeleteCallback, 0);
        freelistDestroy(gFlatDecalPool, 1);
        gFlatDecalPool = 0;
    }
    gFlatDecalFirst = 0;
    gFlatDecalLast = 0;
}

// empty
void flatDecalOnCreate(cFlatDecal*) {
}

void flatDecalOnDestroy(cFlatDecal*) {
}

// draws the decal: its sprite bound, its colour tinted by the sprite's colour, the four corners as a strip
void decalDraw(cFlatDecal* decal, int) {
    spriteBind((sSprite*)decal->mpOwner28);
    sU8Color colour = decal->mColour;
    psModulateColourBLow(&colour, ((sSprite*)decal->mpOwner28)->mColour);
    u32 packed = *(u32*)&colour;
    drawStateSetDepthUpdate(decal->mDepthUpdate);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, 4);
    for (int i = 0; i < 4; i++) {
        GXPosition3f32(decal->mCorners[i][0], decal->mCorners[i][1], decal->mCorners[i][2]);
        GXColor1u32(packed);
        GXTexCoord2f32(decal->mUVs[i][0], decal->mUVs[i][1]);
    }
}

// the same as decalDraw
void decalDrawClipped(cFlatDecal* decal, int behind) {
    decalDraw(decal, behind);
}

// the decals' draw state: position matrix 0 from the identity (gIdentityMatrix, its columns as rows) and the view,
// one TEV stage on the vertex colour, depth pulled to 0.999, position / colour / texture coordinates in format 6
void decalBeginDrawState(int) {
    cMatrix4x4 matrix(gIdentityMatrix);
    f32 mtx[3][4];
    mtx[0][0] = matrix.m[0][0];
    mtx[0][1] = matrix.m[1][0];
    mtx[0][2] = matrix.m[2][0];
    mtx[0][3] = matrix.m[3][0];
    mtx[1][0] = matrix.m[0][1];
    mtx[1][1] = matrix.m[1][1];
    mtx[1][2] = matrix.m[2][1];
    mtx[1][3] = matrix.m[3][1];
    mtx[2][0] = matrix.m[0][2];
    mtx[2][1] = matrix.m[1][2];
    mtx[2][2] = matrix.m[2][2];
    mtx[2][3] = matrix.m[3][2];
    PSMTXConcat(gCurrentView->mViewMatrix, mtx, mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXSetCurrentMtx(0);
    tevSetUpSingleStage();
    if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
        gGraphicsState.mChan[0].mCtrl = 0x8006;
        gGraphicsState.mChan[2].mCtrl = 0x8006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    f32 offset = 0.0f;
    GXSetZScaleOffset(0.999f, offset);
    viewSetWaterTexMatrix(gCurrentView, 0x76);
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    spriteResetDrawState();
    gxResetMaterialColor();
}

// the box a decal starts with: -1 to 1 (both w 1)
static inline void setUnitBounds(sBounds* bounds) {
    bounds->mMin.x = bounds->mMin.y = bounds->mMin.z = -1.0f;
    bounds->mMin.w = bounds->mMax.w = bounds->mMax.x = bounds->mMax.y = bounds->mMax.z = 1.0f;
}

inline cFlatDecal::cFlatDecal(u32 owner) : cDecal(owner) {
    setUnitBounds(&mBounds);
    decalListPushFront(this, &gFlatDecalFirst, &gFlatDecalLast);
    flatDecalOnCreate(this);
}

// a corner of the quad laid on the plane (0x30-byte records: the position first)
struct sDecalPoint {
  sVector4 mPosition;
  u8 pad_10[0x20];
};

// the plane: a point on it and its normal
struct sDecalPlane {
  sVector4 mPoint;
  sVector4 mNormal;
};

// eq.z read through a reference
static inline f32 zOf(const sVector4& v) { return v.z; }
static inline void raiseToHeight(sVector4& eq, f32 h) { eq.w = maxByDifference(eq.w, h); }
// the plane's height at p: n.p with n's xy pair in nxy and z in eq
static inline f32 planeDot(const sVector4& eq, f32 nxy, const sVector4* p) { return psDot3Pair(nxy, eq.z, p); }

// x / z of a point, y moved onto the plane eq.xyz . p = eq.w
static inline void placeOnPlane(f32* corner, const sDecalPoint* points, int index, const sVector4& eq, f32 nz) {
    f32 z = points[index].mPosition.z;
    f32 x = points[index].mPosition.x;
    corner[0] = x;
    corner[2] = z;
    corner[1] = -(((eq.x * x + nz * z) - eq.w) / eq.y);
}

static inline void layQuad(cFlatDecal* decal, const sDecalPoint* points, sVector4& eq, f32 nxy, f32 nz, u8 depthUpdate,
                           u32 word6C) {
    for (int i = 0; i < 4; i++) {
        f32 h = psDot3Pair(nxy, zOf(eq), &points[i].mPosition);
        raiseToHeight(eq, h);
    }
    psStorePair(&eq.x, nxy);
    decal->mDepthUpdate = depthUpdate;
    decal->mDrawKind = word6C;
    gFlatDecalGroup++;
    for (int i = 0; i < 4; i++) {
        placeOnPlane(decal->mCorners[i], points, (i + 2) & 3, eq, nz);
    }
}

void gxResetZScaleOffset() {
    GXSetZScaleOffset(1.0f, 0.0f);
}

void cFlatDecal::setGroupColour(const sU8Color* colour) {
    u32 group = mGroup;
    for (cFlatDecal* decal = this; decal && decal->mGroup == group; decal = decal->mpNext) {
        decal->mColour = *colour;
    }
}

cDecal* cFlatDecal::getNextGroup() {
    u32 group = mGroup;
    cFlatDecal* decal = this;
    for (; decal && decal->mGroup == group; decal = decal->mpNext) {
        decal->mFlags |= 1;
    }
    return decal;
}

// a Flat Decal: the quad of the four points (in the order 2, 3, 0, 1) laid on the plane through its highest
// point, the sprite (index) and its texture rect; the next group number; null when the freelist is empty
cFlatDecal* decalCreate(u32 owner, u32 spriteIndex, const sTextRect* uv, u8 priority, const sDecalPoint* points,
                         const sDecalPlane* plane, u8 depthUpdate, u32 word6C) {
    cFlatDecal* decal = new cFlatDecal(owner);
    if (decal) {
        sSprite* sprite = (sSprite*)spriteFromIndex(spriteIndex);
        sVector4 eq;
        sBounds bounds;
        setUnitBounds(&bounds);
        f32 nxy = psLoadPair(&plane->mNormal.x);
        psStorePair(&eq.z, psLoadPair(&plane->mNormal.z));
        eq.w = planeDot(eq, nxy, &plane->mPoint);
        layQuad(decal, points, eq, nxy, eq.z, depthUpdate, word6C);
        boundsSetFromPoints(&bounds, (const sVector3*)decal->mCorners, 4);
        decal->mUVs[3][0] = uv->mMin.x;
        decal->mUVs[3][1] = uv->mMax.y;
        decal->mUVs[2][0] = uv->mMax.x;
        decal->mUVs[2][1] = uv->mMax.y;
        decal->mUVs[1][0] = uv->mMin.x;
        decal->mUVs[1][1] = uv->mMin.y;
        decal->mUVs[0][0] = uv->mMax.x;
        decal->mUVs[0][1] = uv->mMin.y;
        decal->mPriority = priority;
        psCopyVec4(&decal->mPosition, &gOrigin);
        psCopyVec4HiFirst(&decal->mBounds.mMin, &bounds.mMin);
        psCopyVec4HiFirst(&decal->mBounds.mMax, &bounds.mMax);
        decal->mpOwner28 = sprite;
        decal->mColour = decal->mBaseColour;
        sprite->mFlags = (sprite->mFlags & gSpriteFlagMask) | 2;
    }
    return decal;
}

void* cFlatDecal::operator new(unsigned long size) {
    void* object = freelistTake(gFlatDecalPool, 0);
    if (object) {
        gFlatDecalFreeCount--;
    }
    return object;
}

void cFlatDecal::operator delete(void* object) {
    freelistRelease(gFlatDecalPool, object);
    gFlatDecalFreeCount++;
}

void decalDeleteCallback(cFlatDecal* decal) {
    delete decal;
}

// draws the decals of a kind, group by group: a group whose first box the view's frustum puts
// across its edge (1) or inside (2) is drawn (the second argument: whether the box's near corner is behind the view's
// plane, unused by the draws)
void decalDrawKind(u32 kind) {
    cFlatDecal* decal = gFlatDecalFirst;
    if ((int)gAlphaTestMode != 1 || gAlphaCompareReference) {
        gxSetAlphaCompareMode(1, 0);
    }
    while (decal) {
        u32 group = decal->mGroup;
        switch (frustumClassifyBox(&gCurrentView->mFrustum, &decal->mBounds.mMin)) {
        case 0:
            break;
        case 2: {
            int behind = 0;
            if (!(psBoxPlaneDistanceLow(gCurrentView->mPlane, &decal->mBounds) > 0.0f)) {
                behind |= 1;
            }
            if (decal->mDrawKind == kind) {
                decalDraw(decal, behind);
            }
            break;
        }
        case 1: {
            int behind = 0;
            if (!(psBoxPlaneDistanceLow(gCurrentView->mPlane, &decal->mBounds) > 0.0f)) {
                behind |= 1;
            }
            if (decal->mDrawKind == kind) {
                decalDrawClipped(decal, behind);
            }
            break;
        }
        }
        while (decal && decal->mGroup == group) {
            decal = decal->mpNext;
        }
    }
}

void cFlatDecal::deleteGroup() {
    u32 group = mGroup;
    cFlatDecal* decal = this;
    while (decal && decal->mGroup == group) {
        cFlatDecal* next = decal->mpNext;
        delete decal;
        decal = next;
    }
}

cFlatDecal::~cFlatDecal() {
    flatDecalOnDestroy(this);
    linkedListUnlinkNode(this, &gFlatDecalFirst, &gFlatDecalLast);
}

// the decals' fades, group by group: past the group's fade start (seconds since it was made) its colour fades
// to the end (the alpha scaled for sprites of blend 2 or 3, else the rgba), past the end the group is deleted
void decalUpdateFades() {
    cFlatDecal* decal = gFlatDecalFirst;
    while (decal) {
        f32 rate = gVideoFrameSeconds * (f32)gRetracesPerFrame;
        u32 frames = gFrameCounter - decal->mBorn;
        f32 age = (f32)frames * rate;
        u32 group = decal->mGroup;
        cFlatDecal* next = decal->mpNext;
        while (next && next->mGroup == group) {
            next = next->mpNext;
        }
        if (decal->mbFades && age > decal->mFadeStart) {
            if (age > decal->mFadeEnd) {
                decal->deleteGroup();
            } else {
                f32 left = (decal->mFadeEnd - age) / (decal->mFadeEnd - decal->mFadeStart);
                u16 alpha = (u16)(256.0f * left);
                sU8Color colour;
                switch (((sSprite*)decal->mpOwner28)->mBlendStyle) {
                case 1:
                default:
                    colour.r = decal->mBaseColour.r;
                    colour.g = decal->mBaseColour.g;
                    colour.b = decal->mBaseColour.b;
                    colour.a = (decal->mBaseColour.a * alpha) >> 8;
                    break;
                case 2:
                case 3:
                    colour = decal->mBaseColour;
                    psScaleColourRgba(&colour, left);
                    break;
                }
                decal->setGroupColour(&colour);
            }
        }
        decal = next;
    }
}
