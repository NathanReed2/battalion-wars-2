// The world's chunks: the "World Chunk" freelist (0x11A0-byte chunks of 4 x 4 patches, one per cell of the world's grid).
#include "game/sHeapArena.h"
#include "game/cFreelist.h"
#include "game/cWorldChunk.h"
#include "game/sFreelistSlot.h"
#include "game/sprite_calls.h"
#include "game/skinning_calls.h"
#include "game/sU8Color.h"
#include "game/sU8ColorInit.h"
#include "game/sVector4.h"
#include "game/net/sVec2.h"
#include "game/net/libc.h"
#include "game/cBezierDecal.h"
#include "game/sChunkProbe.h"
#include "game/sChunkSpot.h"
#include "game/sChunkBox.h"
#include "game/sChunkPatchInfo.h"
#include "game/sSegment.h"
#include "game/physics_calls.h"
#include "game/kuju_ps.h"
#include "game/cSceneRenderer.h"
#include "game/cWorld.h"
#include "game/cFrustum.h"
#include "game/cViewer.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cBatchArrayPool.h"
#include "game/cLog.h"
#include "game/drawState.h"
#include "game/terrainParticleGrid.h"
#include "game/video.h"
#include "game/cRenderTarget.h"
#include "game/cCutsceneSkip.h"

extern f32 gPatchFarClipPlane[4];                     // clip plane (x, y, z, d)

// the two colours are made at start-up: the static initialiser stores their bytes
sU8ColorInit kColourGreen(0, 255, 0, 255);      // green
sU8ColorInit kColourRed(255, 0, 0, 255);      // red
cFreelist* sWorldChunkFreelist;                        // the "World Chunk" freelist

void* cWorldChunk::operator new(u32) {
    if (sWorldChunkFreelist && sWorldChunkFreelist->mFreeCount) {
        return freelistTake(sWorldChunkFreelist, 0);
    }
    return 0;
}

// a chunk given back is freed once the frame after its last use is over
void cWorldChunk::operator delete(void* chunk) {
    u32 frame = gFrameCounter;
    if (((cWorldChunk*)chunk)->mLastUsed + 2 < frame) {
        freelistRelease(sWorldChunkFreelist, chunk);
    } else if (!queuedCallsPush((void (*)(void*, void*))freelistReleaseSwapped, chunk, sWorldChunkFreelist, frame + 2)) {
        freelistRelease(sWorldChunkFreelist, chunk);
    }
}

u32 worldChunkGetFreeCount() {
    if (sWorldChunkFreelist) {
        return sWorldChunkFreelist->mFreeCount;
    }
    return 0;
}

cWorldChunk::cWorldChunk() {
    mHeights.mMin = 0.0f;
    mHeights.mMax = 0.0f;
    mLastUsed = 0;
    mbBlank = 0;
    mpExtra = 0;
    mKinds = 0;
}

cWorldChunk::~cWorldChunk() {
    if (mpExtra) {
        particleGridDestroy(mpExtra, 1);
        mpExtra = 0;
    }
}

int worldChunkCreateFreelist(u32 bytes) {
    u32 count = bytes / sizeof(cWorldChunk);
    heapAlignTop(0x20, 1, 10);
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cWorldChunk), count, 1, "World Chunk", 4);
    }
    sWorldChunkFreelist = freelist;
    if (freelist) {
        return 1;
    }
    return 0;
}

void worldChunkDestroy(cWorldChunk* chunk) {
    delete chunk;
}

void worldChunksFreeAll() {
    gxWaitForDrawDone();
    queuedCallsRunMatching((void (*)(void*, void*))freelistReleaseSwapped, sWorldChunkFreelist);
    freelistForEach(sWorldChunkFreelist, (cFreelistVisitor)worldChunkDestroy, 0);
    queuedCallsRunMatching((void (*)(void*, void*))freelistReleaseSwapped, sWorldChunkFreelist);
}

void worldChunkDestroyFreelist() {
    if (sWorldChunkFreelist) {
        worldChunksFreeAll();
        freelistDestroy(sWorldChunkFreelist, 1);
        sWorldChunkFreelist = 0;
    }
}

cWorldCell::cWorldCell() {
    mpData = 0;
    mbReadQueued = 0;
    memset(this, 0xFF, 0x20);
}

inline void cWorldCell::operator delete(void*) {}      // empty: the destructor has no delete path

cWorldCell::~cWorldCell() {
    release();
}

// makes the cell's chunk when there is none
bool cWorldCell::ensureData() {
    void* data = mpData;
    if (!data) {
        data = new cWorldChunk;
        mpData = data;
    }
    return data != 0;
}

void cWorldCell::release() {
    if (mpData) {
        delete (cWorldChunk*)mpData;
        mpData = 0;
    }
    mbReadQueued = 0;
}

// the position set member by member (the four-float constructor loads origin->y first)
void worldChunkBuildPatch(cWorldChunk* chunk, int x, int z, const sChunkPatchInfo* info, const sVec2* origin, void* arg) {
    sVector4 position;
    position.x = origin->x;
    position.y = 0.0f;
    position.z = origin->y;
    position.w = 0.0f;
    patchBuildFromRecord(&chunk->mGrid.mPatches[z][x], x, z, info, &position, arg);
}

// the minimum's difference is made after the maximum's running value (minByDifference's select one level down, a
// plain unit)
void worldChunkBuildPatches(cWorldChunk* chunk, const sChunkPatchInfo* info, const sVec2* origin, void* arg, bool blank) {
    chunk->mbBlank = blank;
    u32 x;
    for (u32 z = 0; z < 4; z++) {
        for (x = 0; x < 4; x++) {
            worldChunkBuildPatch(chunk, x, z, info + z * 4 + x, origin, arg);
        }
    }
    chunk->mHeights.mMin = chunk->mGrid.mPatches[0][0].mMinHeight;
    chunk->mHeights.mMax = chunk->mGrid.mPatches[0][0].mMaxHeight;
    for (int z = 0; z < 4; z++) {
        for (int x = 0; x < 4; x++) {
            cTerrainPatch* patch = &chunk->mGrid.mPatches[z][x];
            chunk->mHeights.mMin = minByDifference(chunk->mHeights.mMin, patch->mMinHeight);
            chunk->mHeights.mMax = maxByDifference(chunk->mHeights.mMax, patch->mMaxHeight);
        }
    }
}

void worldChunkProbePatchAt(cWorldChunk* chunk, const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    f32 ox = origin->x;
    s16 cellX = (s16)((position->x - ox) * 0.0625f);
    f32 oz = origin->y;
    s16 cellZ = (s16)((position->y - oz) * 0.0625f);
    int x = cellX < 3 ? cellX : 3;
    int px = (s16)x > 0 ? x : 0;
    int z = cellZ < 3 ? cellZ : 3;
    int pz = (s16)z > 0 ? z : 0;
    patchProbe(&chunk->mGrid.mPatches[(s16)pz][(s16)px], position, origin, probe);
    probe->mCellX = px;
    probe->mCellZ = pz;
}

// the cell clamped as in worldChunkProbePatchAt
void worldChunkProbeAtNoPatch(const sVec2* position, const sVec2* origin, sChunkProbe* probe) {
    f32 ox = origin->x;
    s16 cellX = (s16)((position->x - ox) * 0.0625f);
    f32 oz = origin->y;
    s16 cellZ = (s16)((position->y - oz) * 0.0625f);
    int x = cellX < 3 ? cellX : 3;
    int px = (s16)x > 0 ? x : 0;
    int z = cellZ < 3 ? cellZ : 3;
    int pz = (s16)z > 0 ? z : 0;
    groundProbeWithoutPatch(position, origin, probe);
    probe->mCellX = px;
    probe->mCellZ = pz;
}

// The code from here to walks a segment through the 4 x 4 patches of one chunk (64 x 64 units, patches of 16).

// cuts the segment (relative to the chunk's origin) to the chunk's square in x and z: an end outside moves along the segment
// onto the edge
static inline void clipToChunk(sSegment* segment) {
    if (segment->mStart.x < 0.0f && segment->mEnd.x != segment->mStart.x) {
        f32 t = -segment->mStart.x / (segment->mEnd.x - segment->mStart.x);
        vec3AddInPlace(&segment->mStart, &vec4ScaleInto(vec3Sub(segment->mEnd, segment->mStart), t));
    }
    if (segment->mStart.z < 0.0f && segment->mEnd.z != segment->mStart.z) {
        f32 t = -segment->mStart.z / (segment->mEnd.z - segment->mStart.z);
        vec3AddInPlace(&segment->mStart, &vec4ScaleInto(vec3Sub(segment->mEnd, segment->mStart), t));
    }
    if (segment->mEnd.x < 0.0f && segment->mStart.x != segment->mEnd.x) {
        f32 t = -segment->mEnd.x / (segment->mStart.x - segment->mEnd.x);
        vec3AddInPlace(&segment->mEnd, &vec4ScaleInto(vec3Sub(segment->mStart, segment->mEnd), t));
    }
    if (segment->mEnd.z < 0.0f && segment->mStart.z != segment->mEnd.z) {
        f32 t = -segment->mEnd.z / (segment->mStart.z - segment->mEnd.z);
        vec3AddInPlace(&segment->mEnd, &vec4ScaleInto(vec3Sub(segment->mStart, segment->mEnd), t));
    }
    if (segment->mStart.x > 64.0f && segment->mEnd.x != segment->mStart.x) {
        f32 t = (64.0f - segment->mStart.x) / (segment->mEnd.x - segment->mStart.x);
        vec3AddInPlace(&segment->mStart, &vec4ScaleInto(vec3Sub(segment->mEnd, segment->mStart), t));
    }
    if (segment->mStart.z > 64.0f && segment->mEnd.z != segment->mStart.z) {
        f32 t = (64.0f - segment->mStart.z) / (segment->mEnd.z - segment->mStart.z);
        vec3AddInPlace(&segment->mStart, &vec4ScaleInto(vec3Sub(segment->mEnd, segment->mStart), t));
    }
    if (segment->mEnd.x > 64.0f && segment->mStart.x != segment->mEnd.x) {
        f32 t = (64.0f - segment->mEnd.x) / (segment->mStart.x - segment->mEnd.x);
        vec3AddInPlace(&segment->mEnd, &vec4ScaleInto(vec3Sub(segment->mStart, segment->mEnd), t));
    }
    if (segment->mEnd.z > 64.0f && segment->mStart.z != segment->mEnd.z) {
        f32 t = (64.0f - segment->mEnd.z) / (segment->mStart.z - segment->mEnd.z);
        vec3AddInPlace(&segment->mEnd, &vec4ScaleInto(vec3Sub(segment->mStart, segment->mEnd), t));
    }
}

// the patch row or column (0 to 3) a coordinate of the chunk falls in: the cell, then clamped
static inline s16 cellOf(f32 coordinate, f32 origin) {
    return (s16)((coordinate - origin) * 0.0625f);
}

static inline s16 clampPatch(s16 cell) {
    s16 index = cell < 3 ? cell : (s16)3;
    return index > 0 ? index : (s16)0;
}

// The walk both entry points share (no chunk: the flat ground's probe).
static inline int chunkWalkSegment(cWorldChunk* chunk, const sSegment* ray, const sVec2* origin, sChunkProbe* probe) {
    sSegment segment;
    segment.mStart.x = ray->mStart.x - origin->x;
    segment.mStart.y = ray->mStart.y;
    segment.mStart.z = ray->mStart.z - origin->y;
    segment.mStart.w = 1.0f;
    segment.mEnd.x = ray->mEnd.x - origin->x;
    segment.mEnd.y = ray->mEnd.y;
    segment.mEnd.z = ray->mEnd.z - origin->y;
    segment.mEnd.w = 1.0f;
    clipToChunk(&segment);
    segment.mStart.x = clampInPlace(segment.mStart.x, 0.0f, 64.0f);
    segment.mStart.z = clampInPlace(segment.mStart.z, 0.0f, 64.0f);
    segment.mEnd.x = clampInPlace(segment.mEnd.x, 0.0f, 64.0f);
    segment.mEnd.z = clampInPlace(segment.mEnd.z, 0.0f, 64.0f);
    s16 startCellX = cellOf(segment.mStart.x, 0.0f);
    s16 startCellZ = cellOf(segment.mStart.z, 0.0f);
    s16 endCellX = cellOf(segment.mEnd.x, 0.0f);
    s16 endCellZ = cellOf(segment.mEnd.z, 0.0f);
    s16 cx = clampPatch(startCellX);
    s16 cz = clampPatch(startCellZ);
    s16 endX = clampPatch(endCellX);
    s16 endZ = clampPatch(endCellZ);
    sVec2 corner;
    corner.x = (f32)(cx * 16);
    corner.y = (f32)(cz * 16);
    if (chunk) {
        if (patchProbeSegment(&chunk->mGrid.mPatches[cz][cx], &segment, &corner, origin, probe)) {
            return 1;
        }
    } else if (groundProbeSegmentWithoutPatch(&segment, &corner, origin, probe)) {
        return 1;
    }
    if (endZ > cz) {
        while (cx != endX || cz != endZ) {
            if (cz != endZ) {
                f32 slope = (segment.mEnd.x - segment.mStart.x) / (segment.mEnd.z - segment.mStart.z);
                f32 x = slope * (corner.y + 16.0f) + (segment.mStart.x - slope * segment.mStart.z) - corner.x;
                if (x < 0.0f) {
                    corner.x -= 16.0f;
                    cx--;
                } else if (x > 16.0f) {
                    corner.x += 16.0f;
                    cx++;
                } else {
                    corner.y += 16.0f;
                    cz++;
                }
            } else if (cx < endX) {
                corner.x += 16.0f;
                cx++;
            } else {
                corner.x -= 16.0f;
                cx--;
            }
            if (chunk) {
                if (patchProbeSegment(&chunk->mGrid.mPatches[cz][cx], &segment, &corner, origin, probe)) {
                    return 1;
                }
            } else if (groundProbeSegmentWithoutPatch(&segment, &corner, origin, probe)) {
                return 1;
            }
        }
    } else {
        while (cx != endX || cz != endZ) {
            if (cz != endZ) {
                f32 slope = (segment.mEnd.x - segment.mStart.x) / (segment.mEnd.z - segment.mStart.z);
                f32 x = slope * corner.y + (segment.mStart.x - slope * segment.mStart.z) - corner.x;
                if (x < 0.0f) {
                    corner.x -= 16.0f;
                    cx--;
                } else if (x > 16.0f) {
                    corner.x += 16.0f;
                    cx++;
                } else {
                    corner.y -= 16.0f;
                    cz--;
                }
            } else if (cx < endX) {
                corner.x += 16.0f;
                cx++;
            } else {
                corner.x -= 16.0f;
                cx--;
            }
            if (chunk) {
                if (patchProbeSegment(&chunk->mGrid.mPatches[cz][cx], &segment, &corner, origin, probe)) {
                    return 1;
                }
            } else if (groundProbeSegmentWithoutPatch(&segment, &corner, origin, probe)) {
                return 1;
            }
        }
    }
    return 0;
}

// a segment above the chunk's highest point misses it; else the walk
int worldChunkIntersectSegment(cWorldChunk* chunk, const sSegment* ray, const sVec2* origin, sChunkProbe* probe) {
    if (&chunk->mHeights && ray->mStart.y > chunk->mHeights.mMax && ray->mEnd.y > chunk->mHeights.mMax) {
        return 0;
    }
    return chunkWalkSegment(chunk, ray, origin, probe);
}

// the chunk's walk (chunkWalkSegment) with no chunk: the flat ground's probe at every patch
int worldChunkIntersectSegmentNoChunk(const sSegment* ray, const sVec2* origin, sChunkProbe* probe) {
    return chunkWalkSegment(0, ray, origin, probe);
}

enum eFrustumSide { FRUSTUM_OUTSIDE, FRUSTUM_CROSSING, FRUSTUM_INSIDE };

inline eFrustumSide viewClassifyBox(cViewer* view, const sChunkBox* box) {
    return (eFrustumSide)frustumClassifyBox(&view->mFrustum, &box->mMin);
}

void worldChunkClassifyPatchesInView(cWorldChunk* chunk, const sVec2* origin) {
    int i;
    u32 kinds = 0;
    sChunkBox box;
    box.mMin.x = origin->x;
    box.mMin.y = chunk->mHeights.mMin;
    box.mMin.z = origin->y;
    box.mMax.x = 64.0f + origin->x;
    box.mMax.y = chunk->mHeights.mMax;
    box.mMax.z = 64.0f + origin->y;
    cViewer* view = gCurrentView;
    int result = viewClassifyBox(view, &box);
    if (result) {
        int flags = 0;
        bool above = psBoxPlaneDistanceLow(view->mPlane, &box) > 0.0f;
        if (!above || box.mMin.y < gWorldInstance->getWaterLevel()) {
            flags |= 2;
        }
        cTerrainPatch* patch = &chunk->mGrid.mPatches[0][0];
        if (result == 2) {
            kinds = 0xAAAAAAAA;
            for (u32 z = 0; z < 4; z++) {
                for (u32 x = 0; x < 4; x++) {
                    patchUpdateEdgeLevels(patch);
                    patch->mTevStageFlags = flags;
                    patch->mKind = 2;
                    patch++;
                }
            }
        } else {
            sChunkBox cell;
            cell.mMax.z = origin->y;
            i = 0;
            for (u32 z = 0; z < 4; z++) {
                cell.mMin.z = cell.mMax.z;
                cell.mMax.z += 16.0f;
                cell.mMax.x = origin->x;
                for (u32 x = 0; x < 4; x++) {
                    cell.mMin.x = cell.mMax.x;
                    cell.mMax.x += 16.0f;
                    cell.mMin.y = patch->mMinHeight;
                    cell.mMax.y = patch->mMaxHeight;
                    int inside = viewClassifyBox(view, &cell);
                    if (inside) {
                        if (inside == 1) {
                            bool above = psBoxPlaneDistanceLow(gPatchFarClipPlane, &cell) > 0.0f;
                            if (!above) {
                                patch->mClip = 1;
                            } else {
                                patch->mClip = 0;
                            }
                        }
                        patchUpdateEdgeLevels(patch);
                        patch->mTevStageFlags = flags;
                    }
                    patch->mKind = inside;
                    kinds |= inside << (i * 2);
                    patch++;
                    i++;
                }
            }
        }
    } else {
        kinds = 0;
    }
    chunk->mKinds = kinds;
}

void worldChunkMergePatchEdges(cWorldChunk* chunk, cWorldChunk* west, cWorldChunk* east, cWorldChunk* north, cWorldChunk* south) {
    cTerrainPatch (*p)[4] = chunk->mGrid.mPatches;
    if (!chunk->mbBlank) {
        patchEdgesMergeMax(&p[1][1], &p[1][0], &p[1][2], &p[0][1], &p[2][1]);
        patchEdgesMergeMax(&p[2][1], &p[2][0], &p[2][2], &p[1][1], &p[3][1]);
        patchEdgesMergeMax(&p[1][2], &p[1][1], &p[1][3], &p[0][2], &p[2][2]);
        patchEdgesMergeMax(&p[2][2], &p[2][1], &p[2][3], &p[1][2], &p[3][2]);
        if (west && !west->mbBlank) {
            cTerrainPatch (*w)[4] = west->mGrid.mPatches;
            patchEdgesMergeMax(&p[0][0], &w[0][3], 0, 0, 0);
            patchEdgesMergeMax(&p[1][0], &w[1][3], 0, 0, 0);
            patchEdgesMergeMax(&p[2][0], &w[2][3], 0, 0, 0);
            patchEdgesMergeMax(&p[3][0], &w[3][3], 0, 0, 0);
        }
        if (east && !east->mbBlank) {
            cTerrainPatch (*e)[4] = east->mGrid.mPatches;
            patchEdgesMergeMax(&p[0][3], 0, &e[0][0], 0, 0);
            patchEdgesMergeMax(&p[1][3], 0, &e[1][0], 0, 0);
            patchEdgesMergeMax(&p[2][3], 0, &e[2][0], 0, 0);
            patchEdgesMergeMax(&p[3][3], 0, &e[3][0], 0, 0);
        }
        if (north && !north->mbBlank) {
            cTerrainPatch (*n)[4] = north->mGrid.mPatches;
            patchEdgesMergeMax(&p[0][0], 0, 0, &n[3][0], 0);
            patchEdgesMergeMax(&p[0][1], 0, 0, &n[3][1], 0);
            patchEdgesMergeMax(&p[0][2], 0, 0, &n[3][2], 0);
            patchEdgesMergeMax(&p[0][3], 0, 0, &n[3][3], 0);
        }
        if (south && !south->mbBlank) {
            cTerrainPatch (*d)[4] = south->mGrid.mPatches;
            patchEdgesMergeMax(&p[3][0], 0, 0, 0, &d[0][0]);
            patchEdgesMergeMax(&p[3][1], 0, 0, 0, &d[0][1]);
            patchEdgesMergeMax(&p[3][2], 0, 0, 0, &d[0][2]);
            patchEdgesMergeMax(&p[3][3], 0, 0, 0, &d[0][3]);
        }
    }
}

void worldChunkVisitVisiblePatches(cWorldChunk* chunk, void* a, void* b) {
    int submitted = 0;
    u32 x;
    u32 z;
    cTerrainPatch* patch = &chunk->mGrid.mPatches[0][0];
    for (z = 0; z < 4; z++) {
        for (x = 0; x < 4; x++, patch++) {
            switch (patch->mKind) {
            case 0:
                break;
            case 1:
            case 2:
                bucketSetQueuePair(a, patch, b, patch->mpSprite);
                submitted = 1;
                break;
            }
        }
    }
    if (submitted) {
        chunk->mLastUsed = gFrameCounter;
    }
}

void worldChunkVisitVisiblePatchNodes(cWorldChunk* chunk, void* a, const s16* heads, void* b) {
    cBezierDecal* node;
    u32 x;
    u32 z;
    const s16* head = heads;
    cTerrainPatch* patch = &chunk->mGrid.mPatches[0][0];
    int submitted = 0;
    for (z = 0; z < 4; z++) {
        for (x = 0; x < 4; x++, patch++, head++) {
            if (*head >= 0) {
                switch (patch->mKind) {
                case 0:
                    break;
                case 1:
                case 2: {
                    const s16* link = head;
                    if (*link >= 0) {  // tested again
                        submitted = 1;
                        while (*link >= 0) {
                            node = (cBezierDecal*)(gBezierDecalPool->mpElements + gBezierDecalPool->mElementSize * *link);
                            bucketSetQueuePair(a, node, b, (u32)node->mpOwner28);   // the key: the owner pointer
                            link = &node->mNextSlot;
                        }
                    }
                    break;
                }
                }
            }
        }
    }
    if (submitted) {
        chunk->mLastUsed = gFrameCounter;
    }
}

void patchDrawByKind(cTerrainPatch* patch, sVec2* position, int arg) {
    sVector4 local;
    local.x = position->x;
    local.y = 0.0f;
    local.z = position->y;
    switch (patch->mKind) {
    case 0:
        break;
    case 2:
        patchDrawClipped(patch, &local, patch->mTevStageFlags, arg);
        break;
    case 1:
        patchDrawWithClipFlag(patch, &local, patch->mTevStageFlags, arg);
        break;
    }
}

void bezierDecalDrawOnPatch(cBezierDecal* node, sChunkSpot* spot) {
    cTerrainPatch* patch = &spot->mpChunk->mGrid.mPatches[node->mCellZ % 4][node->mCellX % 4];
    sVector4 local;
    local.x = spot->x;
    local.y = 0.0f;
    local.z = spot->z;
    switch (patch->mKind) {
    case 0:
        break;
    case 2:
        bezierDecalDraw(node, &local, patch, patch->mTevStageFlags);
        break;
    case 1:
        bezierDecalDrawPatch(node, &local, patch, patch->mTevStageFlags);
        break;
    }
}

int cWorldChunk::ensureExtra() {
    cTerrainParticleGrid* extra = mpExtra;
    if (!extra) {
        extra = (cTerrainParticleGrid*)particleGridNew(0x48);
        if (extra) {
            extra = particleGridInit(extra);
        }
        setExtra(extra);
    }
    return extra != 0;
}

void cWorldChunk::releaseExtra() {
    if (mpExtra) {
        particleGridDestroy(mpExtra, 1);
        setExtra(0);
    }
}

void cWorldChunk::setExtra(cTerrainParticleGrid* extra) {
    mpExtra = extra;
}

