// The world's object trees (three, one per kind of object, each with three distance levels), the terrain cell grid
// that is read in around the camera and the water records. The file layer after it (async file reads on the disc or
// the host) is its own file, game/platform/cAsyncFile.cpp.
#include "game/cWorld.h"
#include "game/cCompoundFileLoader.h"
#include "game/cAnimatedModel.h"
#include "game/sAreaCylinder.h"
#include "game/cProbeHit.h"
#include "game/sVectorXZ.h"
#include "game/sWaterHit.h"
#include "game/sVector3.h"
#include "game/sSegment.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/cWorldChunkRead.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/cShoreGrids.h"
#include "game/cAsyncFileHost.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/net/libc.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"                 // absf
#include "revolution/DVD.h"
#include "game/engine_core_calls.h"
#include "game/sBoundsXZ.h"
#include "game/camera_fade_calls.h"
#include "game/sLockedCache.h"
#include "game/cViewer.h"
#include "game/fastSqrt.h"
#include "game/cWorldChunk.h"
#include "game/net/placement_new.h"
#include "game/sGraphicsState.h"
#include "game/sU8ColorInit.h"
#include "game/cSkydome.h"
#include "game/engine_unit_calls.h"
#include "game/texture_layer_calls.h"
#include "game/scalar_ops.h"
#include "game/cWorldQuadtree.h"
#include "game/cBatchArrayPool.h"
#include "game/gcnARAMResourceManager.h"
#include "game/terrainParticleCell.h"
#include "game/cCutsceneSkip.h"
#include "game/cWeapon.h"
#include "game/video.h"
#include "game/fxMath.h"
#include "game/cAsyncFile.h"
#include "game/cRenderTarget.h"
#include "game/drawState.h"
#include "game/loadLockedCache.h"
#include "game/cBezierDecal.h"
#include "game/cFlatDecal.h"
#include "game/textureLayer.h"
#include "game/cNodeHierarchy.h"
#include "game/cModelInstance.h"

extern "C" {
void* memset(void* dst, int value, unsigned long size);
int treeQueryPoint(cWorldQuadtree*, const sVectorXZ*, int, bool (*)(void* hit, void* user), void*);
void* treeRootConstruct(void*);
void quadtreeRemoveObject(void*);
void patchBeginDrawState(u32);
}
extern "C" void particleGridReleaseCell(void* grid, int column, int row);
extern "C" void vec2Set(f32* v, f32 x, f32 y);
extern "C" void particleGridMakeCell(void* grid, u32 x, u32 y);
extern "C" int particleGridGetFreelistCount();
extern "C" void __ct__8sVector2Fv(sVec2* v);   // sVector2's empty constructor, out of line
// SDK functions this file uses that the SDK headers do not declare.
extern "C" {
int stricmp(const char*, const char*);
void heightFieldUpdateAndInvalidateTextures(void*, f32, f32);
}
// the quadtree: a cell's square (x0, z0, x1, z1), the objects it holds (a sphere first) and its walks
struct sQuadSquare {
    sVec2 mLow;
    sVec2 mHigh;
};
struct sQuadtreeObject {
  f32 mX;
  f32 mY;
  f32 mZ;
  f32 mRadius;                     // picks the tree level (treeInsertObject)
};
extern "C" {
void quadtreeCellSetObjectFlags(sTreeCell* cell, u32 clear, u32 set);
void quadtreeCellSetObjectFlagsB(sTreeCell* cell, u32 clear, u32 set);
void quadtreeCellCullView(sTreeCell* cell, const sQuadSquare* square, const f32 (*planes)[4], int view);
void quadtreeInsertObjectInCell(void* tree, sTreeCell* cell, const sQuadSquare* square, sQuadtreeObject* object);
int quadtreeVisitPoint(void* tree, sTreeCell* cell, const sQuadSquare* square, const sVectorXZ* point, int mask,
                bool (*callback)(void*, void*), void* user);
int quadtreeVisitSphere(void* tree, sTreeCell* cell, const sQuadSquare* square, const sVector4* sphere, u32 mask,
                bool (*callback)(sVector4*, void*), void* user);
int quadtreeVisitCylinder(void* tree, sTreeCell* cell, const sQuadSquare* square, const sAreaCylinder* cylinder, u32 mask,
                bool (*callback)(sVector4*, void*), void* user);
int quadtreeVisitSegment(void* tree, sTreeCell* cell, const sQuadSquare* square, const sVector4* segment, u32 mask, int mode,
                int (*callback)(void*, void*), void* user);
void treeInsertObjectInLevel(cWorldQuadtree* tree, int index, const sQuadSquare* square, sQuadtreeObject* object);
void worldInsertEntry(cWorld* world, sQuadtreeObject* entry, int flag);
}

s32 gWorldChunkElementSize;                               // terrain bytes of the loaded level (cWorld::loadChunks sets it); one element of a water record's read
extern cShoreGrids gShoreGrids;               // the shore data (cShoreGrids)
extern u32 gFrameCounter;                        // frame counter
extern cViewer* gCurrentView;              // the view being drawn
extern s32 gFogMode;                        // fog mode last set
extern u8 gJointViewPlaneTest;                         // 1 once the default fog is set
extern sU8ColorInit gAmbientColour;               // the ambient colour of the draw state
extern sU8ColorInit gMaterialColour;               // the material colour of the draw state
extern u8 kColourByteBlack[4];                      // the clear colour
extern u32 gRenderFlags;                        // render flags: 0x8000 reflects objects
extern u8 gBucketSetInUse;                         // 1 while a bucket set is in use (its delete clears it)
// the draw bucket set of sSprite (its destructor draws the queued entries)
struct sBucketSet {
    void (*mpCallback)(void*, void*, int);
    u32 mFlags;
    void* mpBuckets;

    sBucketSet(u32 callback, u32 flags);
    ~sBucketSet();
    static void operator delete(void*);
};
extern sBucketSet gDrawBucketSet;
extern u8 gTerrainParticlesEnabled;                         // the terrain particles are on (terrainParticleCell)
extern sVector4 gParticleViewPlane;                   // the particles' view plane (terrainParticleCell)
struct sParticleCell;
class cTexture;
extern "C" u8* particleGridWriteVisibleRecords(cTerrainParticleGrid* grid, cWorldChunk* chunk, void* a, u8* buffer, int kind);
extern f32 gParticleViewRange;                        // 30: the particles' range around the view (terrainParticleCell)

// GXSetBlendMode unless the draw state already holds the mode (packed as sGraphicsState's mBlendMode)
static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

// a world x or z to its cell (64 units from -2048), rounded down
static inline s16 worldToCell(f32 v) {
    s16 cell = (s16)(0.015625f * (v - -2048.0f));
    if ((f32)(cell * 64 - 2048) > v) {
        cell--;
    }
    return cell;
}

// a cell to the world x or z of its low edge
static inline f32 cellToWorld(s16 cell) {
    return (s16)(cell * 64 - 2048);
}

// a patch index kept in the world's 256 x 256 patches
static inline int patchRowClamp(int patch) {
    int high = patch < 255 ? patch : 255;
    return high > 0 ? high : 0;
}

// cellClamp in the if form (columnClamp's body)
static inline int cellClampIf(int cell) {
    int high = 63;
    if (cell < high) {
        high = cell;
    }
    if (high > 0) {
        return high;
    }
    return 0;
}

// a cell index kept in the 64 x 64 grid
static inline int cellClamp(int cell) {
    int high = cell < 63 ? cell : 63;
    return high > 0 ? high : 0;
}

// 2D helpers of the segment walk
struct sSegment2 {
    sVec2 a;
    sVec2 b;
};
// an interval along one axis
struct sSpan {
    f32 mMin;
    f32 mMax;
};
static inline void segmentSwapEnds(sSegment2& segment) {
    sVec2 end;
    end.x = segment.a.x;
    end.y = segment.a.y;
    segment.a.x = segment.b.x;
    segment.a.y = segment.b.y;
    segment.b.x = end.x;
    segment.b.y = end.y;
}
// the bounds of two points
static inline void pointBounds(sQuadSquare& box, const sVec2& a, const sVec2& b) {
    box.mLow.x = minSelectByReturn(a.x, b.x);
    box.mLow.y = minSelectByReturn(a.y, b.y);
    box.mHigh.x = maxSelectByReturn(a.x, b.x);
    box.mHigh.y = maxSelectByReturn(a.y, b.y);
}
static inline void segmentBounds(sQuadSquare& box, const sSegment2& segment) {
    pointBounds(box, segment.a, segment.b);
}
static inline void boundsUnion(sQuadSquare& box, const sQuadSquare& a, const sQuadSquare& b) {
    box.mLow.x = minSelectByReturn(a.mLow.x, b.mLow.x);
    box.mLow.y = minSelectByReturn(a.mLow.y, b.mLow.y);
    box.mHigh.x = maxSelectByReturn(a.mHigh.x, b.mHigh.x);
    box.mHigh.y = maxSelectByReturn(a.mHigh.y, b.mHigh.y);
}
static inline void squareUnion(sQuadSquare& box, const sQuadSquare& a, const sQuadSquare& b) {
    boundsUnion(box, a, b);
}
static inline void spanOf(sSpan& span, const f32& a, const f32& b) {
    span.mMin = minSelectByReturn(a, b);
    span.mMax = maxSelectByReturn(a, b);
}
static inline void spanUnionOf(sSpan& span, const sSpan& a, const sSpan& b) {
    span.mMin = minSelectByReturn(a.mMin, b.mMin);
    span.mMax = maxSelectByReturn(a.mMax, b.mMax);
}
static inline void spanUnion(sSpan& span, const sSpan& a, const sSpan& b) {
    spanUnionOf(span, a, b);
}
// a cell index kept in [low, high]
static inline int cellLimit(int cell, int low, int high) {
    int limited = cell < high ? cell : high;
    return limited > low ? limited : low;
}
// the cells, kept in [low, high], that two sides cross between a and b along the other axis
static inline void sideCellsOf(int& first, int& last, f32 ra, f32 rb, f32 la, f32 lb, int low, int high) {
    sSpan rightSpan;
    sSpan leftSpan;
    sSpan span;
    spanOf(rightSpan, ra, rb);
    spanOf(leftSpan, la, lb);
    spanUnion(span, rightSpan, leftSpan);
    first = worldToCell(span.mMin);
    last = worldToCell(span.mMax);
    first = cellLimit(first, low, high);
    last = cellLimit(last, low, high);
}
static inline void sideCells(int& first, int& last, f32 ra, f32 rb, f32 la, f32 lb, int low, int high) {
    sideCellsOf(first, last, ra, rb, la, lb, low, high);
}

struct sCellRectList {
  u32 mCount;
  sCellRect mRects[1];                  // as many as the owner reserves
};

// Calls back for every shape the sphere touches in the trees the flags select (1: the second, 2: the first); the number
// of hits, or the number so far when the callback stopped it.
extern "C" int worldQuerySphere(cWorld* world, sVector4* sphere, u32 mask, bool (*callback)(sVector4*, void*), void* user, int flags) {
    int hits = 0;
    if (flags & 1) {
        int count = treeQuerySphere(&world->mTree1, sphere, mask, callback, user);
        if (count & 0x80000000) {
            return ~count;
        }
        hits = count;
    }
    if (flags & 2) {
        int count = treeQuerySphere(&world->mTree0, sphere, mask, callback, user);
        if (count & 0x80000000) {
            return hits + ~count;
        }
        hits += count;
    }
    return hits;
}

// the sphere query for a vertical cylinder
extern "C" int worldQueryCylinder(cWorld* world, sAreaCylinder* cylinder, u32 mask, bool (*callback)(sVector4*, void*), void* user, int flags) {
    int hits = 0;
    if (flags & 1) {
        int count = treeQueryCylinder(&world->mTree1, cylinder, mask, callback, user);
        if (count & 0x80000000) {
            return ~count;
        }
        hits = count;
    }
    if (flags & 2) {
        int count = treeQueryCylinder(&world->mTree0, cylinder, mask, callback, user);
        if (count & 0x80000000) {
            return hits + ~count;
        }
        hits += count;
    }
    return hits;
}

extern "C" int worldQueryTreesSegment(cWorld* world, const sVector4* from, u32 mask, int (*callback)(void*, void*), void* user, int flags) {
    int hits = 0;
    if (flags & 1) {
        int count = treeQuerySegment(&world->mTree1, from, mask, 1, callback, user);
        if (count & 0x80000000) {
            return ~count;
        }
        hits = count;
    }
    if (flags & 2) {
        int count = treeQuerySegment(&world->mTree0, from, mask, 1, callback, user);
        if (count & 0x80000000) {
            return hits + ~count;
        }
        hits += count;
    }
    return hits;
}

extern "C" int worldQueryTrees(cWorld* world, void* query, int mask, bool (*callback)(void* hit, void* user), void* user, int flags) {
    int hits = 0;
    if (flags & 1) {
        int count = treeQueryPoint(&world->mTree1, (const sVectorXZ*)query, mask, callback, user);
        if (count & 0x80000000) {
            return ~count;
        }
        hits = count;
    }
    if (flags & 2) {
        int count = treeQueryPoint(&world->mTree0, (const sVectorXZ*)query, mask, callback, user);
        if (count & 0x80000000) {
            return hits + ~count;
        }
        hits += count;
    }
    return hits;
}

cWorldQuadtreeLevel::cWorldQuadtreeLevel() {
    mpRoot = 0;
    mNear = 0.0f;
    mFar = 10000.0f;
}

extern "C" void treeLevelCreateRoot(cWorldQuadtreeLevel* level) {
    void* root = heapAlloc(4, 1, 10);
    if (root) {
        root = treeRootConstruct(root);
    }
    level->mpRoot = root;
    memset(level->mCells, 0, sizeof(level->mCells));
}

extern "C" void treeLevelDeleteRoot(cWorldQuadtreeLevel* level) {
    if (level->mpRoot) {
        treeRootDestroy(level->mpRoot, 1);
        level->mpRoot = 0;
    }
}

extern "C" void treeLevelClearViewRects(cWorldQuadtreeLevel* level) {
    memset(level->mViewRects, 0, sizeof(level->mViewRects));
}

extern "C" void treeLevelSetRange(cWorldQuadtreeLevel* level, f32 near, f32 far) {
    level->mNear = near;
    level->mFar = far;
}

cWorldQuadtree::cWorldQuadtree() {
}

cWorldQuadtree::~cWorldQuadtree() {
    deleteLevels();
}

void cWorldQuadtree::createLevels() {
    for (u32 i = 0; i < 3; i++) {
        treeLevelCreateRoot(&mLevel[i]);
    }
    clearViewRects();
    treeLevelSetRange(&mLevel[0], 0.0f, 20.0f);
    treeLevelSetRange(&mLevel[1], 20.0f, 50.0f);
    treeLevelSetRange(&mLevel[2], 50.0f, 100000.0f);
}

void cWorldQuadtree::deleteLevels() {
    for (u32 i = 0; i < 3; i++) {
        treeLevelDeleteRoot(&mLevel[i]);
    }
}

void cWorldQuadtree::clearViewRects() {
    for (u32 i = 0; i < 3; i++) {
        treeLevelClearViewRects(&mLevel[i]);
    }
}

// a box of the culling: (-1, -1, -1) .. (1, 1, 1) until it is set (as cNodeHierarchy's); the constructor as cFrustum's
// bounds
struct sQuadBox {
    sQuadBox() {
        mMin.x = mMin.y = mMin.z = -1.0f;
        mMax.x = mMax.y = mMax.z = 1.0f;
        mMin.w = mMax.w = 1.0f;
    }
    sVector4 mMin;
    sVector4 mMax;
};

// the box's signed distance to the plane from its far / near corner
static inline f32 farDistance(const f32* plane, const sQuadBox* box) {
    return psBoxPlaneDistFar(plane, box);
}
static inline f32 nearDistance(const f32* plane, const sQuadBox* box) {
    return psBoxPlaneDistNear(plane, box);
}

// the number and the frustum of the view being drawn
static inline int currentViewNumber() {
    return gCurrentView->mId;
}
static inline const cFrustum& currentFrustum() {
    return gCurrentView->mFrustum;
}

// 0 when the box is behind one of the six planes, 1 when it crosses one, 2 when it is inside them all
static inline int boxClassifyPlanes(const sFrustumPlanes& planes, const sQuadBox& box) {
    u32 i;
    for (i = 0; i < 6; i++) {
        bool inside = farDistance(planes.p[i].r.v, &box) > 0.0f;
        if (!inside) {
            return 0;
        }
    }
    for (i = 0; i < 6; i++) {
        bool inside = nearDistance(planes.p[i].r.v, &box) > 0.0f;
        if (!inside) {
            return 1;
        }
    }
    return 2;
}

// For the view being drawn, per level: the cells of the last rectangle outside the new one (the bounds of the view's
// frustum pushed out by the level's largest radius) lose the view's bits, the others get 0 (not seen), 1 (crossing,
// quadtreeCellCullView goes down the cell) or 2 (inside); the new rectangle is kept for the next frame
extern "C" void treeClassifyCellsForView(cWorldQuadtree* tree) {
    u32 shift;
    int view = currentViewNumber();
    int first = MODEL_VIEW_FIRST >> view;
    shift = view * 2;
    u32 clear = 3 << shift;
    u32 inside = (2 << shift) | first | MODEL_PER_VIEW;
    u32 outside = MODEL_PER_VIEW | first;
    for (u32 i = 0; i < 3; i++) {
        cWorldQuadtreeLevel* level = &tree->mLevel[i];
        cFrustum frustum;
        frustum = currentFrustum();   // the implicit operator=: a loop of 8 corners, a loop of 6 planes, 3 rows
        frustumOffsetPlanes(&frustum, *(f32*)level->mpRoot);
        sBoundsXZ bounds;
        boundsXZSetFromVector4Points(&bounds, (const sVector4*)frustum.mCorners, 8);
        int minX = worldToCell(bounds.mMin.x);
        int maxX = worldToCell(bounds.mMax.x);
        int minZ = worldToCell(bounds.mMin.z);
        int maxZ = worldToCell(bounds.mMax.z);
        minX = cellClamp(minX);
        minZ = cellClamp(minZ);
        maxX = cellClamp(maxX);
        maxZ = cellClamp(maxZ);
        sCellRect* rect = &level->mViewRects[view];
        for (int z = rect->mMinZ; z <= rect->mMaxZ; z++) {
            for (int x = rect->mMinX; x <= rect->mMaxX; x++) {
                sTreeCell* cell = &level->mCells[z][x];
                if (z < minZ || z > maxZ || x < minX || x > maxX) {
                    quadtreeCellSetObjectFlags(cell, clear, outside);
                    continue;
                }
                sQuadBox box;
                sQuadSquare square;
                box.mMin.x = square.mLow.x = cellToWorld(x);
                box.mMin.y = -5000.0f;
                box.mMin.z = square.mLow.y = cellToWorld(z);
                box.mMax.x = square.mHigh.x = square.mLow.x + 64.0f;
                box.mMax.y = 5000.0f;
                box.mMax.z = square.mHigh.y = square.mLow.y + 64.0f;
                switch (boxClassifyPlanes(frustum.mPlanes, box)) {
                case 2:
                    quadtreeCellSetObjectFlagsB(cell, clear, inside);
                    break;
                case 1:
                    quadtreeCellCullView(cell, &square, (f32 (*)[4])frustum.mPlanes.p, view);
                    break;
                case 0:
                    quadtreeCellSetObjectFlags(cell, clear, outside);
                    break;
                }
            }
        }
        rect->mMinX = minX;
        rect->mMaxX = maxX;
        rect->mMinZ = minZ;
        rect->mMaxZ = maxZ;
    }
}

static inline bool treeLevelHoldsRadius(const cWorldQuadtreeLevel* level, f32 radius) {
    if (radius > level->mNear && radius <= level->mFar) {
        return true;
    }
    return false;
}

// into the first level whose range holds the object's radius (the last one when none does)
extern "C" void treeInsertObject(cWorldQuadtree* tree, const sQuadSquare* square, sQuadtreeObject* object) {
    f32 radius = object->mRadius;
    cWorldQuadtreeLevel* level = tree->mLevel;
    for (int i = 0; i < 3; i++, level++) {
        if (treeLevelHoldsRadius(level, radius)) {
            treeInsertObjectInLevel(tree, i, square, object);
            return;
        }
    }
    treeInsertObjectInLevel(tree, 2, square, object);
}

// into the quadtree of the cell at the square's low corner
extern "C" void treeInsertObjectInLevel(cWorldQuadtree* tree, int index, const sQuadSquare* square, sQuadtreeObject* object) {
    cWorldQuadtreeLevel* level = &tree->mLevel[index];
    s16 x = worldToCell(square->mLow.x);
    s16 z = worldToCell(square->mLow.y);
    quadtreeInsertObjectInCell(level->mpRoot, &level->mCells[z][x], square, object);
}

extern "C" void worldPlaceModel(cWorld* world, cAnimatedModel* model, const sVector4* transform, int flag) {
    modelPlaceAtMatrix(model, reinterpret_cast<const sMatrix*>(transform));
    worldInsertEntry(world, reinterpret_cast<sQuadtreeObject*>(model->mWorldEntry), flag);
}

extern "C" void worldRemoveEntry(cWorld*, void* entry) {
    quadtreeRemoveObject(entry);
}

// into the second tree when flag is set, else the first, in the cell of its x and z
extern "C" void worldInsertEntry(cWorld* world, sQuadtreeObject* entry, int flag) {
    int x = worldToCell(entry->mX);
    int z = worldToCell(entry->mZ);
    x = cellClamp(x);
    z = cellClamp(z);
    sQuadSquare square;
    square.mLow.x = cellToWorld(x);
    square.mLow.y = cellToWorld(z);
    square.mHigh.x = square.mLow.x + 64.0f;
    square.mHigh.y = square.mLow.y + 64.0f;
    if (flag) {
        treeInsertObject(&world->mTree1, &square, entry);
    } else {
        treeInsertObject(&world->mTree0, &square, entry);
    }
}

// calls back for every object of the tree with a bit of mask whose sphere touches the sphere; the number of
// calls, or its complement when a call stopped the walk
extern "C" int treeQuerySphere(cWorldQuadtree* tree, sVector4* sphere, u32 mask, bool (*callback)(sVector4*, void*), void* user) {
    sBoundsXZ area;
    area.mMin.x = sphere->x - sphere->w;
    area.mMin.z = sphere->z - sphere->w;
    area.mMax.x = sphere->x + sphere->w;
    area.mMax.z = sphere->z + sphere->w;
    int hits = 0;
    int minX, maxX, minZ, maxZ;
    int x, z;
    u32 i;
    void* root;
    for (i = 0; i < 3; i++) {
        cWorldQuadtreeLevel* level = &tree->mLevel[i];
        root = level->mpRoot;
        f32 reach = *(f32*)root;
        sBoundsXZ grown;
        grown.mMin.x = area.mMin.x - reach;
        grown.mMin.z = area.mMin.z - reach;
        grown.mMax.x = area.mMax.x + reach;
        grown.mMax.z = area.mMax.z + reach;
        minX = worldToCell(grown.mMin.x);
        maxX = worldToCell(grown.mMax.x);
        minZ = worldToCell(grown.mMin.z);
        maxZ = worldToCell(grown.mMax.z);
        minX = cellClamp(minX);
        minZ = cellClamp(minZ);
        maxX = cellClamp(maxX);
        maxZ = cellClamp(maxZ);
        sQuadSquare square;
        square.mLow.y = cellToWorld(minZ);
        for (z = minZ; z <= maxZ; z++) {
            square.mHigh.y = square.mLow.y + 64.0f;
            square.mLow.x = cellToWorld(minX);
            for (x = minX; x <= maxX; x++) {
                square.mHigh.x = square.mLow.x + 64.0f;
                int found = quadtreeVisitSphere(root, &level->mCells[z][x], &square, sphere, mask, callback, user);
                if (found & 0x80000000) {
                    hits += ~found;   // the cell's count, stored complemented
                    return ~hits;
                }
                hits += found;
                square.mLow.x += 64.0f;
            }
            square.mLow.y += 64.0f;
        }
    }
    return hits;
}

// treeQuerySphere for a vertical cylinder (its centre and radius in x and z)
extern "C" int treeQueryCylinder(cWorldQuadtree* tree, sAreaCylinder* cylinder, u32 mask, bool (*callback)(sVector4*, void*), void* user) {
    sBoundsXZ area;
    area.mMin.x = cylinder->mCentre.x - cylinder->mRadius;
    area.mMin.z = cylinder->mCentre.z - cylinder->mRadius;
    area.mMax.x = cylinder->mCentre.x + cylinder->mRadius;
    area.mMax.z = cylinder->mCentre.z + cylinder->mRadius;
    int hits = 0;
    int minX, maxX, minZ, maxZ;
    int x, z;
    u32 i;
    void* root;
    for (i = 0; i < 3; i++) {
        cWorldQuadtreeLevel* level = &tree->mLevel[i];
        root = level->mpRoot;
        f32 reach = *(f32*)root;
        sBoundsXZ grown;
        grown.mMin.x = area.mMin.x - reach;
        grown.mMin.z = area.mMin.z - reach;
        grown.mMax.x = area.mMax.x + reach;
        grown.mMax.z = area.mMax.z + reach;
        minX = worldToCell(grown.mMin.x);
        maxX = worldToCell(grown.mMax.x);
        minZ = worldToCell(grown.mMin.z);
        maxZ = worldToCell(grown.mMax.z);
        minX = cellClamp(minX);
        minZ = cellClamp(minZ);
        maxX = cellClamp(maxX);
        maxZ = cellClamp(maxZ);
        sQuadSquare square;
        square.mLow.y = cellToWorld(minZ);
        for (z = minZ; z <= maxZ; z++) {
            square.mHigh.y = square.mLow.y + 64.0f;
            square.mLow.x = cellToWorld(minX);
            for (x = minX; x <= maxX; x++) {
                square.mHigh.x = square.mLow.x + 64.0f;
                int found = quadtreeVisitCylinder(root, &level->mCells[z][x], &square, cylinder, mask, callback, user);
                if (found & 0x80000000) {
                    hits += ~found;   // the cell's count, stored complemented
                    return ~hits;
                }
                hits += found;
                square.mLow.x += 64.0f;
            }
            square.mLow.y += 64.0f;
        }
    }
    return hits;
}

// calls back for every object of the tree with a bit of mask that the segment from segment[0] to segment[1]
// (x and z) reaches, through in each cell the segment's rectangle (grown by the level's reach) crosses: column
// by column along x when the segment runs more along x, else row by row along z. The number of calls, or its complement
// when a call stopped the walk
// The left side's ends take the right part's coordinate (its own are computed and stored unused).
extern "C" int treeQuerySegment(cWorldQuadtree* tree, const sVector4* segment, u32 mask, int mode, int (*callback)(void*, void*), void* user) {
    sVec2 across;
    sVec2 along;
    sSegment2 path;
    path.a.x = segment[0].x;
    path.a.y = segment[0].z;
    path.b.x = segment[1].x;
    path.b.y = segment[1].z;
    sVec2 delta;
    delta.x = path.b.x - path.a.x;
    delta.y = path.b.y - path.a.y;
    int hits = 0;
    // the ends in increasing order along the main axis
    f32 absX = absf(delta.x);
    f32 absY = absf(delta.y);
    if (absX > absY) {
        if (path.b.x < path.a.x) {
            segmentSwapEnds(path);
            delta.x = -delta.x;
            delta.y = -delta.y;
        }
    } else if (path.b.y < path.a.y) {
        segmentSwapEnds(path);
        delta.x = -delta.x;
        delta.y = -delta.y;
    }
    for (u32 i = 0; i < 3; i++) {
        cWorldQuadtreeLevel* level = &tree->mLevel[i];
        void* const& root = (void*)level->mpRoot;
        // the level's reach along the segment and across it
        f32 lengthSq = delta.x * delta.x + delta.y * delta.y;
        if (lengthSq > 0.0f) {
            // along at the reach's length
            f32 reach = *(f32*)root;
            along.x = delta.x;
            along.y = delta.y;
            f32 square = along.x * along.x + along.y * along.y;
            f32 current = psSqrtNewton(square);
            if (current > 1e-6f) {
                f32 scale = reach / current;
                along.x *= scale;
                along.y *= scale;
            } else {
                along.x = along.y = 0.0f;
            }
        } else {
            along.y = 0.0f;
            along.x = *(f32*)root;
        }
        across.x = along.y;
        across.y = -along.x;
        // the long sides of the segment's rectangle, each reaching past both ends
        sSegment2 right;
        sSegment2 left;
        right.a.x = path.a.x - across.x - along.x;
        right.a.y = path.a.y - across.y - along.y;
        right.b.x = along.x + (path.b.x - across.x);
        right.b.y = along.y + (path.b.y - across.y);
        left.a.x = path.a.x + across.x - along.x;
        left.a.y = path.a.y + across.y - along.y;
        left.b.x = along.x + (path.b.x + across.x);
        left.b.y = along.y + (path.b.y + across.y);
        sQuadSquare rightBox;
        segmentBounds(rightBox, right);
        sQuadSquare leftBox;
        segmentBounds(leftBox, left);
        sQuadSquare box;
        squareUnion(box, rightBox, leftBox);
        const sVec2& d = delta;
        if (d.x == 0.0f && d.y == 0.0f) {
            // a point: the cell of delta (0, 0), not of the point
            int z = cellClamp(worldToCell(delta.y));
            int x = cellClamp(worldToCell(delta.x));
            sQuadSquare square;
            square.mLow.x = cellToWorld(x);
            square.mHigh.x = square.mLow.x + 64.0f;
            square.mLow.y = cellToWorld(z);
            square.mHigh.y = square.mLow.y + 64.0f;
            int found = quadtreeVisitSegment(root, &level->mCells[z][x], &square, segment, mask, mode, callback, user);
            if (found & 0x80000000) {
                hits += ~found;   // the cell's count, stored complemented
                return ~hits;
            }
            hits += found;
        } else {
            // the run along each axis
            f32 alongX = absf(d.x);
            f32 alongY = absf(d.y);
            if (alongX > alongY) {
                // the sides as z = slope * x + offset
                f32 slope = delta.y / delta.x;
                f32 rightOffset = right.a.y - slope * right.a.x;
                f32 leftOffset = left.a.y - slope * left.a.x;
                // the cells to walk, each member set once
                sCellRect cells;
                int rawMinZ = worldToCell(box.mLow.y);
                int rawMaxZ = worldToCell(box.mHigh.y);
                cells.mMinZ = cellClamp(rawMinZ);
                cells.mMaxZ = cellClamp(rawMaxZ);
                int rawMinX = worldToCell(box.mLow.x);
                int rawMaxX = worldToCell(box.mHigh.x);
                cells.mMinX = cellClamp(rawMinX);
                cells.mMaxX = cellClamp(rawMaxX);
                for (int x = cells.mMinX; x <= cells.mMaxX; x++) {
                    sSegment2 rightPart;
                    sSegment2 leftPart;
                    sQuadSquare square;
                    square.mLow.x = cellToWorld(x);
                    square.mHigh.x = square.mLow.x + 64.0f;
                    // the sides inside the column
                    rightPart.a.x = maxSelectByReturn(square.mLow.x, rightBox.mLow.x);
                    leftPart.a.x = maxSelectByReturn(square.mLow.x, leftBox.mLow.x);
                    rightPart.b.x = minSelectByReturn(square.mHigh.x, rightBox.mHigh.x);
                    leftPart.b.x = minSelectByReturn(square.mHigh.x, leftBox.mHigh.x);
                    rightPart.a.y = slope * rightPart.a.x + rightOffset;
                    leftPart.a.y = slope * rightPart.a.x + leftOffset;  // the right part's x
                    rightPart.b.y = slope * rightPart.b.x + rightOffset;
                    leftPart.b.y = slope * rightPart.b.x + leftOffset;
                    int lowZ, highZ;
                    sideCells(lowZ, highZ, rightPart.a.y, rightPart.b.y, leftPart.a.y, leftPart.b.y, cells.mMinZ, cells.mMaxZ);
                    for (int z = lowZ; z <= highZ; z++) {
                        square.mLow.y = cellToWorld(z);
                        square.mHigh.y = square.mLow.y + 64.0f;
                        int found = quadtreeVisitSegment(root, &level->mCells[z][x], &square, segment, mask, mode, callback, user);
                        if (found & 0x80000000) {
                            hits += ~found;   // the cell's count, stored complemented
                            return ~hits;
                        }
                        hits += found;
                    }
                }
            } else {
                // the sides as x = slope * z + offset
                f32 slope = delta.x / delta.y;
                f32 rightOffset = right.a.x - slope * right.a.y;
                f32 leftOffset = left.a.x - slope * left.a.y;
                sCellRect cells;
                int rawMinX = worldToCell(box.mLow.x);
                int rawMaxX = worldToCell(box.mHigh.x);
                cells.mMinX = cellClamp(rawMinX);
                cells.mMaxX = cellClamp(rawMaxX);
                int rawMinZ = worldToCell(box.mLow.y);
                int rawMaxZ = worldToCell(box.mHigh.y);
                cells.mMinZ = cellClamp(rawMinZ);
                cells.mMaxZ = cellClamp(rawMaxZ);
                for (int z = cells.mMinZ; z <= cells.mMaxZ; z++) {
                    sSegment2 rightPart;
                    sSegment2 leftPart;
                    sQuadSquare square;
                    square.mLow.y = cellToWorld(z);
                    square.mHigh.y = square.mLow.y + 64.0f;
                    // the sides inside the row
                    rightPart.a.y = maxSelectByReturn(square.mLow.y, rightBox.mLow.y);
                    leftPart.a.y = maxSelectByReturn(square.mLow.y, leftBox.mLow.y);
                    rightPart.b.y = minSelectByReturn(square.mHigh.y, rightBox.mHigh.y);
                    leftPart.b.y = minSelectByReturn(square.mHigh.y, leftBox.mHigh.y);
                    rightPart.a.x = slope * rightPart.a.y + rightOffset;
                    leftPart.a.x = slope * rightPart.a.y + leftOffset;  // the right part's z
                    rightPart.b.x = slope * rightPart.b.y + rightOffset;
                    leftPart.b.x = slope * rightPart.b.y + leftOffset;
                    int lowX, highX;
                    sideCells(lowX, highX, rightPart.a.x, rightPart.b.x, leftPart.a.x, leftPart.b.x, cells.mMinX, cells.mMaxX);
                    for (int x = lowX; x <= highX; x++) {
                        square.mLow.x = cellToWorld(x);
                        square.mHigh.x = square.mLow.x + 64.0f;
                        int found = quadtreeVisitSegment(root, &level->mCells[z][x], &square, segment, mask, mode, callback, user);
                        if (found & 0x80000000) {
                            hits += ~found;   // the cell's count, stored complemented
                            return ~hits;
                        }
                        hits += found;
                    }
                }
            }
        }
    }
    return hits;
}

// treeQuerySphere for a point in the ground plane (x, z): every object of the three levels whose cell lies
// within the level's reach of it; a negative count from a cell stops the walk
extern "C" int treeQueryPoint(cWorldQuadtree* tree, const sVectorXZ* point, int mask, bool (*callback)(void* hit, void* user), void* user) {
    sBoundsXZ area;
    area.mMin.x = area.mMax.x = point->x;
    area.mMin.z = area.mMax.z = point->z;
    int hits = 0;
    int minX, maxX, minZ, maxZ;
    int x, z;
    u32 i;
    void* root;
    for (i = 0; i < 3; i++) {
        cWorldQuadtreeLevel* level = &tree->mLevel[i];
        root = level->mpRoot;
        f32 reach = *(f32*)root;
        sBoundsXZ grown;
        grown.mMin.x = area.mMin.x - reach;
        grown.mMin.z = area.mMin.z - reach;
        grown.mMax.x = area.mMax.x + reach;
        grown.mMax.z = area.mMax.z + reach;
        minX = worldToCell(grown.mMin.x);
        maxX = worldToCell(grown.mMax.x);
        minZ = worldToCell(grown.mMin.z);
        maxZ = worldToCell(grown.mMax.z);
        minX = cellClamp(minX);
        maxX = cellClamp(maxX);
        minZ = cellClamp(minZ);
        maxZ = cellClamp(maxZ);
        sQuadSquare square;
        square.mLow.y = cellToWorld(minZ);
        for (z = minZ; z <= maxZ; z++) {
            square.mHigh.y = square.mLow.y + 64.0f;
            square.mLow.x = cellToWorld(minX);
            for (x = minX; x <= maxX; x++) {
                square.mHigh.x = square.mLow.x + 64.0f;
                int found = quadtreeVisitPoint(root, &level->mCells[z][x], &square, point, mask, callback, user);
                if (found & 0x80000000) {
                    hits += ~found;   // the cell's count, stored complemented
                    return ~hits;
                }
                hits += found;
                square.mLow.x += 64.0f;
            }
            square.mLow.y += 64.0f;
        }
    }
    return hits;
}

extern "C" void worldReleaseCellsWhenChunksLow(cWorld* world) {
    if (worldChunkGetFreeCount() <= 2) {
        cWorldCell* cell = &world->mCells[0][0];
        for (u32 i = 0; i < 0x1000; i++) {
            cell->release();
            cell++;
        }
    }
}

extern "C" void worldDrainCellReads(cWorld* world) {
    while (worldFinishCellReads(world)) {
        worldReleaseCellsOutsideRequests(world);
        worldReleaseCellsWhenChunksLow(world);
    }
}

extern "C" void worldDrainAndReleaseCellReads(cWorld* world) {
    worldDrainCellReads(world);
    for (u32 i = 0; i < 16; i++) {
        cellReadRelease(&world->mWaterRecords[i]);
    }
}

extern "C" void cellRectListAdd(sCellRectList* list, s32 minX, s32 maxX, s32 minZ, s32 maxZ) {
    sCellRect* rect = &list->mRects[list->mCount];
    rect->mMinX = minX;
    rect->mMaxX = maxX;
    rect->mMinZ = minZ;
    rect->mMaxZ = maxZ;
    list->mCount++;
}

extern "C" int cellRectListContains(sCellRectList* list, s32 x, s32 z) {
    for (u32 i = 0; i < list->mCount; i++) {
        sCellRect* rect = &list->mRects[i];
        s32 minZ = rect->mMinZ;
        s32 maxZ = rect->mMaxZ;
        if (z >= minZ && z <= maxZ) {
            s32 minX = rect->mMinX;
            s32 maxX = rect->mMaxX;
            if (x >= minX && x <= maxX) {
                return 1;
            }
        }
    }
    return 0;
}

// a world chunk's particle grid: 4 x 4 cells, each with its world position
struct sParticleGridCell {
  u8 mParticles[0x1928];
  f32 mX;
  f32 mZ;
};
struct sParticleGrid {
  u8 mHeader[8];
  sParticleGridCell* mCells[4][4];
};

// a cell's loaded chunk and a chunk's particle grid
static inline cWorldChunk* chunkOf(cWorldCell* cell) { return (cWorldChunk*)cell->mpData; }
static inline sParticleGrid* gridOf(cWorldChunk* chunk) { return (sParticleGrid*)chunk->mpExtra; }
static inline sParticleGrid* gridHeld(cWorldChunk* chunk) {
    sParticleGrid* grid = (sParticleGrid*)chunk->mpExtra;
    return grid;
}

// after the reads: when list A was asked for, every loaded cell outside it is released; when list B was, the
// particle cells of the loaded cells' chunks outside it are released (and a chunk's whole grid when none is kept); then
// both requests and lists are cleared
extern "C" void worldReleaseCellsOutsideRequests(cWorld* world) {
    sParticleGrid* grid;
    u32 releaseCells = world->mCellsToRelease;
    u32 releaseParticles = world->mParticleCellsToRelease;
    if (releaseCells || releaseParticles) {
        for (int z = 0; z < 64; z++) {
            cWorldCell* cell = world->mCells[z];
            for (int x = 0; x < 64; x++, cell++) {
                if (!cell->mpData) {
                    continue;
                }
                if (releaseCells && !cellRectListContains((sCellRectList*)&world->mListA, x, z)) {
                    cell->release();
                    continue;
                }
                if (!releaseParticles) {
                    continue;
                }
                cWorldChunk* chunk = chunkOf(cell);
                if (!chunk) {
                    continue;
                }
                grid = gridOf(chunk);
                if (!grid) {
                    continue;
                }
                int kept = 0;
                for (int row = 0; row < 4; row++) {
                    for (int column = 0; column < 4; column++) {
                        sParticleGridCell* particles = grid->mCells[(u32)row][(u32)column];
                        if (particles) {
                            s16 px = (s16)(0.0625f * (particles->mX - -2048.0f));
                            s16 pz = (s16)(0.0625f * (particles->mZ - -2048.0f));
                            if (!cellRectListContains((sCellRectList*)&world->mListB, px, pz)) {
                                particleGridReleaseCell(grid, column, row);
                            } else {
                                kept++;
                            }
                        }
                    }
                }
                if (!kept) {
                    chunk->releaseExtra();
                }
            }
        }
    }
    world->mCellsToRelease = 0;
    world->mParticleCellsToRelease = 0;
    world->mListA.mCount = 0;
    world->mListB.mCount = 0;
}

extern "C" void worldReleaseAllCells(cWorld* world) {
    worldDrainCellReads(world);
    gxWaitForDrawDone();
    cWorldCell* cell = &world->mCells[0][0];
    for (u32 i = 0; i < 0x1000; i++) {
        cell->release();
        cell++;
    }
    worldChunksFreeAll();
}

// the cell map ('CMAP'): per cell a flags halfword (bit 0: the level file has the cell's data) and the cell's record
struct sCellMapEntry {
  u16 mFlags;
  s16 mRecord;
};
// true when the map says the file has no data for the cell (it is built from the 'UWCT' data instead)
static inline bool cellIsBlank(cWorld* world, s16 x, s16 z) {
    const sCellMapEntry* map;
    return !(map = (const sCellMapEntry*)world->mpCmap) ? false : !(map[x + z * 64].mFlags & 1);
}

// a cell's record in the level file (world->mCellRecordBytes bytes): the 4 x 4 patches, then their 0x40-byte blocks of up to
// 8 variants (cWorld::loadChunks's variant picks one)
struct sPatchBlock {
  sVector4 mRows[4];
};
struct sCellPatch {
  u8 mHeader[0x20];
  sPatchBlock mBlock;
  u8 mPatchData[0x54];
};
struct sCellVariant {
  sPatchBlock mBlocks[4][4];
};
struct sCellRecord {
  sCellPatch mPatches[4][4];
  sCellVariant mVariants[8];
};

// the direction of a read's cells
struct sCellStep {
    int x, z;
};

// Builds the cells of every finished read while chunks are free (a read from memory always), then frees its slot; 1 while
// a read is still in use.
extern "C" int worldFinishCellReads(cWorld* world) {
    worldWakeFileThread();
    u32 i, j, x, z;
    cWorldChunkRead* read;
    cWorldCell* cell;
    void* data;
    sCellRecord* rec;
    u32 freeChunks = worldChunkGetFreeCount();
    read = world->mWaterRecords;
    for (i = 0; freeChunks != 0 && i < 16; i++) {
        if (cellReadIsFinished(read) && (read->mHasTable || freeChunks > read->mCount)) {
            if (cellReadIsDataReady(read)) {
                sVec2 origin;
                origin.x = read->mCornerX;
                origin.y = read->mCornerZ;
                sCellCoord coord = read->mCell;
                cell = &world->mCells[coord.z][coord.x];
                sCellStep by;
                int stride;
                sVec2 step;
                if ((int)read->mColumn != 1) {
                    step.x = 64.0f;
                    by.x = 1;
                    by.z = 0;
                    stride = 1;
                    step.y = 0.0f;
                } else {
                    step.x = 0.0f;
                    by.x = 0;
                    by.z = 1;
                    stride = 64;
                    step.y = 64.0f;
                }
                step.x = by.x ? 64.0f : 0.0f;
                step.y = by.z ? 64.0f : 0.0f;
                for (j = 0; j < read->mCount; j++) {
                    data = cellReadGetElement(read, j);
                    sCellRecord record;
                    rec = &record;
                    memcpy(&record, data, world->mCellRecordBytes);
                    if (world->mVariant) {
                        sCellVariant* variant = &rec->mVariants[world->mVariant - 1];
                        for (z = 0; z < 4; z++) {
                            for (x = 0; x < 4; x++) {
                                memcpy(&rec->mPatches[z][x].mBlock, &variant->mBlocks[z][x], sizeof(sPatchBlock));
                            }
                        }
                    }
                    if (read->mHasTable) {
                        cell->mpData = ::new (data) cWorldChunk;   // the read made the chunk; constructed in place
                    } else {
                        cell->ensureData();
                    }
                    worldChunkBuildPatches((cWorldChunk*)cell->mpData, (const sChunkPatchInfo*)rec->mPatches, &origin,
                                           world->mpMaterials, cellIsBlank(world, coord.x, coord.z));
                    cell->mbReadQueued = 0;
                    world->linkCell((const u8*)&coord);
                    cell += stride;
                    coord.x += by.x;
                    coord.z += by.z;
                    origin.x += step.x;
                    origin.y += step.y;
                }
                if (!read->mHasTable) {
                    freeChunks = worldChunkGetFreeCount();
                }
            }
            cellReadRelease(read);
        }
        read++;
    }
    for (u32 i = 0; i < 16; i++) {
        if (!cellReadIsFree(&world->mWaterRecords[i])) {
            return 1;
        }
    }
    return 0;
}

// Queues the read of the cells x0..x1 of row z from the 'CHNK' copy (from memory when the level keeps it) in the first
// free slot from `slot`, and marks them pending; the slot, or -1.
extern "C" int worldQueueCellRowRead(cWorld* world, int x0, int x1, int z, int slot) {
    if (world->mFile >= 0) {
        u32 position = world->mChunkPosition;
        int count = x1 + 1 - x0;
        const sCellMapEntry* map = (const sCellMapEntry*)world->mpCmap;
        if (map) {
            int record = map[x0 + z * 64].mRecord;
            position += record * world->mCellRecordBytes;
        } else {
            position += world->mCellRecordBytes * (x0 + z * 64);
        }
        cWorldChunkRead* read = &world->mWaterRecords[slot];
        while (slot < 16 && cellReadIsInUse(read)) {
            read++;
            slot++;
        }
        if (slot >= 16) {
            return -1;
        }
        read = &world->mWaterRecords[slot];
        int queued;
        if (!world->mpTerrain) {
            queued = cellReadStart(read, 0, x0, z, count, world->mFile, position);
        } else {
            queued = cellReadStartFromData(read, 0, x0, z, count, (u8*)world->mpTerrain + (position - world->mChunkPosition), 1);
        }
        if (!queued) {
            return -1;
        }
        for (int x = x0; x <= x1; x++) {
            world->mCells[z][x].mbReadQueued = 1;
        }
        return slot;
    }
    return -1;
}

// The same for the cells z0..z1 of column x from the 'KNHC' copy (by column).
extern "C" int worldQueueCellColumnRead(cWorld* world, int x, int z0, int z1, int slot) {
    if (world->mFile >= 0) {
        u32 position = world->mKnhcPosition;
        int count = z1 + 1 - z0;
        const sCellMapEntry* map = (const sCellMapEntry*)world->mpCmap;
        if (map) {
            int record = map[x + z0 * 64].mRecord;
            position += record * world->mCellRecordBytes;
        } else {
            position += world->mCellRecordBytes * (z0 + x * 64);
        }
        cWorldChunkRead* read = &world->mWaterRecords[slot];
        while (slot < 16 && cellReadIsInUse(read)) {
            read++;
            slot++;
        }
        if (slot >= 16) {
            return -1;
        }
        if (!cellReadStart(&world->mWaterRecords[slot], 1, x, z0, count, world->mFile, position)) {
            return -1;
        }
        for (int z = z0; z <= z1; z++) {
            world->mCells[z][x].mbReadQueued = 1;
        }
        return slot;
    }
    return -1;
}

extern "C" int worldSumQueuedCellReadCounts(cWorld* world) {
    int total = 0;
    cWorldChunkRead* record = world->mWaterRecords;
    for (u32 i = 0; i < 16; i++) {
        if (cellReadIsInUse(record) && !record->mHasTable) {
            total += record->mCount;
        }
        record++;
    }
    return total;
}

// the bits 0..n-1 (an int shift: a run past bit 30 is not cleared whole)
static inline u64 lowBits(int n) {
    return (1 << n) - 1;
}

// Queues the marked cells (rows[z] bit x) by the longest run left each time, along a row ('CHNK' copy) or a column
// ('KNHC' copy), until none are left or the slots run out; the cells queued, with those queued before.
extern "C" int worldQueueCellReadsLongestFirst(cWorld* world, int x0, int z0, int width, int height, u64* rows) {
    int x;
    int bestZ1;
    int bestX1;
    int bestX0;
    int bestZ0;
    int slot = 0;
    int bestLength;
    int queued = worldSumQueuedCellReadCounts(world);
    int column;
    int z;
    u64 left = rows[0];
    for (z = 1; z < height; z++) {
        left |= rows[z];
    }
    while (left) {
        bestZ1 = -1;
        bestX1 = -1;
        bestZ0 = -1;
        bestX0 = -1;
        bestLength = 0;
        column = 0;                         // 1: the best run is a column
        for (z = 0; z < height; z++) {
            u64 row = rows[z];
            if (row) {
                int first = -1;
                int last = -1;
                u64 bit = 1;
                for (x = 0; x < width; x++) {
                    if (row & bit) {
                        last = x;
                        if (first == -1) {
                            first = x;
                        }
                    } else if (first != -1) {
                        int length = last + 1 - first;
                        if (length > bestLength) {
                            bestX0 = first;
                            bestX1 = last;
                            bestZ1 = z;
                            bestZ0 = z;
                            bestLength = length;
                            column = 0;
                            last = -1;
                            first = -1;
                        }
                    }
                    bit <<= 1;
                }
                if (first != -1) {
                    int length = last + 1 - first;
                    if (length > bestLength) {
                        bestX0 = first;
                        bestX1 = last;
                        bestZ1 = z;
                        bestZ0 = z;
                        bestLength = length;
                        column = 0;
                    }
                }
            }
        }
        u64 bit = 1;
        for (x = 0; x < width; x++) {
            u64 cells = 0;      // column x, row z at bit z
            for (z = height - 1; z >= 0; z--) {
                cells = (cells << 1) | (rows[z] & bit ? 1 : 0);
            }
            if (cells) {
                int first = -1;
                int last = -1;
                u64 zBit = 1;
                for (z = 0; z < height; z++) {
                    if (cells & zBit) {
                        last = z;
                        if (first == -1) {
                            first = z;
                        }
                    } else if (first != -1) {
                        int length = last + 1 - first;
                        if (length > bestLength) {
                            bestZ0 = first;
                            bestZ1 = last;
                            bestX1 = x;
                            bestX0 = x;
                            bestLength = length;
                            column = 1;
                            last = -1;
                            first = -1;
                        }
                    }
                    zBit <<= 1;
                }
                if (first != -1) {
                    int length = last + 1 - first;
                    if (length > bestLength) {
                        bestX1 = x;
                        bestX0 = x;
                        bestZ0 = first;
                        bestZ1 = last;
                        bestLength = length;
                        column = 1;
                    }
                }
            }
            bit <<= 1;
        }
        switch (column) {
        case 0:
            slot = worldQueueCellRowRead(world, bestX0 + x0, bestX1 + x0, bestZ1 + z0, slot);
            break;
        case 1:
            slot = worldQueueCellColumnRead(world, bestX0 + x0, bestZ0 + z0, bestZ1 + z0, slot);
            break;
        }
        if (slot < 0) {
            return queued;
        }
        queued += bestLength;
        u64 keep = ~(lowBits(bestX1 + 1) - lowBits(bestX0));
        for (z = bestZ0; z <= bestZ1; z++) {
            rows[z] &= keep;
        }
        left = rows[0];
        for (z = 1; z < height; z++) {
            left |= rows[z];
        }
    }
    return queued;
}

// Queues each row's runs of marked cells as row reads and clears their bits; the cells queued, with those queued before
// (up to the run that found no slot).
extern "C" int worldQueueCellReadsByRow(cWorld* world, int x0, int z0, int width, int height, u64* rows) {
    int slot = 0;
    int queued = worldSumQueuedCellReadCounts(world);
    int x;
    for (int z = 0; z < height; z++) {
        u64 row = rows[z];
        if (row) {
            int first = -1;
            int last = -1;
            u64 bit = 1;
            for (x = 0; x < width; x++) {
                if (row & bit) {
                    last = x;
                    if (first == -1) {
                        first = x;
                    }
                    row &= ~bit;
                } else if (first != -1) {
                    slot = worldQueueCellRowRead(world, first + x0, last + x0, z + z0, slot);
                    queued += last + 1 - first;
                    if (slot < 0) {
                        return queued;
                    }
                    last = -1;
                    first = -1;
                }
                bit <<= 1;
            }
            if (first != -1) {
                slot = worldQueueCellRowRead(world, first + x0, last + x0, z + z0, slot);
                queued += last + 1 - first;
                if (slot < 0) {
                    return queued;
                }
            }
            rows[z] = row;
        }
    }
    return queued;
}

// The same by columns.
extern "C" int worldQueueCellReadsByColumn(cWorld* world, int x0, int z0, int width, int height, u64* rows) {
    int slot = 0;
    int queued = worldSumQueuedCellReadCounts(world);
    u64 bit = 1;
    for (int x = 0; x < width; x++) {
        int z;
        int first = -1;
        int last = -1;
        for (z = 0; z < height; z++) {
            if (rows[z] & bit) {
                last = z;
                if (first == -1) {
                    first = z;
                }
                rows[z] &= ~bit;
            } else if (first != -1) {
                slot = worldQueueCellColumnRead(world, x + x0, first + z0, last + z0, slot);
                queued += last + 1 - first;
                if (slot < 0) {
                    return queued;
                }
                last = -1;
                first = -1;
            }
        }
        if (first != -1) {
            slot = worldQueueCellColumnRead(world, x + x0, first + z0, last + z0, slot);
            queued += last + 1 - first;
            if (slot < 0) {
                return queued;
            }
        }
        bit <<= 1;
    }
    return queued;
}

// Requests the cells x0..x1, z0..z1 that have no data and no read pending: a blank one is built at once from the
// 'UWCT' data (at most 8 a call), the others are queued by rows, columns or longest runs, as the file's copies allow.
// The rectangle goes to list A; mCellsToRelease grows by the chunks the queued reads lack.
extern "C" void worldRequestCellRect(cWorld* world, int x0, int x1, int z0, int z1) {
    int x;
    int z;
    int queued = 0;
    u64 rows[64];
    int width = x1 - x0 + 1;
    int height = z1 - z0 + 1;
    u32 built = 0;
    for (z = z0; z <= z1; z++) {
        u64 bit = 1;
        u64 marks = 0;
        for (x = x0; x <= x1; x++) {
            cWorldCell* cell = &world->mCells[z][x];
            if (!cell->mpData && !cell->mbReadQueued) {
                if (cellIsBlank(world, x, z)) {
                    if (built < 8 && cell->ensureData()) {
                        cWorldChunk* chunk = (cWorldChunk*)cell->mpData;
                        sCellCoord coord;
                        coord.x = x;
                        coord.z = z;
                        sVec2 origin;
                        origin.x = cellToWorld(x);
                        origin.y = cellToWorld(z);
                        worldChunkBuildPatches(chunk, (const sChunkPatchInfo*)world->mpUwct, &origin, world->mpMaterials, 1);
                        world->linkCell((const u8*)&coord);
                        built++;
                    }
                } else {
                    marks |= bit;
                }
            }
            bit <<= 1;
        }
        rows[z - z0] = marks;
    }
    if (world->mChunkPosition && world->mKnhcPosition) {
        queued = worldQueueCellReadsLongestFirst(world, x0, z0, width, height, rows);
    } else if (world->mKnhcPosition) {
        queued = worldQueueCellReadsByColumn(world, x0, z0, width, height, rows);
    } else if (world->mChunkPosition) {
        queued = worldQueueCellReadsByRow(world, x0, z0, width, height, rows);
    }
    cellRectListAdd((sCellRectList*)&world->mListA, x0, x1, z0, z1);   // sWorldCellRectList has sCellRectList's layout
    if (queued + 2 > worldChunkGetFreeCount()) {
        world->mCellsToRelease += queued + 2 - worldChunkGetFreeCount();
    }
}

// the cell of column x, row z
static inline cWorldCell* getCell(cWorld* world, s16 x, s16 z) {
    return &world->mCells[z][x];
}
static inline void* cellData(cWorldCell* cell) {
    return cell->mpData;
}

// the cell of a patch row or column (4 patches a cell)
static inline s16 patchCell(int patch) { return (s16)patch / 4; }

// makes particles over the rectangle of patches (16 world units each) from (minX, minZ) to (maxX, maxZ): a
// particle grid for each loaded cell that is not blank and has none (at most maxGrids), then the grids' cells of the
// patches in view (at most maxCells), then up to two more of any patch; the rectangle goes to list B, and the cells
// that found no free particle cell grow mParticleCellsToRelease
extern "C" void worldMakeParticlesInRect(cWorld* world, u32 maxGrids, u32 maxCells, f32 minX, f32 maxX, f32 minZ, f32 maxZ) {
    int x0 = (s16)(0.0625f * (minX - -2048.0f));
    int x1 = (s16)(0.0625f * (maxX - -2048.0f));
    int z0 = (s16)(0.0625f * (minZ - -2048.0f));
    int z1 = (s16)(0.0625f * (maxZ - -2048.0f));
    x0 = patchRowClamp(x0);
    x1 = patchRowClamp(x1);
    z0 = patchRowClamp(z0);
    z1 = patchRowClamp(z1);
    u32 grids = 0;
    u32 made = 0;
    u32 failed = 0;
    for (int z = z0; z <= z1; z++) {
        for (int x = x0; x <= x1; x++) {
            s16 cellZ = patchCell(z);
            s16 cellX = patchCell(x);
            cWorldChunk* chunk = chunkOf(&world->mCells[cellZ][cellX]);
            if (chunk && !cellIsBlank(world, cellX, cellZ) && !chunk->mpExtra && particleGridGetFreelistCount()
                && grids < maxGrids && chunk->ensureExtra() && chunk->mpExtra) {
                vec2Set((f32*)chunk->mpExtra, (s16)(cellX * 64 - 2048), (s16)(cellZ * 64 - 2048));
                grids++;
            }
        }
    }
    for (int z = z0; z <= z1; z++) {
        s16 cellZ = patchCell(z);
        for (int x = x0; x <= x1; x++) {
            s16 cellX = patchCell(x);
            cWorldChunk* chunk = chunkOf(&world->mCells[cellZ][cellX]);
            if (!chunk) {
                continue;
            }
            sParticleGrid* grid = gridHeld(chunk);
            if (!grid) {
                continue;
            }
            if (particleCellGetFreelistCount()) {
                if (made < maxCells) {
                    int patchZ = z % 4;
                    int patchX = x % 4;
                    if (!grid->mCells[patchZ][patchX] && ((chunk->mKinds >> ((patchX + patchZ * 4) * 2)) & 3)) {
                        particleGridMakeCell(grid, patchX, patchZ);
                        if (grid->mCells[patchZ][patchX]) {
                            made++;
                        }
                    }
                }
            } else {
                failed++;
            }
        }
    }
    if (particleCellGetFreelistCount() && made < 2) {
        for (int z = z0; z <= z1; z++) {
            s16 cellZ = patchCell(z);
            for (int x = x0; x <= x1; x++) {
                s16 cellX = patchCell(x);
                cWorldChunk* chunk = (cWorldChunk*)world->mCells[cellZ][cellX].mpData;
                if (!chunk) {
                    continue;
                }
                sParticleGrid* grid = gridOf(chunk);
                if (!grid) {
                    continue;
                }
                if (particleCellGetFreelistCount()) {
                    if (made < 2) {
                        int patchZ = z % 4;
                        int patchX = x % 4;
                        if (!grid->mCells[patchZ][patchX]) {
                            particleGridMakeCell(grid, patchX, patchZ);
                            if (grid->mCells[patchZ][patchX]) {
                                made++;
                            }
                        }
                    }
                } else {
                    failed++;
                }
            }
        }
    }
    cellRectListAdd((sCellRectList*)&world->mListB, x0, x1, z0, z1);
    if (failed > (u32)particleCellGetFreelistCount()) {
        world->mParticleCellsToRelease += failed - particleGridGetFreelistCount();
    }
}

// a column kept in the grid
static inline int columnClamp(int cell) {
    return cellClampIf(cell);
}

// is the cell under (x, z) loaded (its data there)?
extern "C" int worldIsCellLoadedAt(cWorld* world, const sVec2* xz) {
    int column = worldToCell(xz->x);
    int row = worldToCell(xz->y);
    column = columnClamp(column);
    row = cellClamp(row);
    return world->mCells[row][column].mpData != 0;
}

// are all the cells under the rectangle loaded?
extern "C" int worldAreCellsLoadedInRect(cWorld* world, const sWorldRect* rect) {
    u32 minX;
    int minZ;
    s32 maxX;
    minX = worldToCell(rect->mMinX);
    minZ = worldToCell(rect->mMinZ);
    maxX = worldToCell(rect->mMaxX);
    s32 maxZ = worldToCell(rect->mMaxZ);
    minX = cellClamp(minX);
    minZ = cellClamp(minZ);
    maxX = cellClamp(maxX);
    maxZ = cellClamp(maxZ);
    for (int z = minZ; z <= maxZ; z++) {
        for (int x = minX; x <= maxX; x++) {
            if (!world->mCells[z][x].mpData) {
                return 0;
            }
        }
    }
    return 1;
}

extern "C" void* worldWaitForCellData(cWorld* world, int x, int z) {
    cWorldCell* cell = getCell(world, x, z);
    void* data;
    while (!(data = cellData(cell))) {
        worldRequestCellRect(world, x, x, z, z);
        worldFinishCellReads(world);
        worldReleaseCellsOutsideRequests(world);
        worldReleaseCellsWhenChunksLow(world);
    }
    return data;
}

// a patch index kept in a cell's 4 x 4 patches
static inline s16 patchClamp(s16 patch) {
    s16 high = 3;
    if (patch < high) {
        high = patch;
    }
    return high > 0 ? high : 0;
}

// patchClamp, for worldFindLoadedPatchAt
static inline s16 patchClampIf(s16 patch) {
    s16 high = 3;
    if (patch < high) {
        high = patch;
    }
    if (high > 0) {
        return high;
    }
    return 0;
}

// a world chunk's patch (16 per chunk, 4 x 4 by row)
struct sChunkPatch {
  u8 mPatchData[0x118];
};

// the patch of the loaded cell under (x, z) (16 world units each, from the cell's low corner); 0 outside the
// world or when the cell is not loaded
extern "C" sChunkPatch* worldFindLoadedPatchAt(cWorld* world, const sVec2* xz) {
    if (xz->x > -2048.0f && xz->x < 2048.0f && xz->y > -2048.0f && xz->y < 2048.0f) {
        int column = worldToCell(xz->x);
        int row = worldToCell(xz->y);
        column = columnClamp(column);
        row = cellClamp(row);
        sChunkPatch(*patches)[4] = (sChunkPatch(*)[4])world->mCells[row][column].mpData;
        if (patches) {
            sVec2 corner;
            corner.x = cellToWorld(column);
            corner.y = cellToWorld(row);
            f32 ox = corner.x;
            s16 x = (s16)(0.0625f * (xz->x - ox));
            f32 oz = corner.y;
            s16 z = (s16)(0.0625f * (xz->y - oz));
            x = patchClampIf(x);
            z = patchClampIf(z);
            return &patches[z][x];
        }
    }
    return 0;
}

extern "C" s16 worldXToCellColumn(f32 x) {
    s16 cell = (s16)(0.015625f * (x - -2048.0f));
    if ((f32)(cell * 64 - 2048) > x) {
        cell--;
    }
    return cell;
}

extern "C" s16 worldZToCellRow(f32 z) {
    s16 cell = (s16)(0.015625f * (z - -2048.0f));
    if ((f32)(cell * 64 - 2048) > z) {
        cell--;
    }
    return cell;
}

extern "C" int mathClampInt(int value, int low, int high) {
    if (value < high) {
        high = value;
    }
    if (high > low) {
        low = high;
    }
    return low;
}

extern "C" void* cellGetData(cWorldCell* cell) {
    return cell->mpData;
}

extern "C" f32 cellColumnToWorldX(s16 cell) {
    return (s16)(cell * 64 - 2048);
}

extern "C" f32 cellRowToWorldZ(s16 cell) {
    return (s16)(cell * 64 - 2048);
}

// probes the terrain at (x, z): the cell's chunk (waited for while the mission plays) probed at its patch, else
// the collision model's ground without a patch; the cell's tile index added to the hit's (4 tiles per cell); y -1 when
// nothing (outside the world)
extern "C" void worldProbeTerrainAt(cWorld* world, const f32* xz, void* out) {
    cProbeHit* hit = (cProbeHit*)out;
    const sVec2* point = (const sVec2*)xz;
    hit->mFlags = 0;
    if (point->x > -2048.0f && point->x < 2048.0f && point->y > -2048.0f && point->y < 2048.0f) {
        int column = worldToCell(point->x);
        int row = worldToCell(point->y);
        column = columnClamp(column);
        row = cellClamp(row);
        cWorldChunk* chunk = (cWorldChunk*)world->mCells[row][column].mpData;
        if (!chunk && world->mbMissionRunning) {
            chunk = (cWorldChunk*)worldWaitForCellData(world, column, row);
        }
        sVec2 corner;
        corner.x = cellToWorld(column);
        corner.y = cellToWorld(row);
        if (chunk) {
            worldChunkProbePatchAt(chunk, point, &corner, (sChunkProbe*)hit);
            int cellX = hit->mCellX;
            cellX += (u16)(column * 4);
            hit->mCellX = cellX;
            int cellZ = hit->mCellZ;
            cellZ += (u16)(row * 4);
            hit->mCellZ = cellZ;
            return;
        }
        if (world->mpCollision) {
            worldChunkProbeAtNoPatch(point, &corner, (sChunkProbe*)hit);
            int cellX = hit->mCellX;
            cellX += (u16)(column * 4);
            hit->mCellX = cellX;
            int cellZ = hit->mCellZ;
            cellZ += (u16)(row * 4);
            hit->mCellZ = cellZ;
            return;
        }
    }
    hit->mFlags = 0;
    hit->mPosition.y = -1.0f;
}

extern "C" int worldIsMissionPlaying(cWorld* world) {
    return world->mbMissionRunning;
}

extern "C" void probeHitClear(cProbeHit* hit) {
    hit->mFlags = 0;
    hit->mPosition.y = -1.0f;
}

// moves the segment's end towards its other end by t of the way
static inline void segmentEndMove(sVector4* end, const sVector4* other, f32 t) {
    sVector4 along = vec3Sub(*other, *end);
    sVector4 step = vec4ScaleInto(along, t);
    vec3AddInPlace(end, &step);
}

static inline bool floatEquals(f32 a, f32 b) {
    return !(a != b);
}

// the segment against the terrain: clipped to the world's square, then the cells it crosses walked from its
// start's cell to its end's (along z, stepping x where the line leaves the cell's column), the first hit kept
extern "C" int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit) {
    cWorldCell* row;
    int x;
    int z;
    int startZ;
    int endX;
    int endZ;
    int startX;
    sSegment clipped;
    segmentAssign(&clipped, segment);
    sVec2 corner;
    __ct__8sVector2Fv(&corner);
    chunkProbeSetFlag21((sChunkProbe*)hit, 0);
    if (clipped.mStart.x < -2048.0f) {
        segmentEndMove(&clipped.mStart, &clipped.mEnd, (-2048.0f - clipped.mStart.x) / (clipped.mEnd.x - clipped.mStart.x));
    }
    if (clipped.mStart.z < -2048.0f) {
        segmentEndMove(&clipped.mStart, &clipped.mEnd, (-2048.0f - clipped.mStart.z) / (clipped.mEnd.z - clipped.mStart.z));
    }
    if (clipped.mEnd.x < -2048.0f) {
        segmentEndMove(&clipped.mEnd, &clipped.mStart, (-2048.0f - clipped.mEnd.x) / (clipped.mStart.x - clipped.mEnd.x));
    }
    if (clipped.mEnd.z < -2048.0f) {
        segmentEndMove(&clipped.mEnd, &clipped.mStart, (-2048.0f - clipped.mEnd.z) / (clipped.mStart.z - clipped.mEnd.z));
    }
    if (clipped.mStart.x > 2048.0f) {
        segmentEndMove(&clipped.mStart, &clipped.mEnd, (2048.0f - clipped.mStart.x) / (clipped.mEnd.x - clipped.mStart.x));
    }
    if (clipped.mStart.z > 2048.0f) {
        segmentEndMove(&clipped.mStart, &clipped.mEnd, (2048.0f - clipped.mStart.z) / (clipped.mEnd.z - clipped.mStart.z));
    }
    if (clipped.mEnd.x > 2048.0f) {
        segmentEndMove(&clipped.mEnd, &clipped.mStart, (2048.0f - clipped.mEnd.x) / (clipped.mStart.x - clipped.mEnd.x));
    }
    if (clipped.mEnd.z > 2048.0f) {
        segmentEndMove(&clipped.mEnd, &clipped.mStart, (2048.0f - clipped.mEnd.z) / (clipped.mStart.z - clipped.mEnd.z));
    }
    endX = worldXToCellColumn(clipped.mEnd.x);
    endZ = worldZToCellRow(clipped.mEnd.z);
    startX = worldXToCellColumn(clipped.mStart.x);
    startZ = worldZToCellRow(clipped.mStart.z);
    endX = mathClampInt(endX, 0, 63);
    endZ = mathClampInt(endZ, 0, 63);
    x = mathClampInt(startX, 0, 63);
    z = mathClampInt(startZ, 0, 63);
    corner.x = cellColumnToWorldX(x);
    corner.y = cellRowToWorldZ(z);
    row = world->mCells[z];
    {
        cWorldChunk* chunk = (cWorldChunk*)cellGetData(&row[x]);
        if (!chunk && worldIsMissionPlaying(world)) {
            chunk = (cWorldChunk*)worldWaitForCellData(world, x, z);
        }
        if (chunk) {
            if (worldChunkIntersectSegment(chunk, &clipped, &corner, (sChunkProbe*)hit)) {
                return 1;
            }
        } else if (worldChunkIntersectSegmentNoChunk(&clipped, &corner, (sChunkProbe*)hit)) {
            return 1;
        }
    }
    f32 dz = clipped.mEnd.z - clipped.mStart.z;
    f32 dx = clipped.mEnd.x - clipped.mStart.x;
    if (floatEquals(dz, 0.0f)) {
        dz = 0.0001f;
    }
    f32 slope = dx / dz;
    f32 offset = clipped.mStart.x - slope * clipped.mStart.z;
    if (endZ > z) {
        while (z != endZ || x != endX) {
            if (z != endZ) {
                f32 nextZ = corner.y + 64.0f;
                f32 across = slope * nextZ + offset - corner.x;
                if (across < 0.0f) {
                    corner.x -= 64.0f;
                    x--;
                } else if (across > 64.0f) {
                    corner.x += 64.0f;
                    x++;
                } else {
                    z++;
                    corner.y = nextZ;
                    row += 64;
                }
            } else if (x < endX) {
                x++;
                corner.x += 64.0f;
            } else {
                x--;
                corner.x -= 64.0f;
            }
            {
                cWorldChunk* chunk = (cWorldChunk*)cellGetData(&row[x]);
                if (!chunk && worldIsMissionPlaying(world)) {
                    chunk = (cWorldChunk*)worldWaitForCellData(world, x, z);
                }
                if (chunk) {
                    if (worldChunkIntersectSegment(chunk, &clipped, &corner, (sChunkProbe*)hit)) {
                        return 1;
                    }
                } else if (worldChunkIntersectSegmentNoChunk(&clipped, &corner, (sChunkProbe*)hit)) {
                    return 1;
                }
            }
        }
    } else {
        while (z != endZ || x != endX) {
            if (z != endZ) {
                f32 across = slope * corner.y + offset - corner.x;
                if (across < 0.0f) {
                    corner.x -= 64.0f;
                    x--;
                } else if (across > 64.0f) {
                    corner.x += 64.0f;
                    x++;
                } else {
                    z--;
                    corner.y -= 64.0f;
                    row -= 64;
                }
            } else if (x < endX) {
                x++;
                corner.x += 64.0f;
            } else {
                x--;
                corner.x -= 64.0f;
            }
            {
                cWorldChunk* chunk = (cWorldChunk*)cellGetData(&row[x]);
                if (!chunk && worldIsMissionPlaying(world)) {
                    chunk = (cWorldChunk*)worldWaitForCellData(world, x, z);
                }
                if (chunk) {
                    if (worldChunkIntersectSegment(chunk, &clipped, &corner, (sChunkProbe*)hit)) {
                        return 1;
                    }
                } else if (worldChunkIntersectSegmentNoChunk(&clipped, &corner, (sChunkProbe*)hit)) {
                    return 1;
                }
            }
        }
    }
    probeHitClear(hit);
    return 0;
}

extern "C" void segmentAssign(sSegment* dest, const sSegment* source) {
    dest->mStart = source->mStart;
    dest->mEnd = source->mEnd;
}

extern "C" void waterFillHitAtPoint(cWorld* __restrict world, sVectorXZ* xz, sWaterHit* hit) {
    f32 x = xz->x;
    if (x > -2048.0f && x < 2048.0f) {
        if (xz->z > -2048.0f && xz->z < 2048.0f) {
            f32 z = xz->z;
            hit->mPosition.x = x;
            hit->mPosition.y = world->mWaterLevel;
            hit->mPosition.z = z;
            psCopyVec4(&hit->mNormal, &gAxisY);
            hit->mColour[0] = gProbeColour[0];
            hit->mColour[1] = gProbeColour[1];
            hit->mColour[2] = gProbeColour[2];
            hit->mColour[3] = gProbeColour[3];
        }
    }
}

// the height of a box corner placed by the matrix's rows
static inline f32 cornerHeight(const sVector4* matrix, f32 x, f32 y, f32 z) {
    return matrix[0].y * x + matrix[1].y * y + matrix[2].y * z + matrix[3].y;
}

// the lower of two heights
static inline f32 lowerOf(f32 a, f32 b) {
    if (a < b) {
        return a;
    }
    return b;
}

// is the box (min and max) placed by the matrix (rows) with the margin above the water's highest level (its
// level plus its swell)? The lowest of the eight corners when the matrix tilts, else the box's bottom
extern "C" bool worldIsBoxAboveWater(cWorld* world, const sVector4* matrix, const sVector4* box, const cNodeHierarchy* owner,
                            f32 margin) {
    f32 lowest;
    bool tilted = false;
    if (1.0f != matrix[1].y) {
        tilted = true;
    }
    if (tilted) {
        lowest = 1000000000.0f;                 // above any height
        lowest = lowerOf(cornerHeight(matrix, box[0].x, box[0].y, box[0].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[0].x, box[0].y, box[1].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[1].x, box[0].y, box[0].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[1].x, box[0].y, box[1].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[0].x, box[1].y, box[0].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[0].x, box[1].y, box[1].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[1].x, box[1].y, box[0].z), lowest);
        lowest = lowerOf(cornerHeight(matrix, box[1].x, box[1].y, box[1].z), lowest);
        lowest += margin;
    } else {
        lowest = box[0].y + (matrix[3].y + margin);
    }
    return lowest >= world->mWaterHeight + world->mSwellAmplitude;
}

// where the segment going down crosses the water level (0 when it does not)
extern "C" int waterIntersectSegmentFromAbove(cWorld* world, const sSegment* segment, sWaterHit* hit) {
    if (segment->mEnd.y > world->mWaterLevel || segment->mStart.y <= world->mWaterLevel) {
        return 0;
    }
    f32 water = world->mWaterLevel;
    f32 startY = segment->mStart.y;
    f32 endY = segment->mEnd.y;
    f32 above = startY - water;
    f32 drop = startY - endY;
    f32 t = above / drop;
    hit->mPosition.x = lerpf(segment->mStart.x, segment->mEnd.x, t);
    hit->mPosition.y = water;
    hit->mPosition.z = lerpf(segment->mStart.z, segment->mEnd.z, t);
    hit->mPosition.w = 1.0f;
    psCopyVec4(&hit->mNormal, &gAxisY);
    hit->mColour[0] = gProbeColour[0];
    hit->mColour[1] = gProbeColour[1];
    hit->mColour[2] = gProbeColour[2];
    hit->mColour[3] = gProbeColour[3];
    return 1;
}

cWorldChunkRead::cWorldChunkRead() {
    mpRequest = 0;
    mCount = 0;
    mColumn = 0;
    mDoneCount = 0;
    mHasTable = 0;
    mInUse = 0;
    mCornerX = 0.0f;
    mCornerZ = 0.0f;
    mCell.x = 0;
    mCell.z = 0;
    for (u32 i = 0; i < 24; i++) {
        mpChunks[i] = 0;
    }
}

cWorldChunkRead::~cWorldChunkRead() {
    cellReadRelease(this);
}

extern "C" void cellReadInit(cWorldChunkRead* record, u8 d, u8 b, u8 c, int e) {
    record->mCell.x = b;
    record->mCell.z = c;
    record->mCount = e;
    record->mCornerX = (s16)(b * 64 - 2048);
    record->mCornerZ = (s16)(c * 64 - 2048);
    record->mColumn = d;
    record->mDoneCount = 0;
    for (u32 i = 0; i < 24; i++) {
        record->mpChunks[i] = 0;
    }
    record->mInUse = 1;
}

extern "C" void cellReadIncrementDone(cWorldChunkRead* record) {
    record->mDoneCount++;
}

extern "C" void cellReadIncrementDoneFromData(cWorldChunkRead* record) {
    cellReadIncrementDone(record);
}

// starts the read of count cells (at most 24) from data: copied now into new world chunks when fromTable (when
// enough chunks and ARAM requests are free), else queued as one raw read; 0 when it cannot start
extern "C" int cellReadStartFromData(cWorldChunkRead* record, u8 d, u8 b, u8 c, u8 count, const void* data, int fromTable) {
    if (fromTable) {
        if (count > 24) {
            return 0;
        }
        if (worldChunkGetFreeCount() < count) {
            return 0;
        }
        if (aramGetFreeRequestCount() < count + 16u) {
            return 0;
        }
        record->mHasTable = fromTable;
        cellReadInit(record, d, b, c, count);
        for (u32 i = 0; i < count; i++) {
            record->mpChunks[i] = new cWorldChunk;
        }
        for (u32 i = 0; i < count; i++) {
            memcpy(record->mpChunks[i], (const u8*)data + i * gWorldChunkElementSize, gWorldChunkElementSize);
            cellReadIncrementDoneFromData(record);
        }
    } else {
        record->mpRequest = queueRawRead((void*)data, gWorldChunkElementSize * count);
        if (!record->mpRequest) {
            return 0;
        }
        record->mHasTable = fromTable;
        cellReadInit(record, d, b, c, count);
    }
    return 1;
}

extern "C" int cellReadStart(cWorldChunkRead* record, u8 d, u8 b, u8 c, u8 count, int handle, u32 offset) {
    record->mHasTable = 0;
    record->mpRequest = queueFileRead(handle, offset, gWorldChunkElementSize * count);
    if (!record->mpRequest) {
        return 0;
    }
    cellReadInit(record, d, b, c, count);
    return 1;
}

extern "C" void cellReadRelease(cWorldChunkRead* record) {
    if (record->mpRequest) {
        releaseStreamingRequest(record->mpRequest);
        record->mpRequest = 0;
    }
    record->mDoneCount = 0;
    record->mCount = 0;
    record->mColumn = 0;
    record->mHasTable = 0;
    record->mInUse = 0;
}

extern "C" int cellReadIsFree(cWorldChunkRead* record) {
    return !record->mInUse;
}

extern "C" int cellReadIsInUse(cWorldChunkRead* record) {
    if (record->mHasTable) {
        return record->mInUse != 0;
    }
    return record->mpRequest != 0;
}

extern "C" int cellReadIsFinished(cWorldChunkRead* record) {
    if (record->mHasTable) {
        return record->mDoneCount >= record->mCount;
    }
    cStreamingBufferAllocation* request = record->mpRequest;
    if (request && request->mFinished) {
        return 1;
    }
    return 0;
}

extern "C" int cellReadIsDataReady(cWorldChunkRead* record) {
    if (!cellReadIsFinished(record)) {
        return 0;
    }
    if (record->mHasTable) {
        return 1;
    }
    cStreamingBufferAllocation* request = record->mpRequest;
    if (request && request->mFinished) {
        return 1;
    }
    return 0;
}

extern "C" void* cellReadGetElement(cWorldChunkRead* record, int index) {
    if (!cellReadIsFinished(record)) {
        return 0;
    }
    if (record->mHasTable) {
        return record->mpChunks[index];
    }
    return (u8*)record->mpRequest->mData + gWorldChunkElementSize * index;
}

extern "C" void worldWakeFileThread() {
    wakeFileThread();
}

extern "C" void worldSetPatchDrawState(cWorld* world, u32 value) {
    world->mPatchDrawState = value;
}

extern "C" void worldClassifyTreesForView(cWorld* world) {
    treeClassifyCellsForView(&world->mTree0);
    treeClassifyCellsForView(&world->mTree1);
    treeClassifyCellsForView(&world->mTree2);
}

// finishes the reads, then requests the cells within the view's range (mFarClip) of its position
extern "C" void worldRequestCellsAroundView(cWorld* world, cViewer* view) {
    f32 x = view->mAttach.mPosition.x;
    f32 z = view->mAttach.mPosition.z;
    f32 range = view->mFarClip;
    int x0 = worldToCell(x - range);
    int x1 = worldToCell(x + range);
    int z0 = worldToCell(z - range);
    int z1 = worldToCell(z + range);
    x0 = cellClamp(x0);
    z0 = cellClamp(z0);
    x1 = cellClamp(x1);
    z1 = cellClamp(z1);
    worldFinishCellReads(world);
    worldRequestCellRect(world, x0, x1, z0, z1);
}

// classifies the patches of the loaded cells under the current view's frustum box against the view (or
// clears a chunk's kinds when its mbBlank is set); mbAllCellsLoaded stays 1 only when every cell there is loaded
extern "C" void worldClassifyPatchesInView(cWorld* world) {
    cViewer* view = gCurrentView;
    int x0 = worldToCell(view->mFrustum.mMin.v[0]);
    int x1 = worldToCell(view->mFrustum.mMax.v[0]);
    int z0 = worldToCell(view->mFrustum.mMin.v[2]);
    int z1 = worldToCell(view->mFrustum.mMax.v[2]);
    x0 = cellClamp(x0);
    z0 = cellClamp(z0);
    x1 = cellClamp(x1);
    z1 = cellClamp(z1);
    world->mbAllCellsLoaded = 1;
    for (int z = z0; z <= z1; z++) {
        int x;
        cWorldCell* cell = &world->mCells[z][x0];
        for (x = x0; x <= x1; cell++, x++) {
            if (cell->mpData) {
                cWorldChunk* chunk = (cWorldChunk*)cell->mpData;
                sVec2 corner;
                corner.x = cellToWorld(x);
                corner.y = cellToWorld(z);
                if (!chunk->mbBlank) {
                    worldChunkClassifyPatchesInView(chunk, &corner);
                } else {
                    chunk->mKinds = 0;
                }
            } else {
                world->mbAllCellsLoaded = 0;
            }
        }
    }
}

extern "C" void worldBeginPatchDrawState(cWorld* world) {
    patchBeginDrawState(world->mPatchDrawState);
    s32 fog = gFogMode;
    gJointViewPlaneTest = 1;
    if (fog != 1) {
        drawStateSetFogMode(1);
    }
}

extern "C" void worldEndPatchDrawState(cWorld*) {
    patchEndDrawState();
}

// draws the world's model (its render) unless mPatchDrawState is set, with the clear colour as the ambient colour and
// gProbeColour as the material colour and the alpha test (1, 0); then restores both colours and sets the blend mode to
// blend, source alpha over inverse source alpha
extern "C" void worldDrawModel(cWorld* world) {
    GXColor ambient;
    ambient.r = gAmbientColour.r;
    ambient.g = gAmbientColour.g;
    ambient.b = gAmbientColour.b;
    ambient.a = gAmbientColour.a;
    u8 red = gMaterialColour.r;
    u8 green = gMaterialColour.g;
    u8 blue = gMaterialColour.b;
    u8 alpha = gMaterialColour.a;
    gxSetAmbientColour((const GXColor*)kColourByteBlack);
    gMaterialColour.r = gProbeColour[0];
    gMaterialColour.g = gProbeColour[1];
    gMaterialColour.b = gProbeColour[2];
    gMaterialColour.a = gProbeColour[3];
    int mode = gAlphaTestMode;
    if (mode != 1 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(1, 0);
    }
    if (world->mpModel && !world->mPatchDrawState) {
        world->mpModel->render();
    }
    gxSetAmbientColour(&ambient);
    gMaterialColour.r = red;
    gMaterialColour.g = green;
    gMaterialColour.b = blue;
    gMaterialColour.a = alpha;
    setBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

// a chunk to draw: its cell's low corner and the chunk (patchDrawByKind reads the corner)
struct sChunkDraw {
    sVec2 mCorner;
    cWorldChunk* mpChunk;
};

// the cell (x, z) of the grid
static inline cWorldCell* cellAt(cWorld* world, int x, int z) {
    return &world->mCells[z][x];
}

// the cell walk's order, front to back along the view's forward direction: 1 when it points to +x, 2 when to +z
static inline int frontToBackOrder(const cViewer* view) {
    int order = view->mAttach.mForward.z > 0.0f ? 2 : 0;
    return (view->mAttach.mForward.x > 0.0f) | order;
}

// the cell's chunk when it has patches in view (mKinds), else 0
static inline cWorldChunk* cellChunkInView(cWorldCell* cell) {
    cWorldChunk* chunk = (cWorldChunk*)cell->mpData;
    if (chunk) {
        if (chunk->mKinds) {
            return chunk;
        }
        return 0;
    }
    return 0;
}

// queues the chunk of the cell (at x, z) when it has patches in view, with the cell's corner in the next record
static inline sChunkDraw* queueChunk(cWorldCell* cell, sBucketSet* set, sChunkDraw* record, int x, int z) {
    cWorldChunk* chunk = cellChunkInView(cell);
    if (chunk) {
        record->mCorner.x = cellToWorld(x);
        record->mCorner.y = cellToWorld(z);
        record->mpChunk = chunk;
        worldChunkVisitVisiblePatches(chunk, set, record);
        record++;
    }
    return record;
}

// the view's pass read again
template <class T> static inline T passOf(const T& pass) { return pass; }

// draws the terrain: sets mPatchDrawState to value, classifies the trees (unless flags 2), requests and classifies
// the cells around the view, draws the world model first (worldDrawModel) on the view's first pass; then (not on the
// reflection pass unless the render flags hold 2) queues the chunks of the view's cells in the bucket set front to
// back by the view's forward direction (unless flags 1) and draws them as the set is destroyed
extern "C" void worldDrawChunks(cWorld* world, int value, int flags) {
    cViewer* view = gCurrentView;
    worldSetPatchDrawState(world, value);
    loadLockedCache();
    if (!(flags & 2)) {
        worldClassifyTreesForView(world);
    }
    worldRequestCellsAroundView(world, view);
    worldClassifyPatchesInView(world);
    if (gCurrentView->mbMirroredAtWater == 0 || (gCurrentView->mbMirroredAtWater == 1 && (gRenderFlags & 1))) {
        clearLockedCacheLoaded();
        worldDrawModel(world);
        loadLockedCache();
    }
    int x0 = worldToCell(view->mFrustum.mMin.v[0]);
    int x1 = worldToCell(view->mFrustum.mMax.v[0]);
    int z0 = worldToCell(view->mFrustum.mMin.v[2]);
    int z1 = worldToCell(view->mFrustum.mMax.v[2]);
    x0 = cellClamp(x0);
    z0 = cellClamp(z0);
    x1 = cellClamp(x1);
    z1 = cellClamp(z1);
    int order = (view->mAttach.mForward.x > 0.0f) | (view->mAttach.mForward.z > 0.0f ? 2 : 0);
    if (!(gRenderFlags & 2) && passOf(gCurrentView->mbMirroredAtWater) == 1) {
        clearLockedCacheLoaded();
        return;
    }
    worldBeginPatchDrawState(world);
    if (gCurrentView->mbMirroredAtWater == 1) {
        int mode = gAlphaTestMode;
        if (mode != 1 || gAlphaCompareReference != 0) {
            gxSetAlphaCompareMode(1, 0);
        }
    }
    gBucketSetInUse = 1;
    int skip = flags & 1;
    sBucketSet* set = new (&gDrawBucketSet) sBucketSet((u32)patchDrawByKind, 0);
    if (set && !skip) {
        int z;
        sChunkDraw records[800];
        sChunkDraw* record = records;
        int x;
        cWorldCell* cell;
        switch (order) {
        case 0:
            for (z = z1; z >= z0; z--) {
                cell = cellAt(world, x1, z);
                for (x = x1; x >= x0; cell--, x--) {
                    record = queueChunk(cell, set, record, x, z);
                }
            }
            break;
        case 1:
            for (z = z1; z >= z0; z--) {
                cell = cellAt(world, x0, z);
                for (x = x0; x <= x1; cell++, x++) {
                    record = queueChunk(cell, set, record, x, z);
                }
            }
            break;
        case 2:
            for (z = z0; z <= z1; z++) {
                cell = cellAt(world, x1, z);
                for (x = x1; x >= x0; cell--, x--) {
                    record = queueChunk(cell, set, record, x, z);
                }
            }
            break;
        case 3:
        default:
            for (z = z0; z <= z1; z++) {
                cell = cellAt(world, x0, z);
                for (x = x0; x <= x1; cell++, x++) {
                    record = queueChunk(cell, set, record, x, z);
                }
            }
            break;
        }
        delete set;
    }
    worldEndPatchDrawState(world);
    clearLockedCacheLoaded();
}

// the patch nodes of the cell (x, z): queued with its chunk when the chunk has patches in view, the cell's corner in the
// next record
static inline sChunkDraw* queueChunkNodes(cWorldCell* cell, sBucketSet* set, sChunkDraw* record, int x, int z) {
    cWorldChunk* chunk = cellChunkInView(cell);
    if (chunk) {
        record->mCorner.x = cellToWorld(x);
        record->mCorner.y = cellToWorld(z);
        record->mpChunk = chunk;
        worldChunkVisitVisiblePatchNodes(chunk, set, (const s16*)cell->mBezierDecalHeads, record);
        record++;
    }
    return record;
}

// draws the objects on the terrain with the depth update off: unless kind is set, the patch nodes of the
// view's cells front to back (bezierDecalDrawOnPatch in the bucket set); then the decals of kind
extern "C" void worldDrawPatchNodesAndDecals(cWorld* world, int pass, int kind) {
    sChunkDraw* record;
    cViewer* view = gCurrentView;
    int x0 = worldToCell(view->mFrustum.mMin.v[0]);
    int x1 = worldToCell(view->mFrustum.mMax.v[0]);
    int z0 = worldToCell(view->mFrustum.mMin.v[2]);
    int z1 = worldToCell(view->mFrustum.mMax.v[2]);
    int z;
    x0 = cellClamp(x0);
    z0 = cellClamp(z0);
    x1 = cellClamp(x1);
    z1 = cellClamp(z1);
    drawStateSetDepthUpdate(0);
    if (!kind) {
        bezierDecalsSetDrawState(pass);
        gBucketSetInUse = 1;
        sBucketSet* set = new (&gDrawBucketSet) sBucketSet((u32)bezierDecalDrawOnPatch, 1);
        if (set) {
            sChunkDraw records[800];
            record = records;
            int x;
            cWorldCell* cell;
            switch (frontToBackOrder(gCurrentView)) {
            case 0:
                for (z = z1; z >= z0; z--) {
                    cell = cellAt(world, x1, z);
                    for (x = x1; x >= x0; cell--, x--) {
                        record = queueChunkNodes(cell, set, record, x, z);
                    }
                }
                break;
            case 1:
                for (z = z1; z >= z0; z--) {
                    cell = cellAt(world, x0, z);
                    for (x = x0; x <= x1; cell++, x++) {
                        record = queueChunkNodes(cell, set, record, x, z);
                    }
                }
                break;
            case 2:
                for (z = z0; z <= z1; z++) {
                    cell = cellAt(world, x1, z);
                    for (x = x1; x >= x0; cell--, x--) {
                        record = queueChunkNodes(cell, set, record, x, z);
                    }
                }
                break;
            case 3:
            default:
                for (z = z0; z <= z1; z++) {
                    cell = cellAt(world, x0, z);
                    for (x = x0; x <= x1; cell++, x++) {
                        record = queueChunkNodes(cell, set, record, x, z);
                    }
                }
                break;
            }
            delete set;
        }
        gxResetZScaleOffsetAndAlphaCompare();
    }
    decalBeginDrawState(pass);
    decalDrawKind(kind);
    gxResetZScaleOffset();
    drawStateSetDepthUpdate(1);
    drawStateSetBlendMode(1);
}

// the rectangle within gParticleViewRange of the view's position in x and z: its cells (clamped to the grid) and its
// world bounds
extern "C" void worldGetParticleRect(cWorld*, cViewer* view, int* x0, int* x1, int* z0, int* z1, f32* minX, f32* maxX,
                            f32* minZ, f32* maxZ) {
    f32 x = view->mAttach.mPosition.x;
    f32 range = gParticleViewRange;
    f32 z = view->mAttach.mPosition.z;
    f32 lowX = x - range;
    f32 highX = x + range;
    f32 lowZ = z - range;
    f32 highZ = z + range;
    *minX = lowX;
    *maxX = highX;
    *minZ = lowZ;
    *maxZ = highZ;
    int cellX0 = worldToCell(lowX);
    int cellX1 = worldToCell(highX);
    int cellZ0 = worldToCell(lowZ);
    int cellZ1 = worldToCell(highZ);
    cellX0 = cellClamp(cellX0);
    cellZ0 = cellClamp(cellZ0);
    cellX1 = cellClamp(cellX1);
    cellZ1 = cellClamp(cellZ1);
    *x0 = cellX0;
    *x1 = cellX1;
    *z0 = cellZ0;
    *z1 = cellZ1;
}

// the terrain's height under (x, z); false where the probe hits nothing
static inline bool probeTerrainHeight(cWorld* world, f32 x, f32 z, f32* height) {
    sVec2 position;
    cProbeHit probe;
    position.x = x;
    position.y = z;
    worldProbeTerrainAt(world, &position.x, &probe);
    *height = probe.mPosition.y;
    return *height > -1.0f;
}

static inline bool terrainHeightAt(cWorld* world, f32 x, f32 z, f32* height) {
    return probeTerrainHeight(world, x, z, height);
}

// makes the particles around the view (gParticleViewRange each way, 16 grids): two of any patch, one when the view
// is more than that range above the terrain under it
extern "C" void worldMakeParticlesAroundView(cWorld* world, const cViewer* __restrict view) {
    f32 range;
    f32 x = view->mAttach.mPosition.x;
    f32 z = view->mAttach.mPosition.z;
    range = gParticleViewRange;
    int x0;
    int x1;
    int z0;
    int z1;
    f32 minX;
    f32 maxX;
    f32 minZ;
    f32 maxZ;
    worldGetParticleRect(world, const_cast<cViewer*>(view), &x0, &x1, &z0, &z1, &minX, &maxX, &minZ, &maxZ);   // read only; it takes cViewer*
    u32 cells = 2;
    f32 height;
    if (terrainHeightAt(world, x, z, &height) && view->mAttach.mPosition.y - height > range) {
        cells = 1;
    }
    worldMakeParticlesInRect(world, 16, cells, minX, maxX, minZ, maxZ);
}

// draws the terrain particles (when they are on) of the cells within gParticleViewRange of the view, making them
// first unless kind is set: the particle grid of each chunk in view whose box is in front of the view plane writes its
// visible records into the locked cache for the bucket set (particleCellApplyPair)
extern "C" void worldDrawTerrainParticles(cWorld* world, int, int kind) {
    if (!gTerrainParticlesEnabled) {
        return;
    }
    cViewer* view = gCurrentView;
    int x0;
    int x1;
    int z0;
    int z1;
    f32 minX;
    f32 maxX;
    f32 minZ;
    f32 maxZ;
    worldGetParticleRect(world, const_cast<cViewer*>(view), &x0, &x1, &z0, &z1, &minX, &maxX, &minZ, &maxZ);   // read only; it takes cViewer*
    if (!kind) {
        worldMakeParticlesAroundView(world, view);
    }
    particleDrawBegin();
    gBucketSetInUse = 1;
    sBucketSet* set = new (&gDrawBucketSet) sBucketSet((u32)particleCellApplyPair, 0);
    if (set) {
        sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
        u8* buffer = cache->mParticleRecords;
        if (cache) {
            for (int z = z0; z <= z1; z++) {
                cWorldCell* cell = cellAt(world, x0, z);
                for (int x = x0; x <= x1; cell++, x++) {
                    cWorldChunk* chunk = cellChunkInView(cell);
                    cTerrainParticleGrid* grid;
                    if (chunk && (grid = chunk->mpExtra)) {
                        f32 cornerX = cellToWorld(x);
                        f32 cornerZ = cellToWorld(z);
                        cache->mCellBoxMin[0] = cornerX;
                        cache->mCellBoxMin[1] = chunk->mHeights.mMin;
                        cache->mCellBoxMin[2] = cornerZ;
                        cache->mCellBoxMax[0] = 64.0f + cache->mCellBoxMin[0];
                        cache->mCellBoxMax[1] = chunk->mHeights.mMax;
                        cache->mCellBoxMax[2] = 64.0f + cache->mCellBoxMin[2];
                        bool inFront = psBoxPlaneDistance(&gParticleViewPlane, cache->mCellBoxMin, cache->mCellBoxMax) > 0.0f;
                        if (inFront) {
                            buffer = particleGridWriteVisibleRecords(grid, chunk, set, buffer, kind);
                        }
                    }
                }
            }
        }
        delete set;
    }
    particleDrawEnd();
}

// the terrain sprite of a material's texture request (the loaded one, else a new one, both with flag 3): the
// request's bits 10-13 of both flag words cleared; the textures of its first two layers get anisotropy 2
extern "C" sSprite* terrainSpriteFromRequest(const sSpriteTextureRequest* source) {
    sTexture* second;
    sSpriteTextureRequest request = *source;
    request.mFlagsA &= ~0x3C00ULL;
    request.mFlagsB &= ~0x3C00ULL;
    sSprite* sprite = spriteFindByTextureRequest(&request, 3);
    if (!sprite) {
        void* made = spriteFreelistTake(0x4C);
        if (made) {
            made = spriteInitFromTextureRequest(made, &request, 3);
        }
        sprite = (sSprite*)made;
    }
    if (sprite) {
        sTexture* first = (sTexture*)sprite->mLayers[0].mpTexture;
        second = (sTexture*)sprite->mLayers[1].mpTexture;
        if (first) {
            textureSetMaxAnisotropy(first, 2);
        }
        if (second) {
            textureSetMaxAnisotropy(second, 2);
        }
    }
    return sprite;
}

// adds a material read from the level file (its texture request, bits 6-8 of both flag words set to 5) to the
// world's materials: its sprite's index, the existing entry when there is one; -1 when the table is full
extern "C" int worldAddMaterial(cWorld* world, const u8* record) {
    sSpriteTextureRequest request = *(const sSpriteTextureRequest*)record;
    request.mFlagsA = (request.mFlagsA & ~0x1C0ULL) | 0x160;
    request.mFlagsB = (request.mFlagsB & ~0x1C0ULL) | 0x160;
    u16 index = spriteToIndex(terrainSpriteFromRequest(&request));
    u16 count = world->mMaterialCount;
    for (u32 i = 0; i < count; i++) {
        if (index == world->mpMaterials[i]) {
            return i;
        }
    }
    if (count >= world->mMaxMaterials) {
        return -1;
    }
    int slot = count;
    world->mpMaterials[slot] = index;
    world->mMaterialCount++;
    return slot;
}

extern "C" void worldReadMaterials(cWorld* world, int, cChunkHeader*) {
    world->mpMaterials = (u16*)heapAlloc(world->mMaxMaterials * 2, 1, 10);
    for (u32 i = 0; i < world->mNumMaterials; i++) {
        u8 record[0x30];
        gameFileReadSwap2DoublewordsAt20(world->mFile, record, 0x30);
        worldAddMaterial(world, record);
    }
}

// the water's set-up (cRenderParams): its height and the inverse of its depth above the lowest level, the swell,
// the surface and reflection values, the four reflection flags (also into the render flags: sky dome 1, terrain 2, other
// objects 0x8000, effects 4), the shoreline and whether the water is drawn
extern "C" void worldSetWaterParams(cWorld* world, f32 height, f32 swellPeriod, f32 swellAmplitude, f32 opacity, f32 uvScale,
                            f32 bumpHeight, f32 fresnelBias, f32 fresnelScale, f32 lodBias, f32 terrainScaler,
                            f32 objectScaler, f32 unitScaler, f32 effectScaler, f32 distortionUVScale, f32 subDistortionScale,
                            f32 shorelineDepthScale, f32 shorelineOpacity, f32 oscillationScale, f32 oscillationSpeed,
                            f32 uScaler, f32 uScrollSpeed, f32 viewDistanceScaler, f32 minOscillationSize, f32 slideUpLand,
                            int skyDomeVisible, int terrainVisible, int otherObjectVisible, int effectsVisible,
                            u32 shorelinePasses, cTexture* shorelineTexture, int waterEnabled) {
    world->mWaterHeight = height;
    world->mInvWaterDepth = 1.0f / (world->mWaterHeight - world->mSeabedHeight);
    world->mSwellPeriod = swellPeriod;
    world->mSwellAmplitude = swellAmplitude;
    world->mWaterOpacity = opacity;
    world->mWaterUVScale = uvScale;
    world->mWaterBumpHeight = bumpHeight;
    world->mFresnelBias = fresnelBias;
    world->mFresnelScale = fresnelScale;
    world->mReflectionLodBias = lodBias;
    world->mReflectionScale[0] = terrainScaler;
    world->mReflectionScale[1] = objectScaler;
    world->mReflectionScale[2] = unitScaler;
    world->mReflectionScale[3] = effectScaler;
    world->mReflectionVisible[0] = skyDomeVisible;
    world->mReflectionVisible[1] = terrainVisible;
    world->mReflectionVisible[2] = otherObjectVisible;
    world->mReflectionVisible[3] = effectsVisible;
    world->mDistortionUVScale = distortionUVScale;
    world->mSubDistortionScale = subDistortionScale;
    u32 flags = 0;
    if (world->mReflectionVisible[0] == 1) {
        flags |= 1;
    }
    if (world->mReflectionVisible[1] == 1) {
        flags |= 2;
    }
    if (world->mReflectionVisible[2] == 1) {
        flags |= 0x8000;
    }
    if (world->mReflectionVisible[3] == 1) {
        flags |= 4;
    }
    gRenderFlags = flags;
    world->mShorelinePasses = shorelinePasses;
    world->mShorelineDepthScale = shorelineDepthScale;
    world->mShorelineOpacity = shorelineOpacity;
    world->mShoreOscillationScale = oscillationScale;
    world->mShoreOscillationSpeed = oscillationSpeed;
    world->mShorelineTexture = (u32)shorelineTexture;
    world->mShoreUScaler = uScaler;
    world->mShoreUScrollSpeed = uScrollSpeed;
    world->mShoreViewDistanceScaler = viewDistanceScaler;
    world->mShoreMinOscillationSize = minOscillationSize;
    world->mShoreSlideUpLand = slideUpLand;
    world->mWaterRender = waterEnabled;
}

extern "C" void worldUpdateWaterLevelAndShore(cWorld* world, void* view) {
    if (view) {
        world->mSwellPhase += world->mSwellPeriod;
        f32 sine = mathSine(world->mSwellPhase);
        world->mWaterLevel = world->mSwellAmplitude * sine + world->mWaterHeight;
        shoreAdvanceAngleAndPhase(&gShoreGrids, world->mShoreOscillationSpeed, world->mShoreUScrollSpeed);
    }
    heightFieldUpdateAndInvalidateTextures(view, world->mWaterBumpHeight, world->mWaterUVScale);
}

// draws the shore: a shore tile on each loaded chunk of the view's cells (back to front) whose lowest height
// is below the water level, then the shoreline passes
extern "C" void worldDrawShore(cWorld* world, int pass) {
    cViewer* view = gCurrentView;
    int x0 = worldToCell(view->mFrustum.mMin.v[0]);
    int x1 = worldToCell(view->mFrustum.mMax.v[0]);
    int z0 = worldToCell(view->mFrustum.mMin.v[2]);
    int z1 = worldToCell(view->mFrustum.mMax.v[2]);
    x0 = cellClamp(x0);
    z0 = cellClamp(z0);
    x1 = cellClamp(x1);
    z1 = cellClamp(z1);
    shoreBeginDraw((void*)pass, (sTexture*)world->mSphericalSkyMap, world->mWaterOpacity, world->mWaterUVScale, world->mFresnelBias,
                   world->mFresnelScale, world->mDistortionUVScale, world->mSubDistortionScale);
    sVector4 position;
    position.y = world->mWaterLevel;
    position.z = cellToWorld(z1);
    position.w = 0.0f;
    for (int z = z1; z >= z0; z--) {
        position.x = cellToWorld(x1);
        cWorldCell* cell = cellAt(world, x1, z);
        for (int x = x1; x >= x0; cell--, x--) {
            cWorldChunk* chunk = (cWorldChunk*)cellData(cell);
            if (chunk && chunk->mHeights.mMin < position.y) {
                shoreDrawTile(&position);
            }
            position.x -= 64.0f;
        }
        position.z -= 64.0f;
    }
    gxResetToDirectTev();
    shoreSetGxState(&gShoreGrids, (sTexture*)world->mShorelineTexture, world->mShoreViewDistanceScaler, 0);
    shoreDrawSurf(&gShoreGrids, world->mWaterLevel, world->mShorelineOpacity, world->mShorelineDepthScale, world->mShoreOscillationScale,
                world->mShoreOscillationSpeed, world->mShoreUScaler, 0, world->mShoreUScrollSpeed, world->mShorelinePasses, world->mShoreMinOscillationSize,
                world->mShoreSlideUpLand);
    shoreRestoreGxState(&gShoreGrids);
}

// The sprite of a texture request: the loaded one, else a new one.
extern "C" void* spriteFindOrCreateFromTextureRequest(sSpriteTextureRequest* request) {
    void* sprite = spriteFindByTextureRequest(request, 0);
    if (!sprite) {
        sprite = spriteFreelistTake(0x4C);
        if (sprite) {
            sprite = spriteInitFromTextureRequest(sprite, request, 0);
        }
    }
    return sprite;
}

extern "C" void worldReadTextureRequestSprites(cWorld* world, int, cChunkHeader*, void* buffer, u32 count) {
    u16* numbers = (u16*)buffer;
    for (u32 i = 0; i < count; i++) {
        sSpriteTextureRequest request;
        gameFileReadSwap2DoublewordsAt20(world->mFile, (u8*)&request, 0x30);
        strncpy(request.mName2, request.mName, 16);
        void* sprite = spriteFindOrCreateFromTextureRequest(&request);
        *numbers = spriteToIndex(sprite);
        numbers++;
    }
}

extern "C" void renderParamsDrawFrameOverlay(u32 level, u8 capture) {
    videoDrawFrameOverlay(level, capture);
}

extern "C" void quadtreeDrawDebug() {
}
