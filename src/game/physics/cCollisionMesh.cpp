// The probe's surface and the collision mesh's tile grid.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimChannel.h"
#include "game/sLight.h"
#include "game/skinning_calls.h"
#include "game/msl_math_calls.h"
#include "game/net/libc.h"
#include "game/sprite_calls.h"
#include "game/texture_layer_calls.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cRenderTarget.h"
#include "game/cFrustum.h"
#include "game/cTextureRenderTarget.h"
#include "game/cTextureCopy.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/tree_walks.h"
#include "game/cPolynode.h"
#include "game/cSkydome.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cJoint.h"
#include "game/cCollisionMesh.h"
#include "game/sDrawFlags.h"
#include "game/cAnimatedModel.h"
#include "game/sPointLight.h"
#include "game/sVector4.h"
#include "game/cCompoundFileLoader.h"
#include "game/gx_fifo.h"
#include "game/sLockedCache.h"
#include "game/sprite_unit_calls.h"
#include "revolution/OS.h"
#include "game/net/sVec2.h"
#include "game/sQuatInterp.h"
#include "game/cBucketSortQueue.h"
#include "game/sHeapArena.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sKeyTrack.h"
#include "game/cAnimJoint.h"
#include "game/cModelInstance.h"

u8 gLevelHasWorld = 1;

u8 gLimitWorldTiles = 1;                            // set: the world's tiles must fit in 0x4B000 bytes (cSceneRenderer clears it)

#include "game/sU8ColorInit.h"

#include "game/gamefile_calls.h"

#include "game/cWorld.h"

#include "game/cProbeHit.h"
#include "game/cGameFile.h"

// The surface material of what the probe stood on: the terrain object and an entity keep it in different places.
struct sProbeSurface {
  u8 pad_00[0x29];
  u8 mSurface;
};

struct sProbeTerrain {
  u8 pad_00[4];
  sProbeSurface* mpSurface;
};

struct sProbeEntity {
  u8 pad_00[0x10];
  sProbeSurface* mpSurface;
};

s8 cProbeHit::getSurface() const {
    if (mFlags & 4) {
        sProbeSurface* surface;
        if (mColour[3] < 0x80) {
            sProbeTerrain* terrain = (sProbeTerrain*)mpObject;
            surface = terrain ? terrain->mpSurface : 0;
        } else {
            sProbeEntity* entity = (sProbeEntity*)mpObject;
            surface = entity ? entity->mpSurface : 0;
        }
        if (surface) {
            return (s8)surface->mSurface;
        }
    }
    return -1;
}

// ---- a grid of tiles with 16 x 16 samples each ----

cCollisionMesh::cCollisionMesh() {
    mActive = 0;
    mpTiles = 0;
    mpSamples = 0;
    mSampleTileCount = 0;
    memset(&pad_04, 0, 0x38);
}

cCollisionMesh::~cCollisionMesh() {
    mActive = 0;
    mpTiles = 0;
    mpSamples = 0;
}

// reads the chunk's header and, when the budget allows, its tiles and samples
bool cCollisionMesh::load(int file) {
    readGameFile(file, &pad_04, 0x38);
    if (*(u32*)&pad_04 != 0x66) {
        return false;
    }
    mSampleTileCount = mLength / ((mFormat & 0xFF) << 8);
    u32 end = mBase + mLength;
    if (gLimitWorldTiles && end > 0x4B000) {
        seekGameFileBy(file, end);
        end = 0;
        mActive = 0;
    } else {
        heapAlignTop(0x40, gCurrentMemoryFrame, 10);
        mpTiles = (u16*)heapAlloc(mBase, gCurrentMemoryFrame, 10);
        readGameFile(file, mpTiles, mBase);
        heapAlignTop(0x40, gCurrentMemoryFrame, 10);
        mpSamples = heapAlloc(mLength, gCurrentMemoryFrame, 10);
        readGameFile(file, mpSamples, mLength);
        mActive = 1;
    }
    if (gLimitWorldTiles && end < 0x4B000 && 0x4B000 - end != 0) {
        heapAlloc(0x4B000 - end, gCurrentMemoryFrame, 10);
    }
    gridGetEnd(this);
    return mActive;
}

void cCollisionMesh::release() {}

extern "C" u32 gridGetEnd(cCollisionMesh* grid) {
    if (grid->mActive) {
        return grid->mBase + grid->mLength;
    }
    return 0;
}

static inline u32 minCoord(u32 value, u32 width) {
    u32 last = (u16)(width - 1);
    if (value < last) {
        last = value;
    }
    return last;
}

extern "C" u16 gridGetSample(cCollisionMesh* __restrict grid, u32 x, u32 y) {
    u32 px = minCoord(x, grid->mWidth);
    u32 py = minCoord(y, grid->mWidth);
    u32 cell = ((px >> 4) & 0xFFF) + grid->mTilesPerRow * ((py >> 4) & 0xFFF);
    u32 index = grid->mpTiles[cell] << 8;
    index += (u16)(((py & 15) << 4) + (px & 15));
    if (grid->mFormat != 1) {
        return ((u16*)grid->mpSamples)[index];
    }
    u8* samples = (u8*)grid->mpSamples;
    f32 value = (f32)(u8)samples[index];
    value *= grid->getScale();
    value = value + grid->getOffset();
    return (u16)value;
}

// reads a tile's samples; a tile whose cell map entry has bit 0 clear is filled with the world's fill value
extern "C" void gridReadTileSamples(cCollisionMesh* grid, u8* cell, u16* out) {
    const u16* map;
    u8 x;
    u8 y;
    cWorld* world;
    world = (cWorld*)gWorldInstance;
    y = cell[1];
    x = cell[0];
    u32 mapX = (u32)x >> 2;
    u32 mapY = (u32)y >> 2;
    map = (const u16*)world->mpCmap;
    bool unmapped = !map ? false : !(map[((s16)mapX + (s16)mapY * 64) * 2] & 1);
    if (unmapped) {
        f32 height = world->mSeabedHeight;
        u16 level = (u16)height;
        u16 value = (level & 0xFFF) << 4;
        for (u32 i = 0; i < 16; i++) {
            out[i] = value;
        }
    } else {
        u16* sample = out;
        u32 sampleY;
        u32 baseX = (x << 2) - x;
        u32 baseY = (y << 2) - y;
        for (u32 row = 0; row < 4; row++) {
            sampleY = baseY + row;
            for (u32 column = 0; column < 4; column++) {
                *sample++ = gridGetSample(grid, (u16)(baseX + column), (u16)sampleY);
            }
        }
    }
}

void* cCollisionMesh::operator new(unsigned long size) {
    return heapAlloc(size, 1, 10);
}

void cCollisionMesh::operator delete(void* grid) {
    heapReleaseNoop(grid, 0x48, 1, 10);
}
