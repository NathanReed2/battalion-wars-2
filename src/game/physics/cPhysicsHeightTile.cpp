// The height tile base and the height grid pool
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sPhysicsHeightTileBlockSize;                               // size of the block operator delete gives back
const f32 kHeightGridCellSize = 16.0f;
const f32 kHeightSampleSpacing = 5.3333335f;
const f32 kHeightSampleSpacingPair[2] = {5.3333335f, 0.0f};

#include "game/physics/physVecHelpers.h"

extern "C" void heightGridPoolInit(sHeightTilePool* self, cPhysicsStepper*, u8 flag) {
    self->mBuildCount = 0;
    self->mbDebugDraw = flag;
}

extern "C" int heightGridPoolEnsureCells(sHeightTilePool* pool, const f32* box, cWorld* world, u32 stamp) {
    const f32& cellSize = kHeightGridCellSize;
    f32 scale = 1.0f / cellSize;
    int z1, z0, x1, x0;
    int ok = 1;
    x0 = (s16)(f32)floor(box[0] * scale);
    x1 = (s16)(f32)floor(box[1] * scale);
    z0 = (s16)(f32)floor(box[4] * scale);
    z1 = (s16)(f32)floor(box[5] * scale);
    if (!heightGridPoolFindForCell(pool, x0, z0, world, stamp)) {
        ok = 0;
    }
    if (x0 != x1) {
        if (!heightGridPoolFindForCell(pool, x1, z0, world, stamp)) {
            ok = 0;
        }
    }
    if (z0 != z1) {
        if (!heightGridPoolFindForCell(pool, x0, z1, world, stamp)) {
            ok = 0;
        }
    }
    if (x0 != x1 && z0 != z1) {
        if (!heightGridPoolFindForCell(pool, x1, z1, world, stamp)) {
            ok = 0;
        }
    }
    return ok;
}

extern "C" int heightGridPoolFindForMatrix(sHeightTilePool* pool, u32 stamp, const f32* matrix, const f32* box) {
    int freeSlot = -1;
    int oldest = -1;
    u32 oldestStamp = 0;
    int anyFree = 0;
    for (int i = 0; i < 40; i++) {
        if (pool->mItems[i]->mbInUse) {
            if (matrix == pool->mItems[i]->mpMatrix) {
                pool->mItems[i]->mStamp = stamp;
                return 1;
            }
            if (oldest == -1 || pool->mItems[i]->mStamp < oldestStamp) {
                oldestStamp = pool->mItems[i]->mStamp;
                oldest = i;
            }
        } else {
            anyFree = 1;
            freeSlot = i;
        }
    }
    if (anyFree) {
        pool->mBuildCount++;
    }
    if (freeSlot < 0) {
        freeSlot = oldest;
    }
    cAgeiaHeightTile** slot = &pool->mItems[freeSlot];
    (*slot)->buildFlatForBox(matrix, box);
    if ((*slot)->mbValid) {
        heightGridSetMatrix(*slot, matrix, stamp);
        return 1;
    }
    return 0;
}

extern "C" int heightGridPoolFindForCell(sHeightTilePool* pool, int x, int z, cWorld* world, u32 stamp) {
    int freeSlot = -1;
    int oldest = -1;
    u32 oldestStamp = 0;
    int anyFree = 0;
    for (int i = 0; i < 40; i++) {
        if (pool->mItems[i]->mbInUse && x == pool->mItems[i]->mCellX && z == pool->mItems[i]->mCellZ) {
            pool->mItems[i]->mStamp = stamp;
            return 1;
        }
        if (!pool->mItems[i]->mbInUse) {
            anyFree = 1;
            freeSlot = i;
        } else if (oldest == -1 || pool->mItems[i]->mStamp < oldestStamp) {
            oldest = i;
            oldestStamp = pool->mItems[i]->mStamp;
        }
    }
    if (anyFree) {
        pool->mBuildCount++;
    }
    if (freeSlot < 0) {
        freeSlot = oldest;
    }
    f32 corner[2];
    const f32& cellSize = kHeightGridCellSize;
    corner[0] = x * cellSize;
    corner[1] = z * cellSize;
    cAgeiaHeightTile** slot = &pool->mItems[freeSlot];
    (*slot)->buildFromWorld(world, corner);
    if ((*slot)->mbValid) {
        heightGridSetCell(*slot, x, z, stamp);
        return 1;
    }
    return 0;
}

extern "C" void heightGridPoolDraw(sHeightTilePool* self) {
    if (self->mbDebugDraw) {
        for (int i = 0; i < 40; i++) {
            if (self->mItems[i]->mbInUse) {
                heightGridDrawLines(self->mItems[i], gProbeColour, 1);
            }
        }
    }
}

// constructor of cPhysicsHeightTile
cPhysicsHeightTile::cPhysicsHeightTile()
    : mOwner(0), mbInUse(0), mCellX(0), mCellZ(0), mStamp(0), mbValid(0), mpMatrix(0) {
    memset(mfHeights, 0, 0x40);
    memset(mMaterials, 0, 0x40);
    mOrigin.x = 0.0f;
    mOrigin.y = 0.0f;
}

// destructor
cPhysicsHeightTile::~cPhysicsHeightTile() {
}

// class operator delete of cPhysicsHeightTile: gives a block of the size in sPhysicsHeightTileBlockSize back
void cPhysicsHeightTile::operator delete(void* block) {
    heapReleaseNoop(block, sPhysicsHeightTileBlockSize, 1, 10);
}

// the ground height plus 0.01 in one local
extern "C" void heightGridZeroLowHeights(cPhysicsHeightTile* self) {
    f32 limit = gWorldInstance ? gWorldInstance->mSeabedHeight : 34.0f;
    limit += 0.01f;
    for (int i = 0; i < 16; i++) {
        if (self->mfHeights[i] <= limit) {
            self->mfHeights[i] = 0.0f;
        }
    }
}

extern "C" void heightGridSetCell(cPhysicsHeightTile* self, int a, int b, int c) {
    self->mpMatrix = 0;
    self->mbInUse = 1;
    self->mCellX = a;
    self->mCellZ = b;
    self->mStamp = c;
}

extern "C" void heightGridSetMatrix(cPhysicsHeightTile* self, const f32* matrix, u32 stamp) {
    self->mCellX = -1000;
    self->mCellZ = -1000;
    self->mbInUse = 1;
    self->mpMatrix = matrix;
    self->mStamp = stamp;
}

static inline const sU8Color& heightColour(cPhysicsHeightTile* item, int row, int column) {
    return heightGridGetMaterial(item, row, column) == 3 ? kColourByteRed : *(const sU8Color*)gProbeColour;
}

extern "C" void heightGridDrawLines(cPhysicsHeightTile* item, const u8*, int) {   // colour and flag: not read
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            sVector4 from;
            sVector4 to;
            sU8Color fromColour;
            sU8Color toColour;
            from.x = kHeightSampleSpacingPair[0] * (f32)i + item->mOrigin.x;
            from.z = kHeightSampleSpacingPair[0] * (f32)j + item->mOrigin.y;
            from.y = heightGridGetHeight(item, i, j);
            fromColour = heightColour(item, i, j);
            if (i + 1 < 4) {
                to.x = kHeightSampleSpacingPair[0] * (f32)(i + 1) + item->mOrigin.x;
                to.z = kHeightSampleSpacingPair[0] * (f32)j + item->mOrigin.y;
                to.y = heightGridGetHeight(item, i + 1, j);
                toColour = heightColour(item, i + 1, j);
                draw3dLineTwoColours(&from, &to, &fromColour, &toColour, &gIdentityMatrix);
            }
            if (j + 1 < 4) {
                to.x = kHeightSampleSpacingPair[0] * (f32)i + item->mOrigin.x;
                to.z = kHeightSampleSpacingPair[0] * (f32)(j + 1) + item->mOrigin.y;
                to.y = heightGridGetHeight(item, i, j + 1);
                toColour = heightColour(item, i, j + 1);
                draw3dLineTwoColours(&from, &to, &fromColour, &toColour, &gIdentityMatrix);
            }
        }
    }
}

extern "C" int heightGridSampleWorld(cPhysicsHeightTile* self, cWorld* world, f32* position) {
    self->mOrigin.x = position[0];
    self->mOrigin.y = position[1];
    sVec2 corner = self->mOrigin;
    int count = world->sampleHeights(&corner.x, self->mfHeights, (int*)self->mMaterials);
    heightGridZeroLowHeights(self);
    return count;
}

extern "C" f32 heightGridGetHeight(cPhysicsHeightTile* self, int row, int column) {
    return self->mfHeights[row * 4 + column];
}

extern "C" int heightGridGetMaterial(cPhysicsHeightTile* self, int row, int column) {
    return ((int*)self->mMaterials)[row * 4 + column];
}
