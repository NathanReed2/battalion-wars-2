// Engine support code: curve weights, vertex-array memory, render state, vector helpers and the pool of 0x1C-byte
// entries.
#include "game/sVector4.h"
#include "game/sVector2.h"
#include "game/sSegment.h"
#include "game/sPlainVec4.h"
#include "game/kuju_ps.h"
#include "game/sPairVec4.h"
#include "game/fastSqrt.h"
#include "game/cViewer.h"
#include "game/cAttachPoint.h"
#include "game/cMatrix4x4.h"
#include "game/sLockedCache.h"
#include "game/net/placement_new.h"
#include "game/net/cScreenImage.h"
#include "game/net/sVec2.h"
#include "game/texture_layer_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/sGraphicsState.h"
#include "game/cTerrainPatch.h"
#include "game/sChunkProbe.h"
#include "game/sChunkPatchInfo.h"
#include "game/sHeapArena.h"
#include "game/cWorld.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "game/engine_core_calls.h"
#include "game/vec_ops.h"
#include "game/cBatchArrayPool.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/cCutsceneSkip.h"
#include "game/cWeapon.h"
#include "game/video.h"
#include "game/textureLayer.h"
#include "game/cCollisionMesh.h"

extern "C" {
void* memset(void*, int, unsigned long);
}

extern u32 gFrameCounter;               // frame counter

// the patch sizes (steps) of the three array pools' kinds
u32 gBatchArrayPatchSizes[3] = {3, 6, 9};

// three limits (the second table is the defaults)
int gBatchArrayPoolCapacities[3] = {0xBB8, 2, 2};
const int sBatchArrayPoolDefaultCapacities[4] = {0xBB8, 2, 2, 0};

extern "C" {

void bezierCalcCubicWeights(f32* weights, f32 t) {
    f32 u = 1.0f - t;
    weights[3] = u * (u * u);
    weights[2] = t * (3.0f * u * u);
    weights[1] = t * (3.0f * u * t);
    weights[0] = t * (t * t);
}

struct sBatchArrayEntry;
template <class T> class cBatchArrayPool;
void batchArrayPoolRelease(cBatchArrayPool<sBatchArrayEntry>* pool, u32* payload, int delay);
u32* batchArrayPoolAcquire(cBatchArrayPool<sBatchArrayEntry>* pool, void* user);

// the pool of 0x1C-byte entries (a 0x10-byte header and a 12-byte payload)
struct sBatchArrayEntry {
  sBatchArrayEntry* mpNext;
  u32 mStamp;
  int m08;                     // 0 free, 1 in use, 2 waiting to be freed
  void* mpUsed;
  u32 mPayload[3];
};

// a pool of T (cBezierDecal's pool is the same template over its own entry)
template <class T> class cBatchArrayPool {
public:
    cBatchArrayPool();
    ~cBatchArrayPool();
  T* mpEntries;
  u32 mCount;
  T* mpFree;
  void (*mpAcquire)(void*, void*);  // fills an entry's payload when it is taken
  void (*mpInit)(void*, void*);
  void (*mpExit)(void*, void*, void*);
  u32 mFreeCount;
  void* mpArg;
  int mHeap;
};

// a control point's x / z offset in a cell (its empty constructor: the set-up's empty loop over mOffsets)
struct sCellOffset {
    sCellOffset() {}
    f32 x, z;
};

// the layout of a patch's control points
struct sPatchGrid {
  u16 mCorners[16][2];         // the 'GPNF' record's 4 x 4 grid of x / z positions in a cell
  u8 pad_40[8];
  u16 mCellSpacing[2];         // the x / z spacing of a patch's cells
  sCellOffset mOffsets[16];     // the x / z offsets of the 16 control points in a cell
  u8 mCC;                       // cleared by the set-up and the shut-down
  u8 pad_CD[3];

    sPatchGrid() : mCC(0) {}
    void setControlPoints(const u8* cell, const s16* height);
};

// the level's 'GPNF' record as gpnfSetRecord copies it (19 words: the grid up to the offsets)
struct sGpnfRecord {
    u32 m00, m04, m08, m0C, m10, m14, m18, m1C, m20, m24, m28, m2C, m30, m34, m38, m3C, m40, m44, m48;
};

// an entry of the draw list table (0x18 bytes)
struct sDrawListEntry {
  u16* mpStrip;                // the strip's indices
  u32 mStripCount;
  u16* mpFan;                  // the fan's indices
  u32 mFanCount;
  u32 mListSize;               // the size of the display list at mpFlags
  u8* mpFlags;                 // the strip's display list (its first byte the GXBegin command), or null
};

extern cViewer* gCurrentView;           // the view being drawn
// (0, 0, 1, 0), declared aligned
extern sVector4 gAxisZ __attribute__((aligned(16)));
// the unit's bss, in definition order (the pools' destructor records sit before each pool)
const sVector4* gCurveWeightTables[10][10];         // the curve weight tables by level and step count
sDrawListEntry gDetailLevelDrawLists[10];              // one per detail level
cBatchArrayPool<sBatchArrayEntry> gBatchArrayPoolSmall;                 // the pools of the three array kinds, each behind its destructor record
cBatchArrayPool<sBatchArrayEntry> gBatchArrayPoolMedium;
cBatchArrayPool<sBatchArrayEntry> gBatchArrayPoolLarge;
sVector4 gPatchNearClipPlane = gAxisZ;         // the patches' near clip plane (patchUpdateClipPlanes)
sVector4 gPatchFarClipPlane = gAxisZ;         // and the far one
int gPatchLevelArrayKind[12];                         // which pool (0..2) holds the arrays of a kind
sPatchGrid gPatchControlGrid;                      // the grid of a patch's control points
// the patch being probed (patchIntersectSegment): its 16 control points, their texture coordinates and colours, each
// a global of its own, then 3 more colours.
struct sControlPatch {
    sVector4 mPoints[16];
};
sControlPatch gPatchPositionPoints;
sControlPatch gPatchTexCoordPoints __attribute__((aligned(16)));   // the texture coordinates, aligned
sControlPatch gPatchColourPoints;
f32 gPatchScratchMatrix[3][4];

extern u8* gPatchDrawListBuffer; // the block of the draw lists

// world units to tiles
static const f32 kWorldToTile __attribute__((aligned(4))) = 0.015625f;
f32 gPatchDetailBias = 0.2f; // the patch detail bias (cGame sets it per player count)
int gPatchTevStage2Mode = -1; // the TEV stage 2 scale last set (patchSetTevStage2; -1 forces it)
int sDrawListPrimitiveMode = 1;
u8 sClipModeEnabled = 0x1;
extern sTexture* gAlphaDistFadeRampTexture;               // the alpha distance-fade ramp texture (drawState)

// the strip indices of a patch of steps x steps quads ((steps + 1) points a row): the first row's edge pairs,
// then each row as a strip of point pairs (row, next row) after a pair that joins it to the last; from 15 steps on the
// patch is laid out in two halves of columns (the first steps / 2 columns, then the rest)
void patchBuildStripIndices(u16* out, u32 steps) {
    if (steps < 15) {
        u32 col;
        u32 row;
        u32 i;
        for (i = 0; i < steps; i++) {
            out[0] = i;
            out[1] = i + 1;
            out += 2;
        }
        for (row = 0; row < steps; row++) {
            out[0] = steps + row * (steps + 1);
            out[1] = row * (steps + 1);
            out += 2;
            for (col = 0; col <= steps; col++) {
                out[0] = col + row * (steps + 1);
                out[1] = (row + 1) * (steps + 1) + col;
                out += 2;
            }
        }
    } else {
        u32 col;
        u32 row;
        u32 i;
        u32 half = steps >> 1;
        for (i = 0; i < half; i++) {
            out[0] = i;
            out[1] = i + 1;
            out += 2;
        }
        for (row = 0; row < steps; row++) {
            out[0] = half + row * (steps + 1);
            out[1] = row * (steps + 1);
            out += 2;
            for (col = 0; col <= half; col++) {
                out[0] = col + row * (steps + 1);
                out[1] = (row + 1) * (steps + 1) + col;
                out += 2;
            }
        }
        out[0] = half + steps * (steps + 1);
        out[1] = half;
        out += 2;
        for (i = half; i < steps; i++) {
            out[0] = i;
            out[1] = i + 1;
            out += 2;
        }
        {
            u32 col;
            u32 row;
            for (row = 0; row < steps; row++) {
                out[0] = steps + row * (steps + 1);
                out[1] = half + row * (steps + 1);
                out += 2;
                for (col = half; col <= steps; col++) {
                    out[0] = col + row * (steps + 1);
                    out[1] = (row + 1) * (steps + 1) + col;
                    out += 2;
                }
            }
        }
    }
}

// the number of indices patchBuildStripIndices writes for steps (counted the same way, two a pair)
u32 patchCountStripIndices(u32 steps) {
    u32 count = 0;
    u32 i;
    u32 col;
    u32 row;
    if (steps < 15) {
        for (i = 0; i < steps; i++) {
            count += 2;
        }
        for (row = 0; row < steps; row++) {
            count += 2;
            for (col = 0; col <= steps; col++) {
                count += 2;
            }
        }
    } else {
        u32 half = steps >> 1;
        u32 leftRow;
        u32 rightRow;
        for (i = 0; i < half; i++) {
            count += 2;
        }
        for (leftRow = 0; leftRow < steps; leftRow++) {
            count += 2;
            for (col = 0; col <= half; col++) {
                count += 2;
            }
        }
        count += 2;
        for (i = half; i < steps; i++) {
            count += 2;
        }
        for (rightRow = 0; rightRow < steps; rightRow++) {
            count += 2;
            for (i = half; i <= steps; i++) {      // the column, in the first loop's counter
                count += 2;
            }
        }
    }
    return count;
}

// the line indices of a patch of steps x steps quads: each quad's top and left edges row by row, then the
// bottom row's edges and the first column's edges again (as the game has it)
void patchBuildLineIndices(u16* out, u32 steps) {
    u32 col;
    u32 row;
    u32 i;
    for (row = 0; row < steps; row++) {
        for (col = 0; col < steps; col++) {
            u16 index = col + row * (steps + 1);
            out[0] = index;
            out[1] = index + 1;
            out[2] = index;
            out[3] = index + steps + 1;
            out += 4;
        }
    }
    for (i = 0; i < steps; i++) {
        u16 index = i + steps * (steps + 1);
        out[0] = index;
        out[1] = index + 1;
        out += 2;
    }
    for (i = 0; i < steps; i++) {
        u16 index = i * (steps + 1);
        out[0] = index;
        out[1] = index + steps + 1;
        out += 2;
    }
}

// the number of indices patchBuildLineIndices writes for steps
u32 patchCountLineIndices(u32 steps) {
    u32 col;
    u32 row;
    u32 count;
    u32 i;
    count = 0;
    for (row = 0; row < steps; row++) {
        for (col = 0; col < steps; col++) {
            count += 4;
        }
    }
    for (i = 0; i < steps; i++) {
        count += 2;
    }
    for (i = 0; i < steps; i++) {
        count += 2;
    }
    return count;
}

void batchArrayPoolSetCapacity(int index, int value) {
    gBatchArrayPoolCapacities[index] = value;
}

int batchArrayPoolGetDefaultCapacity(int index) {
    return sBatchArrayPoolDefaultCapacities[index];
}

// the vector constructor of the patch code (empty)
void vec4DefaultConstructPatch(sVector4*) {
}

// the cubic sum of four points (points[0] w.w + points[1] w.z + points[2] w.y + points[3] w.x),
// twice with the same code
void patchCubicSumPoints(sVector4* out, const sVector4* points, const sVector4* weights) {
    psCubicSum4WxyFirst(out, &points[0], &points[1], &points[2], &points[3], weights);
}

void patchCubicSumPoints2(sVector4* out, const sVector4* points, const sVector4* weights) {
    psCubicSum4ZwFirst(out, &points[0], &points[1], &points[2], &points[3], weights);
}

// the record's 19 words, all read before the first is written
static inline void gpnfCopyWords(u32* dest, const u32* source) {
    u32 w0 = *source++;
    u32 w1 = source[0];
    u32 w2 = source[1];
    u32 w3 = source[2];
    u32 w4 = source[3];
    u32 w5 = source[4];
    u32 w6 = source[5];
    u32 w7 = source[6];
    u32 w8 = source[7];
    u32 w9 = source[8];
    u32 w10 = source[9];
    u32 w11 = source[10];
    u32 w12 = source[11];
    u32 w13 = source[12];
    u32 w14 = source[13];
    u32 w15 = source[14];
    u32 w16 = source[15];
    u32 w17 = source[16];
    u32 w18 = source[17];
    dest[0] = w0;
    dest[1] = w1;
    dest[2] = w2;
    dest[3] = w3;
    dest[4] = w4;
    dest[5] = w5;
    dest[6] = w6;
    dest[7] = w7;
    dest[8] = w8;
    dest[9] = w9;
    dest[10] = w10;
    dest[11] = w11;
    dest[12] = w12;
    dest[13] = w13;
    dest[14] = w14;
    dest[15] = w15;
    dest[16] = w16;
    dest[17] = w17;
    dest[18] = w18;
}

// takes the level's 'GPNF' record (19 words: the 4 x 4 grid of u16 x / z corners of a patch cell, two words
// and the cell spacing) once; the control-point offsets are the bilinear blend of the cell's four corners at thirds
void gpnfSetRecord(u32* record) {
    sPatchGrid* grid = &gPatchControlGrid;
    if (!grid->mCC) {
        gpnfCopyWords((u32*)grid, record);
        f32 ax = grid->mCorners[0][0];
        f32 az = grid->mCorners[0][1];
        f32 bx = grid->mCorners[3][0];
        f32 bz = grid->mCorners[3][1];
        f32 cx = grid->mCorners[15][0];
        f32 cz = grid->mCorners[15][1];
        f32 dx = grid->mCorners[12][0];
        f32 dz = grid->mCorners[12][1];
        f32 step = 0.33333334f;
        f32 step2 = step + step;
        f32 e1x = step * (bx - ax) + ax;
        f32 e1z = step * (bz - az) + az;
        f32 g1x = step * (cx - dx) + dx;
        f32 g1z = step * (cz - dz) + dz;
        f32 e2x = step2 * (bx - ax) + ax;
        f32 e2z = step2 * (bz - az) + az;
        f32 g2x = step2 * (cx - dx) + dx;
        f32 g2z = step2 * (cz - dz) + dz;
        f32* out = &grid->mOffsets[0].x;
        f32 t = 0.0f;
        for (int row = 0; row < 4; row++) {
            out[0] = t * (dx - ax) + ax;
            out[1] = t * (dz - az) + az;
            out[2] = t * (g1x - e1x) + e1x;
            out[3] = t * (g1z - e1z) + e1z;
            out[4] = t * (g2x - e2x) + e2x;
            out[5] = t * (g2z - e2z) + e2z;
            out[6] = t * (cx - bx) + bx;
            out[7] = t * (cz - bz) + bz;
            t += step;
            out += 8;
        }
        gPatchControlGrid.mCC = 1;
    }
}

void batchArraysCalcSizes(u32* positions, u32* normals, u32* texcoords, int count) {
    *positions = (count * 6 + 3) & ~3;
    *normals = (count * 4 + 3) & ~3;
    *texcoords = (count * 8 + 3) & ~3;
}

}

u32 gPatchWeightBlock;                      // the cubic weight tables
u8 gBatchArenaActive;                       // the arena is in use (written only)
u8* gBatchArenaStart;                      // arena: start, size, next free byte
u32 gBatchArenaSize;
u8* gBatchArenaNext;
u8* gPatchDrawListBuffer;

extern "C" {

u32 batchArenaBegin(u32* size) {
    *size = gBatchArenaSize;
    batchArenaReset();
    gBatchArenaActive = 1;
    return (u32)gBatchArenaNext;
}

void batchArenaEnd() {
    gBatchArenaActive = 0;
}

void batchArraysAllocFromArena(u32* arrays, int count) {
    if (arrays[0] == 0 || arrays[1] == 0 || arrays[2] == 0) {
        u32 positions;
        u32 normals;
        u32 texcoords;
        batchArraysCalcSizes(&positions, &normals, &texcoords, count);
        if (gBatchArenaNext + positions + normals + texcoords <= gBatchArenaStart + gBatchArenaSize) {
            arrays[0] = (u32)gBatchArenaNext;
            gBatchArenaNext += positions;
            arrays[1] = (u32)gBatchArenaNext;
            gBatchArenaNext += normals;
            arrays[2] = (u32)gBatchArenaNext;
            gBatchArenaNext += texcoords;
        }
    }
}

void batchArraysClear(u32* arrays) {
    arrays[0] = 0;
    arrays[1] = 0;
    arrays[2] = 0;
}

void batchStateClearArrays(cTerrainPatch* state) {
    state->mpArrays = 0;
    state->mPoolKind = 0;
    state->mByteFC[3] = 0;
    state->mByteFC[2] = 0;
    state->mByteFC[1] = 0;
    state->mByteFC[0] = 0;
}

extern sTexture* gBoundTextures[8];               // the textures bound last

struct sBatchTextures {
  u8 pad_00[4];
  sTexture* mpFirst;
  u8 pad_08;
  u8 mFirstWrap;
  u8 pad_0A[6];
  sTexture* mpSecond;
  u8 pad_14;
  u8 mSecondWrap;
};
// the wrap tests compare the texture's byte with the batch's
extern "C" int batchBindTextures(sBatchTextures* batch) {
    sTexture* texture = batch->mpFirst;
    if (texture) {
        if (texture->mWrap != batch->mFirstWrap) {
            textureSetWrapModes(texture, batch->mFirstWrap);   // the batch's wrap byte
        }
        if (gBoundTextures[0] != texture) {
            if (texture) {
                textureBindToSlot(texture, 0);
            } else {
                gBoundTextures[0] = texture;
            }
        }
    }
    texture = batch->mpSecond;
    if (texture) {
        if (texture->mWrap != batch->mSecondWrap) {
            textureSetWrapModes(texture, batch->mSecondWrap);  // the batch's wrap byte
        }
        if (gBoundTextures[1] != texture) {
            if (texture) {
                textureBindToSlot(texture, 1);
            } else {
                gBoundTextures[1] = texture;
            }
        }
    }
    return 2;
}

void clipModeSetEnabled(int flag) {
    extern u8 sClipModeEnabled;
    sClipModeEnabled = flag;
}

// xyz scaled to length 1, or zeroed at a length of 1e-6 or less (w kept)
static inline void normaliseNormal(sVector4* v) {
    f32 length = psSqrtNewton(psLengthSq3(v));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->z = 0.0f;
        v->y = 0.0f;
        v->x = 0.0f;
    }
}

// the plane's normal scaled to length 1
static inline void normalisePlane(sVector4* v) {
    normaliseNormal(v);
}

// the two clip planes of the patches from the view's attach point: faces along its forward axis
// through the point twice the near distance ahead of its position, faces back through the point at the
// far distance; each plane's w is its distance term (n . point)
void patchUpdateClipPlanes() {
    sPairVec4 point;
    const cAttachPoint* attach = &gCurrentView->mAttach;
    sVector4* nearPlane = &gPatchNearClipPlane;
    psCopyVec4(nearPlane, &attach->mForward);
    nearPlane->w = 1.0f;
    normalisePlane(nearPlane);
    point = psAdd3(attach->mPosition, scaled(attach->mForward, 2.0f * gCurrentView->mNearClip));
    gPatchNearClipPlane.w = psDot3BFirst(&gPatchNearClipPlane, &point);
    sVector4* farPlane = &gPatchFarClipPlane;
    psCutPad(farPlane);
    copyPairs(farPlane, psNeg3Pairs(attach->mForward));
    farPlane->w = 1.0f;
    normalisePlane(farPlane);
    point = psAdd3(attach->mPosition, psScale4(attach->mForward, gCurrentView->mFarClip));
    gPatchFarClipPlane.w = psDot3BFirst(&gPatchFarClipPlane, &point);
}

}

extern "C" {

// the patches' draw state: the view's projection, the detail texture in slot 3, one colour
// channel from the vertex, three TEV stages (stage 0 the two textures' blend with the vertex colour, stage 1 the detail,
// stage 2 its scale per patch in patchSetTevStage2), texture coordinates 0-2, the clip mode off, z compare and culling by the
// view's mode, the textures bound by batchBindTextures, the far and near planes (patchUpdateClipPlanes); the scale matrix (the
// identity with 1 / 4096 on the diagonal) is built and not used
void patchBeginDrawState() {
    cMatrix4x4 scale;
    psCopyMtx44(&scale, &gIdentityMatrix);
    scale.m[1][1] = 1.0f / 4096.0f;
    scale.m[0][0] = 1.0f / 4096.0f;
    viewSetWaterTexMatrix(gCurrentView, 0x76);
    textureBindToSlot(gAlphaDistFadeRampTexture, 3);
    if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
        gGraphicsState.mChan[0].mCtrl = 0x8006;
        gGraphicsState.mChan[2].mCtrl = 0x8006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    if (gGraphicsState.mNumChans != 1) {
        gGraphicsState.mNumChans = 1;
        GXSetNumChans(1);
    }
    if (gGraphicsState.mNumTevStages != 3) {
        gGraphicsState.mNumTevStages = 3;
        GXSetNumTevStages(3);
    }
    if (gGraphicsState.mStage[0].mTevOrder != 0x80100) {
        gGraphicsState.mStage[0].mTevOrder = 0x80100;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR0A0);
    }
    if (gGraphicsState.mTexCoordGen[0] != 0x1F47851) {
        gGraphicsState.mTexCoordGen[0] = 0x1F47851;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    }
    if (gGraphicsState.mStage[1].mTevOrder != 0x80001) {
        gGraphicsState.mStage[1].mTevOrder = 0x80001;
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP0, GX_COLOR0A0);
    }
    if (gGraphicsState.mTexCoordGen[1] != 0x1F47841) {
        gGraphicsState.mTexCoordGen[1] = 0x1F47841;
        GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    }
    if (gGraphicsState.mTexCoordGen[2] != 0x1D85400) {
        gGraphicsState.mTexCoordGen[2] = 0x1D85400;
        GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX4, GX_FALSE, GX_PTTEXMTX18);
    }
    if (gGraphicsState.mStage[0].mTevColorIn != 0xF0C080F) {
        gGraphicsState.mStage[0].mTevColorIn = 0xF0C080F;
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_ZERO);
    }
    if (gGraphicsState.mStage[0].mTevAlphaIn != 0x7050407) {
        gGraphicsState.mStage[0].mTevAlphaIn = 0x7050407;
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    }
    if (gGraphicsState.mStage[0].mTevColorOp != 0x200) {
        gGraphicsState.mStage[0].mTevColorOp = 0x200;
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[0].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[0].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[1].mTevColorIn != 0xF010008) {
        gGraphicsState.mStage[1].mTevColorIn = 0xF010008;
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_CPREV, GX_CC_APREV, GX_CC_ZERO);
    }
    if (gGraphicsState.mStage[1].mTevAlphaIn != 0x4070707) {
        gGraphicsState.mStage[1].mTevAlphaIn = 0x4070707;
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    }
    if (gGraphicsState.mStage[1].mTevColorOp != 0x200) {
        gGraphicsState.mStage[1].mTevColorOp = 0x200;
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[1].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[1].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    GXTevColorArg colour = GX_CC_RASC;
    u32 key = (GX_CC_ZERO << 24) | (GX_CC_CPREV << 16) | (colour << 8) | GX_CC_ZERO;
    if (key != gGraphicsState.mStage[2].mTevColorIn) {
        gGraphicsState.mStage[2].mTevColorIn = key;
        GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, colour, GX_CC_CPREV, GX_CC_ZERO);
    }
    if (gGraphicsState.mStage[2].mTevColorOp != 0x240) {
        gGraphicsState.mStage[2].mTevColorOp = 0x240;
        GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[2].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[2].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    gPatchTevStage2Mode = -1;
    spriteExchangeBindHook((sSpriteHook)batchBindTextures);
    if (gGraphicsState.mClipMode != 0) {
        gGraphicsState.mClipMode = 0;
        GXSetClipMode((GXClipMode)0);
    }
    if (gCurrentView->mbMirroredAtWater == 1) {
        if (gGraphicsState.mZCompLoc != 0) {
            gGraphicsState.mZCompLoc = 0;
            GXSetZCompLoc(GX_FALSE);
        }
    } else if (gGraphicsState.mZCompLoc != 1) {
        gGraphicsState.mZCompLoc = 1;
        GXSetZCompLoc(GX_TRUE);
    }
    if (gCurrentView->mbMirroredAtWater == 1) {
        if (gGraphicsState.mCull != 1) {
            gGraphicsState.mCull = 1;
            GXSetCullMode(GX_CULL_FRONT);
        }
    } else if (gGraphicsState.mCull != 2) {
        gGraphicsState.mCull = 2;
        GXSetCullMode(GX_CULL_BACK);
    }
    patchUpdateClipPlanes();
    gxSetVtxDescCached(2, 2, 0, 2, 2, 0);
}

// 0.0, not read
extern const f32 kPatchDrawStateZero = 0.0f;

void patchEndDrawState() {
    spriteExchangeBindHook(0);
    if (gGraphicsState.mClipMode) {
        gGraphicsState.mClipMode = 0;
        GXSetClipMode((GXClipMode)0);
    }
    spriteResetDrawState();
}

void drawListPrimitiveSetMode(int mode) {
    if (sDrawListPrimitiveMode != mode) {
        for (int i = 3; i <= 9; i++) {
            u8** flag = &gDetailLevelDrawLists[i].mpFlags;
            if (*flag) {
                u8 value = 0x98;
                if (mode == 2) {
                    value = 0xB0;
                }
                **flag = value | 7;
                DCStoreRange(*flag, 4);
            }
        }
    }
    sDrawListPrimitiveMode = mode;
}

// TEV stage 2 for a patch: its colour scale from the patch flags (bits 5-6), and for mode bit 1
// the third texture coordinate with the alpha from texture 2 (else stage 2 passes alpha through); the mode is kept
// gPatchTevStage2Mode so a repeat costs nothing
void patchSetTevStage2(cTerrainPatch* patch, u32 mode) {
    u32 scale = patch->mBlend;
    u16 op = (scale << 6) | 0x200;
    if (op != gGraphicsState.mStage[2].mTevColorOp) {
        gGraphicsState.mStage[2].mTevColorOp = op;
        GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, (GXTevScale)scale, GX_TRUE, GX_TEVPREV);
    }
    if (gPatchTevStage2Mode != mode) {
        if (mode & 2) {
            if (gGraphicsState.mNumTexGens != 3) {
                gGraphicsState.mNumTexGens = 3;
                GXSetNumTexGens(3);
            }
            if (gGraphicsState.mStage[2].mTevOrder != 0x80302) {
                gGraphicsState.mStage[2].mTevOrder = 0x80302;
                GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD2, GX_TEXMAP3, GX_COLOR0A0);
            }
            if (gGraphicsState.mStage[2].mTevAlphaIn != 0x7000407) {
                gGraphicsState.mStage[2].mTevAlphaIn = 0x7000407;
                GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_TEXA, GX_CA_APREV, GX_CA_ZERO);
            }
        } else {
            if (gGraphicsState.mNumTexGens != 2) {
                gGraphicsState.mNumTexGens = 2;
                GXSetNumTexGens(2);
            }
            if (gGraphicsState.mStage[2].mTevOrder != 0x8FFFF) {
                gGraphicsState.mStage[2].mTevOrder = 0x8FFFF;
                GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            }
            if (gGraphicsState.mStage[2].mTevAlphaIn != 0x70707) {
                gGraphicsState.mStage[2].mTevAlphaIn = 0x70707;
                GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            }
        }
        gPatchTevStage2Mode = mode;
    }
}

// draws a patch through its display list: the texture matrix (the locked cache's scale matrix) moved to
// the chunk origin for mode bit 1, position matrix 0 the cached view moved by the origin * 16 in x and z, TEV
// stage 2 for the patch (patchSetTevStage2), its position / colour / two texture coordinate arrays
void patchDrawList(cTerrainPatch* patch, void* __restrict origin) {
    f32 oz;
    if (batchStateSyncAndCheckArrays(patch)) {
        if (patch->mTevStageFlags & 2) {
            sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
            f32 ox = ((f32*)origin)[0];
            oz = ((f32*)origin)[2];
            cache->m228[3] = ox;
            cache->m228[11] = oz;
            GXLoadTexMtxImm((f32(*)[4])cache->m228, 0x2A, GX_MTX_3x4);
        }
        sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
        f32 x = ((f32*)origin)[0];
        f32 xy;
        xy = psLoadPair(&cache->m140[0]);
        psStorePair(&cache->m1F8[0], xy);
        f32 z = ((f32*)origin)[2];
        f32 scale = 16.0f;
        x *= scale;
        z *= scale;
        cache->m1F8[2] = cache->m140[2];
        cache->m1F8[3] = cache->m140[3] + (cache->m140[2] * z + x * xy);
        xy = psLoadPair(&cache->m140[4]);
        psStorePair(&cache->m1F8[4], xy);
        cache->m1F8[6] = cache->m140[6];
        cache->m1F8[7] = cache->m140[7] + (cache->m140[6] * z + x * xy);
        xy = psLoadPair(&cache->m140[8]);
        psStorePair(&cache->m1F8[8], xy);
        cache->m1F8[10] = cache->m140[10];
        cache->m1F8[11] = cache->m140[11] + (cache->m140[10] * z + x * xy);
        GXLoadPosMtxImm((f32(*)[4])cache->m1F8, 0);
        patchSetTevStage2(patch, patch->mTevStageFlags);
        u32* arrays = patch->mpArrays;
        sDrawListEntry* list = (sDrawListEntry*)patch->mF8;
        u32 colours = arrays[1];
        u32 uvs = arrays[2];
        GXSetArray(GX_VA_POS, (void*)arrays[0], 6);
        GXSetArray(GX_VA_CLR0, (void*)colours, 4);
        GXSetArray(GX_VA_TEX0, (void*)uvs, 8);
        GXSetArray(GX_VA_TEX1, (void*)(uvs + 4), 8);
        GXCallDisplayList(list->mpFlags, list->mListSize);
    }
}

void patchDrawWithClipFlag(cTerrainPatch* state, void* a, u8 b, int) {
    state->mTevStageFlags = b;
    if (sClipModeEnabled) {
        u8 clip = state->mClip;
        if (gGraphicsState.mClipMode != clip) {
            gGraphicsState.mClipMode = clip;
            GXSetClipMode((GXClipMode)clip);
        }
    }
    patchDrawList(state, a);
}

void patchDrawClipped(cTerrainPatch* state, void* a, u8 b, int) {
    state->mTevStageFlags = b;
    if (sClipModeEnabled) {
        if (gGraphicsState.mClipMode != 1) {
            gGraphicsState.mClipMode = 1;
            GXSetClipMode((GXClipMode)1);
        }
    }
    patchDrawList(state, a);
}

// draws a patch directly: position matrix 0 from the view and a 1/16 scale placed at the chunk origin (x, z),
// then the patch strip's indices as one strip or fan (by drawListPrimitiveSetMode) of s16 positions, one colour and
// the caller's s16 texture coordinates
struct sPatchPosition {
    s16 x, y, z;
};

static inline sDrawListEntry* patchStripList(cTerrainPatch* patch) {
    sDrawListEntry* list = (sDrawListEntry*)patch->mF8;
    return list;
}

static inline void patchEmitVertex(const sPatchPosition* positions, const s16* uvs, u16 index, u32 packed) {
    GXPosition3s16(positions[index].x, positions[index].y, positions[index].z);
    GXColor1u32(packed);
    GXTexCoord2s16(uvs[index * 2], uvs[index * 2 + 1]);
}

// the strip's vertices in one colour, read once
static inline void patchEmitStrip(const sDrawListEntry* list, const sPatchPosition* positions, const s16* uvs, const u32* colour, u32 count) {
    u32 packed = *colour;
    for (int i = 0; i < (int)count; i++) {
        u16 index = list->mpStrip[i];
        patchEmitVertex(positions, uvs, index, packed);
    }
}

void patchDrawDirect(cTerrainPatch* patch, const f32* origin, s16* uvs, int, const u32* colour) {
    u32* arrays = patch->mpArrays;
    if (arrays != 0 && arrays[0] != 0) {
        cMatrix4x4 matrix;
        psCopyMtx44(&matrix, &gIdentityMatrix);
        matrix.m[2][2] = 0.0625f;
        matrix.m[1][1] = 0.0625f;
        matrix.m[0][0] = 0.0625f;
        matrix.m[3][0] = origin[0];
        matrix.m[3][2] = origin[2];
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
        u32 count;
        sDrawListEntry* list = patchStripList(patch);
        const sPatchPosition* positions = (const sPatchPosition*)patch->mpArrays[0];
        count = list->mStripCount;
        GXBegin(sDrawListPrimitiveMode == 2 ? (GXPrimitive)0xB0 : (GXPrimitive)0x98, GX_VTXFMT6, count);
        patchEmitStrip(list, positions, uvs, colour, count);
    }
}

// the four columns of a patch's 4 x 4 control points summed with the cubic weights, column 0 with w0, columns
// 1 and 2 with w1, column 3 with w2 (out[i] from points i, i + 4, i + 8, i + 12)
void patchSumColumnsBy3(sVector4* out, const sVector4* points, const sVector4* w0, const sVector4* w1, const sVector4* w2) {
    psCubicSum4(&out[0], &points[0], &points[4], &points[8], &points[12], w0);
    psCubicSum4(&out[1], &points[1], &points[5], &points[9], &points[13], w1);
    psCubicSum4(&out[2], &points[2], &points[6], &points[10], &points[14], w1);
    psCubicSum4(&out[3], &points[3], &points[7], &points[11], &points[15], w2);
}

// the smaller and the larger of two floats
static inline f32 minf(f32 a, f32 b) {
    return (b - a >= 0.0f) ? a : b;
}

static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

// the clamp by differences as selects
static inline f32 clampBySelects(f32 x, f32 lo, f32 hi) { f32 d = hi - x; x = d >= 0.0f ? x : hi; d = x - lo; return d >= 0.0f ? x : lo; }

// one edge's level: the scale over the edge's squared distance to the view, times its weight, kept in [3, 9]
static inline u8 edgeLevel(const sVector4* edge, const sVector4* viewPosition, f32 scale) {
    f32 level = scale / distanceSq(edge, viewPosition);
    level *= edge->w;
    return (u8)clampBySelects(level, 3.0f, 9.0f);
}

static inline void patchSetEdgeLevel(cTerrainPatch* patch, int edge, const sVector4* viewPosition, f32 scale) {
    patch->mByte104[edge] = edgeLevel(&patch->mRow[edge], viewPosition, scale);
}

// the patch's four edge detail levels from the edges' squared distances to the view position:
// bias (gPatchDetailBias) * 500 * clip width * zoom / distance^2 * the edge's weight (w), kept between 3 and 9;
// all 3 without a bias
void patchUpdateEdgeLevels(cTerrainPatch* patch) {
    if (gPatchDetailBias <= 0.0f) {
        patch->mWord104 = 0x03030303;
        return;
    }
    cViewer* view = gCurrentView;
    f32 scale = gPatchDetailBias * (500.0f * (view->mWidth * view->mZoom));
    const sVector4* position = &view->mAttach.mPosition;
    patchSetEdgeLevel(patch, 0, position, scale);
    patchSetEdgeLevel(patch, 1, position, scale);
    patchSetEdgeLevel(patch, 2, position, scale);
    patchSetEdgeLevel(patch, 3, position, scale);
}

struct sPatchTable;
}

// sVector4::operator= (vec4Copy, out of line)
static inline void assignVector(sVector4* dst, const sVector4& src) {
    vec4Copy(dst, &src);
}

extern "C" {
void __ct__8sVector2Fv(sVector2* v);
struct sVector4Pair;
void vec4PairCopy(sVector4Pair* dst, const sVector4Pair* src);
int batchArrayPoolInit(cBatchArrayPool<sBatchArrayEntry>* pool, u32 count, void (*acquire)(void*, void*), void (*init)(void*, void*),
                       void (*exit)(void*, void*, void*), void* arg, int heap);
u32 batchArrayPoolGetCount(cBatchArrayPool<sBatchArrayEntry>* pool);
void batchArrayPoolShutDown(cBatchArrayPool<sBatchArrayEntry>* pool);

// whether all three vertex arrays exist
static inline bool arraysComplete(const u32* arrays) {
    bool complete = false;
    if (arrays[0] && arrays[1] && arrays[2]) {
        complete = true;
    }
    return complete;
}

template <class T> static inline T maxOf(T a, T b) { return a > b ? a : b; }

// the SDK's OSu16tof32 (revolution/OS/OSFastCast.h), stored through a volatile pointer
static inline void u16tof32(const u16* in, volatile f32* out) {
    *out = psLoadS16Q3(in);
}

static inline f32 lerpHeld(f32 from, f32 to, f32 t) {
    f32 value = t * (to - from) + from;
    return value;
}

// tessellates a patch at its detail level (the largest of its four edge levels): the 16
// control points (grid offsets of the patch's cell plus its position, its heights; all scaled by 1/16), the 16 control
// colours, and the 16 texture-coordinate points (the xy of the bilinear blend of the patch's four s16 corners at thirds,
// the zw from its s16 table); on a new level the patch's draw list (mF8) and its arrays (from the level's pool) are
// swapped; then for each of the (level + 1)^2 vertices the cubic sums of the three tables (row weights, then column
// weights: the edge tables on the first and last row) are stored as the s16 position * 16 + 0.5, the colour bytes (rgb
// scaled by the patch type) and the s16 texture coordinates, and the arrays flushed
void patchTessellate(cTerrainPatch* patch) {
    sPatchGrid* grid = &gPatchControlGrid;
    f32 x, cellZ, cellX;
    u32 col;
    sVector4* out = gPatchTexCoordPoints.mPoints;
    sVector4* colour = gPatchColourPoints.mPoints;
    sVector4* point = gPatchPositionPoints.mPoints;
    const s16* height = patch->mHeights;
    const f32* offset = &grid->mOffsets[0].x;
    cellX = (int)((patch->mCell[0] & 3) * grid->mCellSpacing[0]);
    cellZ = (int)((patch->mCell[1] & 3) * grid->mCellSpacing[1]);
    for (int i = 0; i < 16; i++) {
        f32 y = psLoadS16Advance(&height);
        f32 z = offset[1] + cellZ;
        x = offset[0];
        x += cellX;
        y *= 0.0625f;
        z *= 0.0625f;
        x *= 0.0625f;
        offset += 2;
        point->x = x;
        point->y = y;
        point->z = z;
        point->w = 1.0f;
        point++;
    }
    const u8* source = patch->mColours[0];
    for (int i = 0; i < 16; i++) {
        colour->x = psLoadU8(&source[0]);
        colour->y = psLoadU8(&source[1]);
        colour->z = psLoadU8(&source[2]);
        colour->w = psLoadU8(&source[3]);
        source += 4;
        colour++;
    }
    // the corners and the edge points at thirds as gpnfSetRecord blends the grid's (corner pairs a, b, c, d)
    const u16* corners = (const u16*)patch->mA0;
    const s16* uvs = (const s16*)&corners[8];
    f32 ax, ay, bx, by, cx, cy, dx, dy;
    u16tof32(&corners[0], &ax);
    u16tof32(&corners[1], &ay);
    u16tof32(&corners[2], &bx);
    u16tof32(&corners[3], &by);
    u16tof32(&corners[4], &cx);
    u16tof32(&corners[5], &cy);
    u16tof32(&corners[6], &dx);
    u16tof32(&corners[7], &dy);
    f32 step = 0.33333334f;
    f32 step2 = step + step;
    f32 e1x = step * (bx - ax) + ax;
    f32 e1y = step * (by - ay) + ay;
    f32 g1x = step * (dx - cx) + cx;
    f32 g1y = step * (dy - cy) + cy;
    f32 e2x = step2 * (bx - ax) + ax;
    f32 e2y = lerpHeld(ay, by, step2);
    f32 g2x = step2 * (dx - cx) + cx;
    f32 g2y = step2 * (dy - cy) + cy;
    f32 t = 0.0f;
    for (int row = 0; row < 4; row++) {
        out[0].x = t * (cx - ax) + ax;
        out[0].y = t * (cy - ay) + ay;
        out[1].x = t * (g1x - e1x) + e1x;
        out[1].y = t * (g1y - e1y) + e1y;
        out[2].x = t * (g2x - e2x) + e2x;
        out[2].y = t * (g2y - e2y) + e2y;
        out[3].x = t * (dx - bx) + bx;
        out[3].y = t * (dy - by) + by;
        out[0].z = psLoadS16Q3(&uvs[0]);
        out[0].w = psLoadS16Q3(&uvs[1]);
        out[1].z = psLoadS16Q3(&uvs[2]);
        out[1].w = psLoadS16Q3(&uvs[3]);
        out[2].z = psLoadS16Q3(&uvs[4]);
        out[2].w = psLoadS16Q3(&uvs[5]);
        out[3].z = psLoadS16Q3(&uvs[6]);
        out[3].w = psLoadS16Q3(&uvs[7]);
        t += step;
        uvs += 8;
        out += 4;
    }
    const sVector4* leftWeights;
    const sVector4* rightWeights;
    // the detail level: the largest edge level
    u32 level = maxOf<s16>(maxOf<s16>(maxOf<s16>(patch->mByte104[0], patch->mByte104[1]), patch->mByte104[2]),
                           patch->mByte104[3]);
    u32 row;
    const sVector4* topWeights;
    const sVector4* bottomWeights;
    const sVector4* inner;
    if (level != patch->mPoolKind) {
        patch->mF8 = (u32)&gDetailLevelDrawLists[level];
        if (patch->mpArrays) {
            switch (gPatchLevelArrayKind[patch->mPoolKind]) {
            case 0:
                batchArrayPoolRelease(&gBatchArrayPoolSmall, patch->mpArrays, 2);
                break;
            case 1:
                batchArrayPoolRelease(&gBatchArrayPoolMedium, patch->mpArrays, 2);
                break;
            case 2:
            default:
                batchArrayPoolRelease(&gBatchArrayPoolLarge, patch->mpArrays, 2);
                break;
            }
            patch->mpArrays = 0;
        }
        switch (gPatchLevelArrayKind[level]) {
        case 0:
            patch->mpArrays = batchArrayPoolAcquire(&gBatchArrayPoolSmall, patch);
            break;
        case 1:
            patch->mpArrays = batchArrayPoolAcquire(&gBatchArrayPoolMedium, patch);
            break;
        case 2:
        default:
            patch->mpArrays = batchArrayPoolAcquire(&gBatchArrayPoolLarge, patch);
            break;
        }
        patch->mPoolKind = level;
    }
    u32* arrays = patch->mpArrays;
    if (arrays == 0) {
        return;
    }
    u8* positions = (u8*)arrays[0];
    if (positions == 0) {
        return;
    }
    u8* colours = (u8*)arrays[1];
    if (colours == 0) {
        return;
    }
    u8* coords = (u8*)arrays[2];
    if (coords == 0) {
        return;
    }
    // the edge levels read into locals, the right edge's table first
    u8 topLevel = patch->mByte104[0];
    u8 leftLevel = patch->mByte104[1];
    u8 bottomLevel = patch->mByte104[2];
    u8 rightLevel = patch->mByte104[3];
    rightWeights = gCurveWeightTables[level][rightLevel];
    topWeights = gCurveWeightTables[level][topLevel];
    leftWeights = gCurveWeightTables[level][leftLevel];
    bottomWeights = gCurveWeightTables[level][bottomLevel];
    inner = gCurveWeightTables[level][level];
    batchStateSetBlendFromType(patch);
    f32 type = (u8)patch->mType;
    f32 one = 1.0f;
    f32 typeOne = psMakePair(type, one);
    for (row = 0; row < level + 1; row++) {
        sVector4 pointRows[4];
        sVector4 colourRows[4];
        sVector4 coordRows[4];
        patchSumColumnsBy3(pointRows, gPatchPositionPoints.mPoints, &rightWeights[(int)row], &inner[(int)row],
                           &leftWeights[(int)row]);
        patchSumColumnsBy3(colourRows, gPatchColourPoints.mPoints, &rightWeights[(int)row], &inner[(int)row],
                           &leftWeights[(int)row]);
        patchSumColumnsBy3(coordRows, gPatchTexCoordPoints.mPoints, &rightWeights[(int)row], &inner[(int)row],
                           &leftWeights[(int)row]);
        const sVector4* columns;
        if (row == 0) {
            columns = topWeights;
        } else if (row == level) {
            columns = bottomWeights;
        } else {
            columns = inner;
        }
        for (col = 0; col < level + 1; col++) {
            u32 index = col + row * (patch->mPoolKind + 1);
            sVector4 vertexPoint;
            sVector4 vertexColour;
            sVector4 vertexCoord;
            // the sums in the order points, colours, coordinates, each passed the column's weights
            psCubicSum4WxyFirst(&vertexPoint, &pointRows[0], &pointRows[1], &pointRows[2], &pointRows[3],
                                &columns[(int)col]);
            psCubicSum4WxyFirst(&vertexColour, &colourRows[0], &colourRows[1], &colourRows[2], &colourRows[3],
                                &columns[(int)col]);
            psCubicSum4WxyFirst(&vertexCoord, &coordRows[0], &coordRows[1], &coordRows[2], &coordRows[3],
                                &columns[(int)col]);
            u8* colourOut = &colours[index * 4];
            psStoreColourScaledU8(colourOut, &vertexColour, type, typeOne);
            // the position: offset, each half scaled by 16, then stored
            __vec2x32float__ offset = psPair00(0.5f, 0.5f);
            __vec2x32float__ xy = psLoadPairVec(&vertexPoint.x);
            __vec2x32float__ zw = psLoadPairVec(&vertexPoint.z);
            xy = psMadds0Pair(xy, (__vec2x32float__)16.0f, offset);
            zw = psMadds0Pair(zw, (__vec2x32float__)16.0f, offset);
            u8* positionOut = &positions[index * 6];
            psStoreXyzS16Pairs(positionOut, xy, zw);
            psStoreVec4S16(&coords[index * 8], &vertexCoord);
        }
    }
    DCStoreRange(positions, (level + 1) * (level + 1) * 6);
    DCStoreRange(colours, (level + 1) * (level + 1) * 4);
    DCStoreRange(coords, (level + 1) * (level + 1) * 8);
}

int batchStateSyncAndCheckArrays(cTerrainPatch* state) {
    if (state->mWord104 != state->mWordFC) {
        state->mWordFC = state->mWord104;
        patchTessellate(state);
    }
    if (state->mpArrays) {
        switch (gPatchLevelArrayKind[state->mPoolKind]) {
        case 0:
            batchArrayStampFrame(state->mpArrays);
            break;
        case 1:
            batchArrayStampFrame(state->mpArrays);
            break;
        case 2:
        default:
            batchArrayStampFrame(state->mpArrays);
            break;
        }
    }
    int result = 0;
    if (state->mpArrays) {
        if (arraysComplete(state->mpArrays)) {
            result = 1;
        }
    }
    return result;
}

u32 chunkProbeGetFlag20(sChunkProbe* probe) {
    return probe->mFlag20;
}

void chunkProbeSetFlag21(sChunkProbe* probe, u32 value) {
    probe->mFlag21 = value;
}

u32 chunkProbeGetFlag21(sChunkProbe* probe) {
    return probe->mFlag21;
}

// element i of a four-float vector through the out-of-line accessor (wordArrayElementAt, sVector4's operator[])
static inline f32 element(sVector4& v, int i) {
    return *(f32*)wordArrayElementAt((u32*)&v, i);
}

// the same element by reference
static inline f32& elementRef(sVector4& v, int i) {
    return *(f32*)wordArrayElementAt((u32*)&v, i);
}

// the cubic Bernstein weights of t by value (bezierCalcCubicWeights writes them)
static inline sVector4 cubicWeights(f32 t) {
    sVector4 weights;
    bezierCalcCubicWeights(&weights.x, t);
    return weights;
}

// the bicubic patch at the position (relative to the chunk origin; x kept below 64): the probe's flags 0x20
// ask for the point (bit 0), the normal (bit 1, the cross product of the steps 0.01 along u and v) and the colour (bit 2,
// from the colour patch); the bits done are added to its flags 0x21
void patchEvaluateAtProbe(const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    u32 i;
    sVector2 offset;
    __ct__8sVector2Fv(&offset);
    sVec2 difference = vec2Sub(position, origin);
    vec2Copy((sVec2*)&offset, &difference);
    if (offset.x >= 64.0f) {
        offset.x = 63.0f;
    }
    f32 width = element(gPatchPositionPoints.mPoints[15], 0) - element(gPatchPositionPoints.mPoints[0], 0);
    f32 u = (offset.x - element(gPatchPositionPoints.mPoints[0], 0)) / width;
    f32 depth = element(gPatchPositionPoints.mPoints[15], 2) - element(gPatchPositionPoints.mPoints[0], 2);
    f32 v = (offset.y - element(gPatchPositionPoints.mPoints[0], 2)) / depth;
    sVector4 weightsU;
    __ct__8sVector4Fv(&weightsU);
    sVector4 weightsV;
    __ct__8sVector4Fv(&weightsV);
    sVector4 weightsUStep;
    __ct__8sVector4Fv(&weightsUStep);
    sVector4 weightsVStep;
    __ct__8sVector4Fv(&weightsVStep);
    sVector4 rows[4];
    vec4DefaultConstructPatch(&rows[0]);
    vec4DefaultConstructPatch(&rows[1]);
    vec4DefaultConstructPatch(&rows[2]);
    vec4DefaultConstructPatch(&rows[3]);
    sVector4 colourRows[4];
    vec4DefaultConstructPatch(&colourRows[0]);
    vec4DefaultConstructPatch(&colourRows[1]);
    vec4DefaultConstructPatch(&colourRows[2]);
    vec4DefaultConstructPatch(&colourRows[3]);
    sVector4 point;
    vec4DefaultConstructPatch(&point);
    sVector4 alongV;
    vec4DefaultConstructPatch(&alongV);
    sVector4 alongU;
    vec4DefaultConstructPatch(&alongU);
    sVector4 colour;
    vec4DefaultConstructPatch(&colour);
    assignVector(&weightsU, cubicWeights(u));
    assignVector(&weightsV, cubicWeights(v));
    assignVector(&weightsUStep, cubicWeights(0.01f + u));
    assignVector(&weightsVStep, cubicWeights(0.01f + v));
    for (i = 0; i < 4; i++) {
        patchCubicSumPoints2(&rows[i], &gPatchPositionPoints.mPoints[i * 4], &weightsU);
    }
    patchCubicSumPoints2(&point, rows, &weightsV);
    u32 asked = chunkProbeGetFlag20(probe);
    u32 done = chunkProbeGetFlag21(probe);
    if (asked & 1) {
        done |= 1;
        sVector4* position = chunkProbeGetPosition(probe);
        position->x = origin->x + element(point, 0);
        position->y = element(point, 1);
        position->z = origin->y + element(point, 2);
        position->w = 1.0f;
    }
    if (asked & 2) {
        done |= 2;
        patchCubicSumPoints2(&alongV, rows, &weightsVStep);
        for (i = 0; i < 4; i++) {
            patchCubicSumPoints2(&rows[i], &gPatchPositionPoints.mPoints[i * 4], &weightsUStep);
        }
        patchCubicSumPoints2(&alongU, rows, &weightsV);
        vec4SubInPlace(&alongV, &point);
        vec4SubInPlace(&alongU, &point);
        sVector4 normal;
        vec4DefaultConstructPatch(&normal);
        vec4CrossXyzInto(&normal, &alongV, &alongU);
        vec4NormaliseXyz(&normal);
        sVector4* out = chunkProbeGetNormal(probe);
        out->x = element(normal, 0);
        out->y = element(normal, 1);
        out->z = element(normal, 2);
        out->w = 1.0f;
    }
    if (asked & 4) {
        done |= 4;
        for (i = 0; i < 4; i++) {
            patchCubicSumPoints2(&colourRows[i], &gPatchColourPoints.mPoints[i * 4], &weightsU);
        }
        patchCubicSumPoints2(&colour, colourRows, &weightsV);
        probe->mColour[0] = (u8)elementRef(colour, 0);
        probe->mColour[1] = (u8)elementRef(colour, 1);
        probe->mColour[2] = (u8)elementRef(colour, 2);
        probe->mColour[3] = (u8)elementRef(colour, 3);
    }
    chunkProbeSetFlag21(probe, done);
}

void vec2Copy(sVec2* dst, const sVec2* src) {
    *dst = *src;
}

sVec2 vec2Sub(const sVec2* a, const sVec2* b) {
    sVec2 result;
    result.x = a->x - b->x;
    result.y = a->y - b->y;
    return result;
}

u32* wordArrayElementAt(u32* array, int index) {
    return array + index;
}

sVector4* chunkProbeGetPosition(sChunkProbe* probe) {
    return &probe->mPosition;
}

void vec4SubInPlace(sVector4* a, const sVector4* b) {
    psSubVec4(a, a, b);
}

// the six components read into locals first (a's x y z, then b's)
void vec4CrossXyzInto(sVector4* out, const sVector4* a, const sVector4* b) {
    f32 ax = a->x;
    f32 ay = a->y;
    f32 az = a->z;
    f32 bx = b->x;
    f32 by = b->y;
    f32 bz = b->z;
    out->x = ay * bz - az * by;
    out->y = az * bx - ax * bz;
    out->z = ax * by - ay * bx;
}

// xyz scaled to length 1 (no zero test), w kept
void vec4NormaliseXyz(sVector4* v) {
    psNormaliseVec3(v);
}

sVector4* chunkProbeGetNormal(sChunkProbe* probe) {
    return &probe->mNormal;
}

// scalar_ops.h's clampInPlace (its min / max by difference clash with this unit's own)
static inline f32 clampInPlace(f32 x, f32 lo, f32 hi) {
    f32 d = 0.0f;
    d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// the patch point under the position (relative to the chunk origin, clamped into the chunk) by a vertical ray
// through the patch tables (patchIntersectSegment); the hit back in the world, else the patches' own evaluation (patchEvaluateAtProbe)
// x and z are written to the start unclamped, then clamped in place. The start's y is set last,
// after the copy into the end
void patchProbeVerticalRay(const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    sSegment ray;
    ray.mStart.x = position->x - origin->x;
    ray.mStart.z = position->y - origin->y;
    ray.mStart.w = 1.0f;
    ray.mStart.x = clampInPlace(ray.mStart.x, 0.0f, 63.9999f);
    ray.mStart.z = clampInPlace(ray.mStart.z, 0.0f, 63.9999f);
    psCopyVec4HiSplit(&ray.mEnd, &ray.mStart);
    ray.mEnd.y = -1.0f;
    ray.mStart.y = 4000.0f;
    if (patchIntersectSegment(gPatchPositionPoints.mPoints, gPatchColourPoints.mPoints, origin, &ray, probe)) {
        probe->mPosition.x += origin->x;
        probe->mPosition.z += origin->y;
    } else {
        patchEvaluateAtProbe(position, origin, probe);
    }
}

// the 16 control points of a cell into the points table: the grid's offsets moved by the cell's place in its tile
// (the low two bits of its x / z index times the spacing), the heights between them, all scaled by 1/16
inline void sPatchGrid::setControlPoints(const u8* cell, const s16* height) {
    const f32* offset = &mOffsets[0].x;
    f32 cellX = (int)((cell[0] & 3) * mCellSpacing[0]);
    f32 cellZ = (int)((cell[1] & 3) * mCellSpacing[1]);
    sVector4* point = gPatchPositionPoints.mPoints;
    for (int i = 0; i < 16; i++) {
        f32 x, y, z;
        y = psLoadS16Advance(&height);
        x = offset[0];
        z = offset[1];
        x += cellX;
        z += cellZ;
        y *= 0.0625f;
        x *= 0.0625f;
        z *= 0.0625f;
        offset += 2;
        point->x = x;
        point->y = y;
        point->z = z;
        point->w = 1.0f;
        point++;
    }
}

// the patch's tables for a probe: its 16 control points, and its 16 colours when the probe asks for the colour
// (flag 4); returns the probe's requests
static inline u8 patchLoadTables(cTerrainPatch* patch, sChunkProbe* probe) {
    gPatchControlGrid.setControlPoints(patch->mCell, patch->mHeights);
    u8 asked = probe->mFlag20;
    if (asked & 4) {
        sVector4* colour = gPatchColourPoints.mPoints;
        const u8* source = patch->mColours[0];
        for (int i = 0; i < 16; i++) {
            colour->x = psLoadU8(&source[0]);
            colour->y = psLoadU8(&source[1]);
            colour->z = psLoadU8(&source[2]);
            colour->w = psLoadU8(&source[3]);
            source += 4;
            colour++;
        }
    }
    return asked;
}

// the patch's tables for the probe (patchLoadTables), then the point under the position
// (patchProbeVerticalRay); flag 8 also copies the patch's surface word into the probe
void patchLoadTablesAndProbe(cTerrainPatch* patch, const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    u8 asked = patchLoadTables(patch, probe);
    patchProbeVerticalRay(position, origin, probe);
    if (asked & 8) {
        probe->mFlag21 |= 8;
        probe->m28 = patch->mpSprite;
    }
}

void patchProbe(cTerrainPatch* patch, const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    patchLoadTablesAndProbe(patch, position, origin, probe);
    probe->mFlag21 &= ~0x10;
}

// the 64-unit tile of a coordinate (one below where the conversion rounds up)
static inline int tileOf(f32 v) {
    int tile = (s16)(kWorldToTile * (v - -2048.0f));
    if ((f32)((tile << 6) - 0x800) > v) {
        tile--;
    }
    return tile;
}

static inline u16 cellOf(f32 p, f32 o) {
    return (s16)(0.0625f * (p - o));
}

// the 16 control points of the cell's tile from its heights (s16, 1/16) and the grid offsets of the cell, w 1
// (the two probes without a patch)
static inline void patchFillPositionPoints(const u8* cell, const u16* samples) {
    sVector4* point = gPatchPositionPoints.mPoints;
    sPatchGrid* patchGrid = &gPatchControlGrid;
    f32 offsetX = (int)((cell[0] & 3) * patchGrid->mCellSpacing[0]);
    f32 offsetZ = (int)((cell[1] & 3) * patchGrid->mCellSpacing[1]);
    f32 x;
    const s16* height = (const s16*)samples;
    const f32* offset = &patchGrid->mOffsets[0].x;
    for (int i = 0; i < 16; i++) {
        f32 y = psLoadS16Advance(&height);
        f32 z = offset[1] + offsetZ;
        x = offset[0];
        x += offsetX;
        y *= 0.0625f;
        z *= 0.0625f;
        x *= 0.0625f;
        offset += 2;
        point->x = x;
        point->y = y;
        point->z = z;
        point->w = 1.0f;
        point++;
    }
}

// the probe at a position without a patch: the cell (16 units) of the position in its 64-unit tile, the
// tile's 16 heights from the world's collision grid (gridReadTileSamples) as the control points, then the point under
// the position (patchProbeVerticalRay) with the probe's normal and colour requests off; flag 0x10 marks the probe; no grid: the
// probe is cleared with y -1
template <class T> static inline T minOf(T a, T b) { return a < b ? a : b; }
void groundProbeWithoutPatch(const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    cCollisionMesh* grid = gWorldInstance->mpCollision;
    if (!grid) {
        probe->mFlag21 = 0;
        probe->mPosition.y = -1.0f;
        return;
    }
    u16 column = tileOf(origin->x);
    u16 row = tileOf(origin->y);
    u16 baseX = column << 2;
    u16 baseZ = row << 2;
    u16 cellX = cellOf(position->x, origin->x);
    u16 cellZ = cellOf(position->y, origin->y);
    cellX = maxOf<u16>(minOf<u16>(cellX, 3), 0);
    cellZ = maxOf<u16>(minOf<u16>(cellZ, 3), 0);
    u8 cell[2];
    baseX += cellX;
    baseZ += cellZ;
    cell[0] = baseX;
    cell[1] = baseZ;
    u16 samples[16];
    gridReadTileSamples(grid, cell, samples);
    patchFillPositionPoints(cell, samples);
    u8 asked = probe->mFlag20;
    probe->mFlag20 = asked & 3;
    patchProbeVerticalRay(position, origin, probe);
    probe->mFlag20 = asked;
    probe->mFlag21 |= 0x10;
}

// the four columns of the 4 x 4 control points summed with the weights (out[i] from points i, i + 4, i + 8,
// i + 12): the eight pair sums side by side, in place
void patchSumColumns(sVector4* out, const sVector4* points, const sVector4* weights) {
    psCubicSum4Columns(out, points, weights);
}

// each of the count weight vectors summed over the four rows (out[i] from rows 0-3 with weights[i])
void patchSumRows(sVector4* out, const sVector4* rows, const sVector4* weights, u32 count) {
    psSumRowsWeighted(out, rows, weights, count);
}

// the segment from start along direction (up to maxDistance times its length) against the triangle v0 v1
// v2 (Moller-Trumbore, with a tolerance of 1e-4): 0 if it misses; on a hit the probe's flags 0x20 ask for the point
// (bit 0), the colour (bit 2, from c0 c1 c2) and the face normal (bit 1); the probe's flags 0x21 become the bits done
// the colour bytes read through elementRef
int segmentIntersectTriangle(const sVector4* v0, const sVector4* v1, const sVector4* v2, const sVector4* c0, const sVector4* c1,
                const sVector4* c2, const sVector4* start, const sVector4* direction, sChunkProbe* probe,
                f32 maxDistance) {
    sVector4 edge1;
    vec4DefaultConstructPatch(&edge1);
    sVector4 edge2;
    vec4DefaultConstructPatch(&edge2);
    sVector4 p;
    vec4DefaultConstructPatch(&p);
    vec4SubInto(&edge1, v1, v0);
    vec4SubInto(&edge2, v2, v0);
    vec4CrossXyzInto(&p, direction, &edge2);
    f32 det = vec4DotXyzPaired(&edge1, &p);
    if (det < 1e-4f) {
        return 0;
    }
    sVector4 s;
    vec4DefaultConstructPatch(&s);
    vec4SubInto(&s, start, v0);
    f32 u = vec4DotXyzPaired(&s, &p);
    if (u < -1e-4f || u - det > 1e-4f) {
        return 0;
    }
    sVector4 q;
    vec4DefaultConstructPatch(&q);
    vec4CrossXyzInto(&q, &s, &edge1);
    f32 v = vec4DotXyzPaired(direction, &q);
    if (v < -1e-4f || (u + v) - det > 1e-4f) {
        return 0;
    }
    f32 t = vec4DotXyzPaired(&edge2, &q);
    if (t < 0.0f) {
        return 0;
    }
    f32 inverse = 1.0f / det;
    if (t * inverse > maxDistance) {
        return 0;
    }
    u *= inverse;
    v *= inverse;
    f32 w = 1.0f - (u + v);
    u32 asked = chunkProbeGetFlag20(probe);
    u32 done = chunkProbeGetFlag20(probe);
    sVector4 point;
    vec4DefaultConstructPatch(&point);
    sVector4 colour;
    vec4DefaultConstructPatch(&colour);
    sVector4 normal;
    vec4DefaultConstructPatch(&normal);
    if (asked & 1) {
        done |= 1;
        // w * v0 + u * v1 + v * v2 through the out-of-line operators
        vec4CopyFloats(&point, (const sVector4*)&vec4AddLanes(
            vec4AddLanes(vec4MulLanes(*(const sPlainVec4*)&sVector4(w), *(const sPlainVec4*)v0),
                         vec4MulLanes(*(const sPlainVec4*)&sVector4(u), *(const sPlainVec4*)v1)),
            vec4MulLanes(*(const sPlainVec4*)&sVector4(v), *(const sPlainVec4*)v2)));
        sVector4* position = chunkProbeGetPosition(probe);
        position->x = element(point, 0);
        position->y = element(point, 1);
        position->z = element(point, 2);
        position->w = 1.0f;
    }
    if (asked & 4) {
        done |= 4;
        vec4CopyFloats(&colour, (const sVector4*)&vec4AddLanes(
            vec4AddLanes(vec4MulLanes(*(const sPlainVec4*)&sVector4(w), *(const sPlainVec4*)c0),
                         vec4MulLanes(*(const sPlainVec4*)&sVector4(u), *(const sPlainVec4*)c1)),
            vec4MulLanes(*(const sPlainVec4*)&sVector4(v), *(const sPlainVec4*)c2)));
        u8* out = chunkProbeGetColour(probe);
        out[0] = (u8)elementRef(colour, 0);
        out[1] = (u8)elementRef(colour, 1);
        out[2] = (u8)elementRef(colour, 2);
        out[3] = (u8)elementRef(colour, 3);
    }
    if (asked & 2) {
        done |= 2;
        vec4CopyFloats(&point, (const sVector4*)&vec4SubLanes(*(const sPlainVec4*)v1, *(const sPlainVec4*)v0));
        vec4CopyFloats(&colour, (const sVector4*)&vec4SubLanes(*(const sPlainVec4*)v2, *(const sPlainVec4*)v0));
        vec4CrossXyzInto(&normal, &point, &colour);
        vec4NormaliseXyz(&normal);
        sVector4* out = chunkProbeGetNormal(probe);
        out->x = element(normal, 0);
        out->y = element(normal, 1);
        out->z = element(normal, 2);
        out->w = 1.0f;
    }
    chunkProbeSetFlag21(probe, done);
    return 1;
}

// a - b over four lanes
static inline void subtractLanes(void* t, const void* a, const void* b) {
    psSubVec4ReloadB(t, a, b);
}

// a - b over four lanes into a word-copied temporary (the paired-single operator- of the patch code; vec4SubLanes is its
// out-of-line copy)
static inline sPlainVec4 difference(const sVector4& a, const sVector4& b) {
    sPlainVec4 t;
    subtractLanes(&t, &a, &b);
    return t;
}

// a patch cell index from a coordinate in patch steps: below 3 and not negative
static inline u32 clampCell(u32 cell) {
    cell = cell >= 3 ? 3 : cell;
    return cell > 0 ? cell : 0;
}

static inline f32 minByDifference(f32 a, f32 b) { f32 r; f32 d = b - a; if (d >= 0.0f) { r = a; } else { r = b; } return r; }
static inline f32 maxByDifference(f32 a, f32 b) { f32 r; f32 d = a - b; if (d >= 0.0f) { r = a; } else { r = b; } return r; }

void vec4SubInto(sVector4* d, const sVector4* a, const sVector4* b) {
    psSubVec4(d, a, b);
}

f32 vec4DotXyzPaired(const sVector4* a, const sVector4* b) {
    return psDot3BFirst(a, b);
}

void vec4CopyFloats(sVector4* dst, const sVector4* src) {
    *dst = *src;
}

sPlainVec4 vec4AddLanes(const sPlainVec4& a, const sPlainVec4& b) {
    sPlainVec4 t;
    psAddVec4(&t, &a, &b);
    return t;
}

sPlainVec4 vec4MulLanes(const sPlainVec4& a, const sPlainVec4& b) {
    sPlainVec4 t;
    psMulVec4(&t, &a, &b);
    return t;
}

sVector4::sVector4(f32 value) {
    x = value;
    y = value;
    z = value;
    w = value;
}

u8* chunkProbeGetColour(sChunkProbe* probe) {
    return probe->mColour;
}

sPlainVec4 vec4SubLanes(const sPlainVec4& a, const sPlainVec4& b) {
    sPlainVec4 t;
    psSubVec4(&t, &a, &b);
    return t;
}

int segmentIntersectTriangleStrip(const sVector4* a, const sVector4* b, const sVector4* c, const sVector4* d, int count,
                const sVector4* start, const sVector4* direction, sChunkProbe* probe, f32 radius) {
    while (count-- != 0) {
        if (segmentIntersectTriangle(c, a + 1, a, d, b + 1, b, start, direction, probe, radius)) {
            return 1;
        }
        if (segmentIntersectTriangle(c, c + 1, a + 1, d, d + 1, b + 1, start, direction, probe, radius)) {
            return 1;
        }
        a++;
        b++;
        c++;
        d++;
    }
    return 0;
}

// the segment against the patch (points, colours: 4 x 4 control vectors): the cells (thirds of the patch)
// the segment's xz box covers are evaluated row by row through the weight table for three steps,
// two rows at a time as triangle strips (segmentIntersectTriangleStrip); 1 at the first hit (the probe filled), 0 for none or a
// segment of no length
#pragma opt_lifetimes off
int patchIntersectSegment(const sVector4* points, const sVector4* colours, const sVec2* origin, const sSegment* ray,
                sChunkProbe* probe) {
    sVector4 start = ray->mStart;
    sVector4 end = ray->mEnd;
    sPlainVec4 direction = difference(end, start);
    f32 z = direction.z;
    register f32 xy;
    register const void* pd = &direction.x;
    PS_LOAD_PAIR_INTO(xy, pd);
    f32 lengthSq = psLengthSqPair(xy, z);
    f32 length = fastSqrt(lengthSq);
    if (lengthSq > 0.0f) {
        f32 scale = 1.0f / length;
        psStorePair(&direction.x, psScalePair(xy, scale));
        z *= scale;
        direction.z = z;
    }
    if (length > 0.0f) {
        int rows;
        int count;
        const sVector4* weightsZ;
        const sVector4* weightsX;
        u32 x0, x1, z0, z1;
        sVector4 rayStart = ray->mStart;
        sPlainVec4 fromStart = difference(start, points[0]);
        sPlainVec4 fromEnd = difference(end, points[0]);
        f32 rangeX[2];
        f32 rangeZ[2];
        f32 a = 0.0625f * fromStart.x;
        f32 b = 0.0625f * fromEnd.x;
        rangeX[0] = minByDifference(a, b);
        rangeX[1] = maxByDifference(a, b);
        a = 0.0625f * fromStart.z;
        b = 0.0625f * fromEnd.z;
        rangeZ[0] = minByDifference(a, b);
        rangeZ[1] = maxByDifference(a, b);
        x0 = (u32)(3.0f * rangeX[0]);
        x1 = (u32)(3.0f * rangeX[1]) + 1;
        z0 = (u32)(3.0f * rangeZ[0]);
        z1 = (u32)(3.0f * rangeZ[1]) + 1;
        x0 = clampCell(x0);
        x1 = clampCell(x1);
        z0 = clampCell(z0);
        z1 = clampCell(z1);
        const sVector4* table = gCurveWeightTables[3][3];
        weightsZ = table + z0;
        count = x1 - x0 + 1;
        rows = z1 - z0;
        weightsX = table + x0;
        sVector4 pointsA[10];
        sVector4 coloursA[10];
        sVector4 pointsB[10];
        sVector4 coloursB[10];
        sVector4 pointColumns[4];
        sVector4 colourColumns[4];
        patchSumColumns(pointColumns, points, weightsZ);
        patchSumColumns(colourColumns, colours, weightsZ);
        patchSumRows(pointsA, pointColumns, weightsX, count);
        patchSumRows(coloursA, colourColumns, weightsX, count);
        weightsZ++;
        while (rows != 0) {
            patchSumColumns(pointColumns, points, weightsZ);
            patchSumColumns(colourColumns, colours, weightsZ);
            patchSumRows(pointsB, pointColumns, weightsX, count);
            patchSumRows(coloursB, colourColumns, weightsX, count);
            if (segmentIntersectTriangleStrip(pointsA, coloursA, pointsB, coloursB, count - 1, &rayStart, (sVector4*)&direction, probe,
                            length)) {
                return 1;
            }
            weightsZ++;
            if (--rows == 0) {
                continue;
            }
            patchSumColumns(pointColumns, points, weightsZ);
            patchSumColumns(colourColumns, colours, weightsZ);
            patchSumRows(pointsA, pointColumns, weightsX, count);
            patchSumRows(coloursA, colourColumns, weightsX, count);
            if (segmentIntersectTriangleStrip(pointsB, coloursB, pointsA, coloursA, count - 1, &rayStart, (sVector4*)&direction, probe,
                            length)) {
                return 1;
            }
            weightsZ++;
            rows--;
        }
    }
    return 0;
}
#pragma opt_lifetimes reset

struct sVector4Pair {
    sVector4 a;
    sVector4 b;
};

// the segment (world xz relative to the chunk) clipped to the 16-unit cell at corner, then against the patch
// (patchIntersectSegment); a hit's point back in the world (+ origin)
int patchIntersectSegmentInCell(const sSegment* segment, const sVec2* corner, const sVec2* origin, sChunkProbe* probe) {
    sSegment clipped;
    vec4PairCopy((sVector4Pair*)&clipped, (const sVector4Pair*)segment);
    if (clipped.mStart.x < corner->x) {
        f32 t = (corner->x - clipped.mStart.x) / (clipped.mEnd.x - clipped.mStart.x);
        vec3AddInPlace(&clipped.mStart, &vec4ScaleInto(vec3Sub(clipped.mEnd, clipped.mStart), t));
    }
    if (clipped.mStart.z < corner->y) {
        f32 t = (corner->y - clipped.mStart.z) / (clipped.mEnd.z - clipped.mStart.z);
        vec3AddInPlace(&clipped.mStart, &vec4ScaleInto(vec3Sub(clipped.mEnd, clipped.mStart), t));
    }
    if (clipped.mEnd.x < corner->x) {
        f32 t = (corner->x - clipped.mEnd.x) / (clipped.mStart.x - clipped.mEnd.x);
        vec3AddInPlace(&clipped.mEnd, &vec4ScaleInto(vec3Sub(clipped.mStart, clipped.mEnd), t));
    }
    if (clipped.mEnd.z < corner->y) {
        f32 t = (corner->y - clipped.mEnd.z) / (clipped.mStart.z - clipped.mEnd.z);
        vec3AddInPlace(&clipped.mEnd, &vec4ScaleInto(vec3Sub(clipped.mStart, clipped.mEnd), t));
    }
    if (clipped.mStart.x > 16.0f + corner->x) {
        f32 t = (16.0f + corner->x - clipped.mStart.x) / (clipped.mEnd.x - clipped.mStart.x);
        vec3AddInPlace(&clipped.mStart, &vec4ScaleInto(vec3Sub(clipped.mEnd, clipped.mStart), t));
    }
    if (clipped.mStart.z > 16.0f + corner->y) {
        f32 t = (16.0f + corner->y - clipped.mStart.z) / (clipped.mEnd.z - clipped.mStart.z);
        vec3AddInPlace(&clipped.mStart, &vec4ScaleInto(vec3Sub(clipped.mEnd, clipped.mStart), t));
    }
    if (clipped.mEnd.x > 16.0f + corner->x) {
        f32 t = (16.0f + corner->x - clipped.mEnd.x) / (clipped.mStart.x - clipped.mEnd.x);
        vec3AddInPlace(&clipped.mEnd, &vec4ScaleInto(vec3Sub(clipped.mStart, clipped.mEnd), t));
    }
    if (clipped.mEnd.z > 16.0f + corner->y) {
        f32 t = (16.0f + corner->y - clipped.mEnd.z) / (clipped.mStart.z - clipped.mEnd.z);
        vec3AddInPlace(&clipped.mEnd, &vec4ScaleInto(vec3Sub(clipped.mStart, clipped.mEnd), t));
    }
    clipped.mStart.x = mathClamp(clipped.mStart.x, corner->x, 16.0f + corner->x);
    clipped.mStart.z = mathClamp(clipped.mStart.z, corner->y, 16.0f + corner->y);
    clipped.mEnd.x = mathClamp(clipped.mEnd.x, corner->x, 16.0f + corner->x);
    clipped.mEnd.z = mathClamp(clipped.mEnd.z, corner->y, 16.0f + corner->y);
    if (patchIntersectSegment(gPatchPositionPoints.mPoints, gPatchColourPoints.mPoints, origin, &clipped, probe)) {
        probe->mPosition.x += origin->x;
        probe->mPosition.z += origin->y;
        return 1;
    }
    return 0;
}

void vec4PairCopy(sVector4Pair* dst, const sVector4Pair* src) {
    dst->a = src->a;
    dst->b = src->b;
}

// the segment against the patch: none when both ends are above the patch's highest point; otherwise the
// patch's tables (patchLoadTables), then the segment clipped to the patch's cell (patchIntersectSegmentInCell); on a
// hit flag 8 also copies the patch's surface word, and flag 0x10 is cleared
int patchProbeSegment(cTerrainPatch* patch, const sSegment* segment, const sVec2* corner, const sVec2* origin,
                sChunkProbe* probe) {
    if (segment->mStart.y > patch->mMaxHeight && segment->mEnd.y > patch->mMaxHeight) {
        return 0;
    }
    u8 asked = patchLoadTables(patch, probe);
    if (patchIntersectSegmentInCell(segment, corner, origin, probe)) {
        u8 flags = probe->mFlag21;
        if (asked & 8) {
            flags |= 8;
            probe->m28 = patch->mpSprite;
        }
        probe->mFlag21 = flags & ~0x10;
        return 1;
    }
    return 0;
}

// the segment against the ground without a patch: the heights of the cell at corner (in its 64-unit tile)
// from the world's collision grid as in groundProbeWithoutPatch, then the segment clipped to the cell (patchIntersectSegmentInCell) with the probe's
// normal and colour requests off; a hit marks the probe with flag 0x10; no grid: the probe is cleared with y -1
int groundProbeSegmentWithoutPatch(const sSegment* segment, const sVec2* corner, const sVec2* origin, sChunkProbe* probe) {
    cCollisionMesh* grid = gWorldInstance->mpCollision;
    if (!grid) {
        probe->mFlag21 = 0;
        probe->mPosition.y = -1.0f;
        return 0;
    }
    u16 column = tileOf(origin->x);
    u16 row = tileOf(origin->y);
    u16 baseX = column << 2;
    u16 baseZ = row << 2;
    u16 cellX = (u16)(0.0625f * corner->x);
    u16 cellZ = (u16)(0.0625f * corner->y);
    cellX = maxOf<u16>(minOf<u16>(cellX, 3), 0);
    cellZ = maxOf<u16>(minOf<u16>(cellZ, 3), 0);
    u8 cell[2];
    baseX += cellX;
    baseZ += cellZ;
    cell[0] = baseX;
    cell[1] = baseZ;
    u16 samples[16];
    gridReadTileSamples(grid, cell, samples);
    patchFillPositionPoints(cell, samples);
    u8 asked = probe->mFlag20;
    probe->mFlag20 = asked & 3;
    if (patchIntersectSegmentInCell(segment, corner, origin, probe)) {
        probe->mFlag20 = asked;
        probe->mFlag21 |= 0x10;
        return 1;
    }
    probe->mFlag20 = asked;
    return 0;
}

extern int gTevColourScale;

void batchStateSetBlendFromType(cTerrainPatch* state) {
    int one = gTevColourScale == 1;
    if (state->mType == 1) {
        int blend = 1;
        if (one) {
            blend = 2;
        }
        state->mBlend = blend;
    } else if (state->mType == 2) {
        state->mBlend = one != 0;
    } else if (state->mType == 4) {
        int blend = 3;
        if (one) {
            blend = 0;
        }
        state->mBlend = blend;
    }
}

void* gDefaultPatchSprite; // the sprite of patches without a material, made on first use from the default texture
extern void* gDefaultTexture;  // the default texture (drawState)

// the record's blocks, copied whole: halfword heights, word colours, the corners' and the texcoords' words
// (patchTessellate reads the record's corner and texcoord words as eight corner s16s and 32 texcoord s16s)
struct sPatchHeights {
    u16 mHeight[16];
};

struct sPatchColours {
    u32 mColour[16];
};

struct sPatchCorners {
    u32 mWord[4];
};

struct sPatchTexCoords {
    u32 mWord[16];
};

// a patch from its record: cell x z of the tile under position, the record's heights, colours and corner and
// texcoord words; the type from the brightest colour channel (1 from 0x7F, 2 from 0x3F, else 4); the height range scaled by
// 1/16; the sprite of the record's material (materials: sprite indices; out of range: the default sprite); the four
// edge midpoints of the patch (w 0.5) in mRow
void patchBuildFromRecord(cTerrainPatch* patch, int x, int z, const sChunkPatchInfo* info, const void* where, void* materials) {
    const sVector4* position = (const sVector4*)where;
    int tileX = (s16)(kWorldToTile * (position->x - -2048.0f));
    if ((f32)((tileX << 6) - 0x800) > position->x) {
        tileX--;
    }
    int tileZ;
    u16 column;
    column = tileX;
    tileZ = (s16)(kWorldToTile * (position->z - -2048.0f));
    if ((f32)((tileZ << 6) - 0x800) > position->z) {
        tileZ--;
    }
    u16 row = tileZ;
    u16 baseX = column << 2;
    u16 baseZ = row << 2;
    patch->mCell[0] = baseX + x;
    patch->mCell[1] = baseZ + z;
    *(sPatchHeights*)patch->mHeights = *(const sPatchHeights*)info->mHeights;
    *(sPatchColours*)patch->mColours = *(const sPatchColours*)info->mColours;
    *(sPatchCorners*)patch->mA0 = *(const sPatchCorners*)info->m60;
    *(sPatchTexCoords*)&patch->mA0[4] = *(const sPatchTexCoords*)&info->m60[4];
    u16 lowest = info->mHeights[0];
    u16 highest = lowest;
    u8 brightest = 0;
    brightest = maxOf<u32>(info->mColours[0][0], brightest);
    brightest = maxOf<u32>(info->mColours[0][1], brightest);
    brightest = maxOf<u32>(info->mColours[0][2], brightest);
    for (u32 i = 1; i < 16; i++) {
        u16 height = info->mHeights[(int)i];
        lowest = minOf<u16>(lowest, height);
        highest = maxOf<u16>(highest, height);
        brightest = maxOf<u32>(info->mColours[(int)i][0], brightest);
        brightest = maxOf<u32>(info->mColours[(int)i][1], brightest);
        brightest = maxOf<u32>(info->mColours[(int)i][2], brightest);
    }
    if (brightest >= 0x7F) {
        patch->mType = 1;
    } else if (brightest >= 0x3F) {
        patch->mType = 2;
    } else {
        patch->mType = 4;
    }
    batchStateSetBlendFromType(patch);
    f32 low = 0.0625f * lowest;
    f32 high = 0.0625f * highest;
    patch->mMinHeight = low;
    patch->mMaxHeight = high;
    int material = info->mMaterial;
    u32 count;
    if (material < 0 || (u32)material >= (count = gWorldInstance->mMaterialCount)) {
        if (!gDefaultPatchSprite) {
            void* sprite = spriteFreelistTake(0x4C);
            if (sprite) {
                sprite = spriteConstructFromTexture(sprite, gDefaultTexture);
            }
            gDefaultPatchSprite = sprite;
        }
        patch->mpSprite = (u32)gDefaultPatchSprite;
    } else {
        patch->mpSprite = (u32)spriteFromIndex(((const u16*)materials)[material]);
    }
    sPatchGrid* patchGrid = &gPatchControlGrid;
    f32 cellX, cellZ, x3, z3, x0, z0, half;
    register f32 h3, h0;
    f32 x12;
    register f32 h12;
    f32 z12, x15;
    register f32 h15;
    f32 z15;
    f32 mx0, my0, mz0, mx1, mz1, my1, mx2, my2, mz2, mx3, my3, mz3;
    cellX = (int)((patch->mCell[0] & 3) * patchGrid->mCellSpacing[0]);
    cellZ = (int)((patch->mCell[1] & 3) * patchGrid->mCellSpacing[1]);
    const f32* corner3 = &patchGrid->mOffsets[3].x;
    const f32* corner0 = &patchGrid->mOffsets[0].x;
    const f32* corner12 = &patchGrid->mOffsets[12].x;
    const f32* corner15 = &patchGrid->mOffsets[15].x;
    register const s16* height3;
    register const s16* heights = patch->mHeights;
    register const s16* height12;
    register const s16* height15;
    x3 = corner3[0];
    z3 = corner3[1];
    height3 = &heights[3];
    PS_LOAD_S16_INTO(h3, height3);
    x3 += cellX;
    z3 += cellZ;
    x0 = corner0[0];
    z0 = corner0[1];
    PS_LOAD_S16_INTO(h0, heights);
    x0 += cellX;
    z0 += cellZ;
    x12 = corner12[0];
    z12 = corner12[1];
    height12 = &heights[12];
    PS_LOAD_S16_INTO(h12, height12);
    x12 += cellX;
    z12 += cellZ;
    x15 = corner15[0];
    z15 = corner15[1];
    height15 = &heights[15];
    PS_LOAD_S16_INTO(h15, height15);
    x15 += cellX;
    z15 += cellZ;
    half = 0.03125f;
    mx0 = half * (x0 + x3);
    my0 = half * (h0 + h3);
    mz0 = half * (z0 + z3);
    mx1 = half * (x3 + x15);
    patch->mRow[0].x = mx0 + position->x;
    patch->mRow[0].z = mz0 + position->z;
    patch->mRow[0].w = 0.5f;
    my1 = half * (h3 + h15);
    mz1 = half * (z3 + z15);
    mx2 = half * (x15 + x12);
    patch->mRow[1].x = mx1 + position->x;
    patch->mRow[1].y = my1;
    patch->mRow[1].z = mz1 + position->z;
    my2 = half * (h15 + h12);
    mz2 = half * (z15 + z12);
    mx3 = half * (x12 + x0);
    my3 = half * (h12 + h0);
    mz3 = half * (z12 + z0);
    patch->mRow[0].y = my0;
    patch->mRow[1].w = 0.5f;
    patch->mRow[2].x = mx2 + position->x;
    patch->mRow[2].y = my2;
    patch->mRow[2].z = mz2 + position->z;
    patch->mRow[2].w = 0.5f;
    patch->mRow[3].x = mx3 + position->x;
    patch->mRow[3].y = my3;
    patch->mRow[3].z = mz3 + position->z;
    patch->mRow[3].w = 0.5f;
    patch->mClip = 0;
}

// the bytes per index of a list of count indices: one below 0xFF, else two
static inline u32 indexWidth(u32 count) {
    return count < 0xFF ? 1 : 2;
}

// the display list of a strip of count indices of the given width (four per vertex), 32-byte aligned, plus 0x40
static inline u32 stripListSize(u32 count, u32 width) {
    return ((width * (count * 4) + 3 + 0x1F) & ~0x1F) + 0x40;
}

extern sVector4 gOrigin;

// the default state (the world chunk's array constructor calls it for its 16 patches)
cTerrainPatch::cTerrainPatch() {
    mRow[0] = gOrigin;
    mRow[1] = gOrigin;
    mRow[2] = gOrigin;
    mRow[3] = gOrigin;
    mpArrays = 0;
    mF8 = 0;
    mByteFC[0] = 0;
    mByteFC[1] = 0;
    mByteFC[2] = 0;
    mByteFC[3] = 0;
    mPoolKind = 0;
    mClip = 0;
    mBlend = 1;
    mType = 1;
    mLow = 0;
    mKind = 0;
    mTevStageFlags = 0;
    mByte104[0] = 0;
    mByte104[1] = 0;
    mByte104[2] = 0;
    mByte104[3] = 0;
    mpSprite = 0;
    mCell[0] = 0;
    mCell[1] = 0;
    mMinHeight = 0.0f;
    mMaxHeight = 0.0f;
}

void batchArrayPoolRelease(cBatchArrayPool<sBatchArrayEntry>* pool, u32* payload, int delay);

// cTerrainPatch's destructor (the world chunk's array destructor calls it), under its mangled name as a C function
extern "C" cTerrainPatch* __dt__13cTerrainPatchFv(cTerrainPatch* state, int flag) {
    if (state) {
        if (state->mpArrays) {
            switch (gPatchLevelArrayKind[state->mPoolKind]) {
            case 0:
                batchArrayPoolRelease(&gBatchArrayPoolSmall, state->mpArrays, 0);
                break;
            case 1:
                batchArrayPoolRelease(&gBatchArrayPoolMedium, state->mpArrays, 0);
                break;
            case 2:
            default:
                batchArrayPoolRelease(&gBatchArrayPoolLarge, state->mpArrays, 0);
                break;
            }
            state->mpArrays = 0;
        }
        if (flag > 0) {
            heapReleaseNoop(state, 0x118, 1, 10);
        }
    }
    return state;
}

void arrayFillWordRange(u32* array, u32 lo, u32 hi, u32 value) {
    u32* p = array + lo;
    for (; lo <= hi; lo++) {
        *p++ = value;
    }
}

// the patch system's set-up (once: while the arena does not exist): the cubic weight tables for 3 to 9 steps,
// each split n = 1..steps ways (block [steps][n]: steps + 1 weight vectors at (i * n / steps) / n), the kind table (patch
// sizes up to 3, 6 and 9 steps in kinds 0, 1 and 2), the three array pools and the arena for all their arrays
void patchSystemInit() {
    if (gBatchArenaStart != 0) {
        return;
    }
    drawListPrimitiveSetMode(1);
    u32 total = 0;
    u32 i;
    u32 n;
    u32 steps;
    for (steps = 3; steps <= 9; steps++) {
        for (n = 1; n <= steps; n++) {
            for (i = 0; i <= steps; i++) {
                total++;
            }
        }
    }
    heapAlignTop(0x40, 1, 10);
    gPatchWeightBlock = (u32)heapAlloc(total * sizeof(sVector4), 1, 10);
    heapAlignTop(0x40, 1, 10);
    sVector4* weights = (sVector4*)gPatchWeightBlock;
    for (steps = 3; steps <= 9; steps++) {
        for (n = 1; n <= steps; n++) {
            gCurveWeightTables[steps][n] = weights;
            for (i = 0; i <= steps; i++) {
                sVector4 curve;
                bezierCalcCubicWeights(&curve.x, (f32)(i * n / steps) / (f32)n);
                psCopyVec4(weights, &curve);
                weights++;
            }
        }
    }
    arrayFillWordRange((u32*)gPatchLevelArrayKind, 0, gBatchArrayPatchSizes[0], 0);
    arrayFillWordRange((u32*)gPatchLevelArrayKind, gBatchArrayPatchSizes[0] + 1, gBatchArrayPatchSizes[1], 1);
    arrayFillWordRange((u32*)gPatchLevelArrayKind, gBatchArrayPatchSizes[1] + 1, gBatchArrayPatchSizes[2], 2);
    batchArrayPoolInit(&gBatchArrayPoolSmall, gBatchArrayPoolCapacities[0], (void (*)(void*, void*))batchArraysAllocFromArena,
                       (void (*)(void*, void*))batchArraysClear, (void (*)(void*, void*, void*))batchStateClearArrays,
                       (void*)((gBatchArrayPatchSizes[0] + 1) * (gBatchArrayPatchSizes[0] + 1)), 1);
    batchArrayPoolInit(&gBatchArrayPoolMedium, gBatchArrayPoolCapacities[1], (void (*)(void*, void*))batchArraysAllocFromArena,
                       (void (*)(void*, void*))batchArraysClear, (void (*)(void*, void*, void*))batchStateClearArrays,
                       (void*)((gBatchArrayPatchSizes[1] + 1) * (gBatchArrayPatchSizes[1] + 1)), 1);
    batchArrayPoolInit(&gBatchArrayPoolLarge, gBatchArrayPoolCapacities[2], (void (*)(void*, void*))batchArraysAllocFromArena,
                       (void (*)(void*, void*))batchArraysClear, (void (*)(void*, void*, void*))batchStateClearArrays,
                       (void*)((gBatchArrayPatchSizes[2] + 1) * (gBatchArrayPatchSizes[2] + 1)), 1);
    gBatchArenaSize = 0;
    u32 positions;
    u32 normals;
    u32 texcoords;
    batchArraysCalcSizes(&positions, &normals, &texcoords, (gBatchArrayPatchSizes[0] + 1) * (gBatchArrayPatchSizes[0] + 1));
    gBatchArenaSize += (texcoords + (positions + normals)) * batchArrayPoolGetCount(&gBatchArrayPoolSmall);
    batchArraysCalcSizes(&positions, &normals, &texcoords, (gBatchArrayPatchSizes[1] + 1) * (gBatchArrayPatchSizes[1] + 1));
    gBatchArenaSize += (texcoords + (positions + normals)) * batchArrayPoolGetCount(&gBatchArrayPoolMedium);
    batchArraysCalcSizes(&positions, &normals, &texcoords, (gBatchArrayPatchSizes[2] + 1) * (gBatchArrayPatchSizes[2] + 1));
    gBatchArenaSize += (texcoords + (positions + normals)) * batchArrayPoolGetCount(&gBatchArrayPoolLarge);
    gBatchArenaSize = (gBatchArenaSize + 0x40 + 0x3F) & ~0x3F;
    heapAlignTop(0x40, 1, 4);
    gBatchArenaNext = gBatchArenaStart = (u8*)heapAlloc(gBatchArenaSize, 1, 4);
}

// the draw lists for patches of 3 to 9 steps in one block: each
// strip's indices (patchBuildStripIndices), its display list (the strip drawn with the position, normal, colour and texture
// coordinate indices all from it, as bytes below 0xFF indices) and the fan's indices (patchBuildLineIndices)
void patchBuildDrawLists() {
    int steps;
    u32 size = 0;
    for (steps = 3; steps <= 9; steps++) {
        sDrawListEntry* entry = &gDetailLevelDrawLists[steps];
        entry->mStripCount = patchCountStripIndices(steps);
        size += entry->mStripCount * 2;
        entry->mFanCount = patchCountLineIndices(steps);
        size += entry->mFanCount * 2;
        size += stripListSize(entry->mStripCount, indexWidth(entry->mStripCount));
    }
    heapAlignTop(0x40, 0, 10);
    gPatchDrawListBuffer = (u8*)heapAlloc(size, 0, 10);
    DCInvalidateRange(gPatchDrawListBuffer, size);
    u8* buffer = gPatchDrawListBuffer;
    for (steps = 3; steps <= 9; steps++) {
        sDrawListEntry* entry = &gDetailLevelDrawLists[steps];
        u32 count = entry->mStripCount;
        entry->mpStrip = (u16*)buffer;
        buffer += count * 2;
        patchBuildStripIndices(entry->mpStrip, steps);
        buffer = (u8*)(((u32)buffer + 0x1F) & ~0x1F);
        u32 width = indexWidth(count);
        entry->mpFlags = buffer;
        GXBeginDisplayList(buffer, stripListSize(count, width));
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT7, count);
        for (u32 i = 0; i < count; i++) {
            if (width == 1) {
                u8 index = entry->mpStrip[i];
                GXPosition1x8(index);
                GXNormal1x8(index);
                GXColor1x8(index);
                GXTexCoord1x8(index);
            } else {
                u16 index = entry->mpStrip[i];
                GXPosition1x16(index);
                GXNormal1x16(index);
                GXColor1x16(index);
                GXTexCoord1x16(index);
            }
        }
        entry->mListSize = GXEndDisplayList();
        buffer += entry->mListSize;
    }
    for (steps = 3; steps <= 9; steps++) {
        sDrawListEntry* entry = &gDetailLevelDrawLists[steps];
        entry->mpFan = (u16*)buffer;
        buffer += entry->mFanCount * 2;
        patchBuildLineIndices(entry->mpFan, steps);
    }
}

// the patch system's shut-down: the three array pools, the arena and the weight tables released
void patchSystemShutDown() {
    gPatchControlGrid.mCC = 0;
    if (gBatchArenaStart == 0) {
        return;
    }
    batchArrayPoolShutDown(&gBatchArrayPoolSmall);
    batchArrayPoolShutDown(&gBatchArrayPoolMedium);
    batchArrayPoolShutDown(&gBatchArrayPoolLarge);
    if (gBatchArenaStart) {
        heapReleaseNoop(gBatchArenaStart, gBatchArenaSize, 1, 10);
    }
    gBatchArenaNext = 0;
    gBatchArenaStart = 0;
    gBatchArenaSize = 0;
    int i;
    u32 n;
    u32 steps;
    u32 total = 0;
    for (steps = 3; steps <= 9; steps++) {
        for (n = 1; n <= steps; n++) {
            for (i = 0; i <= steps; i++) {
                total++;
            }
        }
    }
    if (gPatchWeightBlock) {
        heapReleaseNoop((void*)gPatchWeightBlock, total * sizeof(sVector4), 1, 10);
        gPatchWeightBlock = 0;
    }
}

void batchArrayPoolReset(cBatchArrayPool<sBatchArrayEntry>* pool);

void batchArenaReset() {
    if (gBatchArenaStart) {
        gxWaitForDrawDone();
        batchArrayPoolReset(&gBatchArrayPoolSmall);
        batchArrayPoolReset(&gBatchArrayPoolMedium);
        batchArrayPoolReset(&gBatchArrayPoolLarge);
        gBatchArenaNext = gBatchArenaStart;
    }
}

void patchEdgesMergeMax(cTerrainPatch* m, cTerrainPatch* a, cTerrainPatch* b, cTerrainPatch* c, cTerrainPatch* d) {
    if (a) {
        f32 mine;
        f32 theirs = a->mRow[1].w;
        mine = m->mRow[3].w;
        f32 diff = mine - theirs;
        f32 w = diff >= 0.0f ? mine : theirs;
        a->mRow[1].w = w;
        m->mRow[3].w = w;
    }
    if (b) {
        f32 mine;
        f32 theirs = b->mRow[3].w;
        mine = m->mRow[1].w;
        f32 diff = mine - theirs;
        f32 w = diff >= 0.0f ? mine : theirs;
        b->mRow[3].w = w;
        m->mRow[1].w = w;
    }
    if (c) {
        f32 mine;
        f32 theirs = c->mRow[2].w;
        mine = m->mRow[0].w;
        f32 diff = mine - theirs;
        f32 w = diff >= 0.0f ? mine : theirs;
        c->mRow[2].w = w;
        m->mRow[0].w = w;
    }
    if (d) {
        f32 mine;
        f32 theirs = d->mRow[0].w;
        mine = m->mRow[2].w;
        f32 diff = mine - theirs;
        f32 w = diff >= 0.0f ? mine : theirs;
        d->mRow[0].w = w;
        m->mRow[2].w = w;
    }
}

}

extern "C" {

void batchArrayPoolBuildFreeChain(cBatchArrayPool<sBatchArrayEntry>* pool);
void batchArrayPoolReset(cBatchArrayPool<sBatchArrayEntry>* pool);
void batchArrayPoolPushFree(sBatchArrayEntry* entry, cBatchArrayPool<sBatchArrayEntry>* pool);
void batchArrayPoolShutDown(cBatchArrayPool<sBatchArrayEntry>* pool);

int batchArrayPoolInit(cBatchArrayPool<sBatchArrayEntry>* pool, u32 count, void (*acquire)(void*, void*), void (*init)(void*, void*),
                       void (*exit)(void*, void*, void*), void* arg, int heap) {
    pool->mpAcquire = acquire;
    pool->mCount = count;
    pool->mpInit = init;
    pool->mpExit = exit;
    pool->mpArg = arg;
    pool->mHeap = heap;
    pool->mpEntries = (sBatchArrayEntry*)heapAlloc(count * sizeof(sBatchArrayEntry), heap, 10);
    if (pool->mpEntries) {
        batchArrayPoolBuildFreeChain(pool);
        return 1;
    }
    return 0;
}

void batchArrayPoolShutDown(cBatchArrayPool<sBatchArrayEntry>* pool) {
    batchArrayPoolReset(pool);
    heapReleaseNoop(pool->mpEntries, pool->mCount * sizeof(sBatchArrayEntry), pool->mHeap, 10);
    pool->mCount = 0;
    pool->mpEntries = 0;
    pool->mpFree = 0;
    pool->mFreeCount = 0;
    pool->mpAcquire = 0;
    pool->mpInit = 0;
    pool->mpExit = 0;
    pool->mpArg = 0;
}

void batchArrayPoolReset(cBatchArrayPool<sBatchArrayEntry>* pool) {
    queuedCallsRunMatching((void (*)(void*, void*))batchArrayPoolPushFree, pool);
    for (u32 i = 0; i < pool->mCount; i++) {
        if (pool->mpEntries[i].mpUsed) {
            pool->mpExit(pool->mpEntries[i].mpUsed, &pool->mpEntries[i].mPayload, pool->mpArg);
        }
        pool->mpInit(&pool->mpEntries[i].mPayload, pool->mpArg);
        pool->mpEntries[i].mpNext = 0;
        pool->mpEntries[i].mStamp = 0;
        pool->mpEntries[i].m08 = 0;
        pool->mpEntries[i].mpUsed = 0;
    }
    batchArrayPoolBuildFreeChain(pool);
}

// an entry for user: the first free one (filled by mpAcquire), else the oldest in use (stamp) after mpExit
// gives it back; its payload, or 0 when every entry is waiting to be freed
u32* batchArrayPoolAcquire(cBatchArrayPool<sBatchArrayEntry>* pool, void* user) {
    sBatchArrayEntry* entry = pool->mpFree;
    if (entry) {
        pool->mpFree = entry->mpNext;
        entry->mpNext = 0;
        pool->mpAcquire(entry->mPayload, pool->mpArg);
        pool->mFreeCount--;
    } else {
        entry = 0;
        for (u32 i = 0; i < pool->mCount; i++) {
            sBatchArrayEntry* candidate = &pool->mpEntries[i];
            if (candidate->m08 == 1 && (!entry || candidate->mStamp < entry->mStamp)) {
                entry = candidate;
            }
        }
        if (!entry) {
            return 0;
        }
        pool->mpExit(entry->mpUsed, entry->mPayload, pool->mpArg);
    }
    entry->mpUsed = user;
    entry->m08 = 1;
    entry->mStamp = 0;
    return entry->mPayload;
}

void batchArrayPoolRelease(cBatchArrayPool<sBatchArrayEntry>* pool, u32* payload, int delay) {
    sBatchArrayEntry* entry = (sBatchArrayEntry*)((u8*)payload - 0x10);
    u32 now = gFrameCounter;
    if (entry->mStamp + delay < now) {
        batchArrayPoolPushFree(entry, pool);
    } else if (queuedCallsPush((void (*)(void*, void*))batchArrayPoolPushFree, entry, pool, now + delay)) {
        entry->m08 = 2;
        entry->mpUsed = 0;
    } else {
        batchArrayPoolPushFree(entry, pool);
    }
}

void batchArrayStampFrame(u32* payload) {
    ((sBatchArrayEntry*)((u8*)payload - 0x10))->mStamp = gFrameCounter;
}

u32 batchArrayPoolGetCount(cBatchArrayPool<sBatchArrayEntry>* pool) {
    return pool->mCount;
}

void batchArrayPoolPushFree(sBatchArrayEntry* entry, cBatchArrayPool<sBatchArrayEntry>* pool) {
    entry->mpNext = pool->mpFree;
    entry->mpUsed = 0;
    entry->m08 = 0;
    pool->mpFree = entry;
    pool->mFreeCount++;
}

void batchArrayPoolBuildFreeChain(cBatchArrayPool<sBatchArrayEntry>* pool) {
    pool->mFreeCount = pool->mCount;
    memset(pool->mpEntries, 0, pool->mCount * sizeof(sBatchArrayEntry));
    pool->mpFree = pool->mpEntries;
    for (u32 i = 0; i < pool->mFreeCount - 1; i++) {
        pool->mpEntries[i].mpNext = &pool->mpEntries[i + 1];
        pool->mpEntries[i].m08 = 0;
    }
    pool->mpEntries[pool->mFreeCount - 1].mpNext = 0;
    pool->mpEntries[pool->mFreeCount - 1].m08 = 0;
}

}

template <class T> cBatchArrayPool<T>::cBatchArrayPool() {
    mpEntries = 0;
    mpFree = 0;
    mCount = 0;
}

template <class T> cBatchArrayPool<T>::~cBatchArrayPool() {
    batchArrayPoolShutDown(this);
}
