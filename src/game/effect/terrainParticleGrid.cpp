// The terrain particle grids.
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/terrainParticleGrid.h"

u32 sTerrainParticleChunkFreelist[2];

extern "C" cTerrainParticleGrid* particleGridInit(cTerrainParticleGrid* self) {
    self->mX = -50000.0f;
    self->mY = -50000.0f;
    for (int i = 0; i < 16; i++) {
        self->mCells[0][i] = 0;
    }
    return self;
}

extern "C" cTerrainParticleGrid* particleGridDestroy(cTerrainParticleGrid* self, int flag) {
    if (self) {
        for (u32 y = 0; y < 4; y++) {
            for (u32 x = 0; x < 4; x++) {
                particleGridReleaseCell(self, x, y);
            }
        }
        if (flag > 0) {
            particleGridDelete(self);
        }
    }
    return self;
}

extern "C" void vec2Set(f32* v, f32 x, f32 y) {
    v[0] = x;
    v[1] = y;
}

extern "C" void particleGridReleaseCell(cTerrainParticleGrid* self, u32 x, u32 y) {
    if (self->mCells[y][x]) {
        particleCellDestroy(self->mCells[y][x], 1);
        self->mCells[y][x] = 0;
    }
}

// a new cell, constructed when the allocation succeeds
static inline sParticleCell* particleCellNew() {
    sParticleCell* cell = (sParticleCell*)particleCellAlloc(0x1958);
    if (cell) {
        cell = particleCellInit(cell);
    }
    return cell;
}

extern "C" void particleGridMakeCell(cTerrainParticleGrid* self, u32 x, u32 y) {
    sParticleCell** slot = &self->mCells[y][x];
    if (!*slot) {
        sParticleCell* cell = particleCellNew();
        if (cell) {
            f32 position[2];
            f32 offsetX = (f32)(x * 16);
            f32 offsetY = (f32)(y * 16);
            position[0] = self->mX + offsetX;
            position[1] = self->mY + offsetY;
            particleCellPopulate(cell, position);
        }
        *slot = cell;
    }
}

// the cell's two kind bits at i * 2
extern "C" u8* particleGridWriteVisibleRecords(cTerrainParticleGrid* grid, cWorldChunk* chunk, void* a, u8* buffer, int kind) {
    u32 i = 0;
    u32 visible = chunk->mKinds;
    for (u32 y = 0; y < 4; y++) {
        for (u32 x = 0; x < 4; x++, i++) {
            sParticleCell* cell = grid->mCells[y][x];
            if (!cell) {
                continue;
            }
            if (kind && !cell->mWet) {
                continue;
            }
            if (((visible >> (i * 2)) & 3) == 0) {
                continue;
            }
            if (!cell->mActive) {
                continue;
            }
            // the plane's distance to the corner of the cell's box that lies furthest along its normal
            bool inFront = psBoxPlaneDistFar(&gParticleViewPlane, &cell->mBoundsMin) > 0.0f;
            if (inFront) {
                buffer = particleCellWriteRecords(cell, a, buffer, kind);
            }
        }
    }
    return buffer;
}

extern "C" void particleGridDeactivateMatchingCells(cTerrainParticleGrid* self, void* filter) {
    for (u32 y = 0; y < 4; y++) {
        for (u32 x = 0; x < 4; x++) {
            sParticleCell* cell = self->mCells[y][x];
            if (cell && cell->mActive) {
                if (!filter || particleCellHasGenerator(cell, filter)) {
                    particleCellDeactivate(cell);
                }
            }
        }
    }
}

extern "C" void particleGridDeactivateCallback(void* item, void* filter) {
    particleGridDeactivateMatchingCells((cTerrainParticleGrid*)item, filter);
}

// runs on every grid with the filter
extern "C" void particleGridDeactivateAll(void* filter) {
    freelistForEach((void*)sTerrainParticleChunkFreelist[0], (cFreelistVisitor)particleGridDeactivateCallback, (int)filter);
}

extern "C" void particleGridCreateFreelist(u32 count) {
    sFreelistSlot* found = findFreeSlot();
    void* list = found;
    if (found) {
        list = freelistCreate(found, 0x48, count, 1, "TerrainParticleChunks", 4);
    }
    sTerrainParticleChunkFreelist[0] = (u32)list;
}

extern "C" void particleGridDestroyFreelist() {
    if (sTerrainParticleChunkFreelist[0]) {
        freelistDestroy((void*)sTerrainParticleChunkFreelist[0], 1);
        sTerrainParticleChunkFreelist[0] = 0;
    }
}

extern "C" int particleGridGetFreelistCount() {
    if (sTerrainParticleChunkFreelist[0]) {
        return ((int*)sTerrainParticleChunkFreelist[0])[10];
    }
    return 0;
}

extern "C" void* particleGridNew(u32) {
    return freelistTake((void*)sTerrainParticleChunkFreelist[0], 0);
}

extern "C" void particleGridDelete(void* object) {
    freelistRelease((cFreelist*)sTerrainParticleChunkFreelist[0], object);
}

