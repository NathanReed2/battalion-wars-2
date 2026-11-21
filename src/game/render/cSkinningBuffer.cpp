// The skinning buffer: a ring of memory the skinned vertices of animated meshes are written to. A mesh part takes a piece
// (skinMesh), the vertices are transformed by their bones' matrices from the locked cache into it, and the GPU's draw-sync
// token says when the piece is free again (cSkinningBuffer).
#include "game/cSkinningBuffer.h"
#include "game/sMeshVertices.h"
#include "game/sLockedCache.h"
#include "game/sFreelistSlot.h"
#include "game/skinning_calls.h"
#include "game/cGameFile.h"
#include "game/sprite_calls.h"
#include "game/net/net_calls.h"
#include "game/net/libc.h"
#include "revolution/OS.h"
#include "game/cTextureCopy.h"
#include "game/fxString.h"

// ---- the unit's statics ----

cSkinningBuffer gSkinningBuffer;
cFreelist* cSkinningAllocation::sPool;
u32 gSkinningBufferUnused;                                       // not read or written
void* gSkinnedVertices;                                 // the piece the open mesh part writes to

// ---- cSkinningAllocation ----

void* cSkinningAllocation::operator new(u32) {
    return freelistTake(sPool, 0);
}

void cSkinningAllocation::operator delete(void* allocation) {
    freelistRelease(sPool, allocation);
}

void cSkinningAllocation::createPool(u32 count) {
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, sizeof(cSkinningAllocation), count, gCurrentMemoryFrame, "Skinning Allocations", 10);
    }
    sPool = pool;
}

void cSkinningAllocation::destroyPool() {
    if (sPool) {
        freelistDestroy(sPool, 1);
        sPool = 0;
    }
}

// ---- cSkinningBuffer ----

cSkinningBuffer::cSkinningBuffer()
    : mpMemory(0), mSize(0), mWritePos(0), mReadPos(0), mpOpen(0) {
    mAllocations.mpHead = 0;
}

cSkinningBuffer::~cSkinningBuffer() {
    shutdown();
}

void cSkinningBuffer::init(void* memory, u32 size, u32 count) {
    mpMemory = (u8*)memory;
    mSize = size;
    memset(memory, 0, size);
    cSkinningAllocation::createPool(count);
    mWritePos = 0;
    mReadPos = 0;
}

void cSkinningBuffer::create(u32 size, u32 count) {
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    init(heapAlloc(size, gCurrentMemoryFrame, 4), size, count);
}

void cSkinningBuffer::shutdown() {
    waitAll();
    mpMemory = 0;
    mSize = 0;
    mWritePos = 0;
    mReadPos = 0;
    mAllocations.clear();
    cSkinningAllocation::destroyPool();
    mpOpen = 0;
}

// the room between the write position and the read position, all of it when they are equal
u32 cSkinningBuffer::freeBytes() {
    if (mReadPos == mWritePos) {
        return mSize;
    }
    return (mReadPos - mWritePos) % mSize;
}

// The GPU writes the token when it has run the command stream up to the matching GXSetDrawSync.
static inline void sendToken() {
    GXSetDrawSync(gDrawSyncToken);
    gDrawSyncToken = (gDrawSyncToken + 1) % 0xE000;
}

void* cSkinningBuffer::allocate(u32 bytes) {
    u32 length = bytes + 31;
    length &= ~31;
    if (length > mSize) {
        return 0;
    }
    reclaim(-1);
    if (freeBytes() < length) {
        reclaim(length);
    }
    mpOpen = 0;
    while (!mpOpen) {
        mpOpen = new cSkinningAllocation;
        if (!mpOpen) {
            singlyLinkedListCount(&mAllocations, 0);   // counts the pieces in use; the result is not used
            reclaim(-1);
        }
    }
    u32 start = mWritePos;
    if (start + length > mSize) {
        GXInvalidateVtxCache();
        length += mSize - mWritePos;
        if (freeBytes() < length) {
            reclaim(length);
        }
        start = 0;
    }
    mpOpen->mSize = length;
    mpOpen->mStart = start;
    mpOpen->mEnd = start + length;
    mpOpen->mpData = mpMemory + start;
    return mpOpen->mpData;
}

void cSkinningBuffer::finish(void*) {
    mpOpen->mToken = gDrawSyncToken;
    sendToken();
    singlyLinkedListAppend(&mAllocations, mpOpen, 0);
    mWritePos = mpOpen->mEnd;
    mpOpen = 0;
}

void cSkinningBuffer::release(cSkinningAllocation* allocation) {
    mReadPos = allocation->mEnd;
    singlyLinkedListUnlink(&mAllocations, allocation, 0);
    delete allocation;
}

int cSkinningBuffer::reclaim(int needed) {
    u16 token;
    cSkinningAllocation* allocation = mAllocations.mpHead;
    int freed = freeBytes();
    while (allocation) {
        if (needed < 0) {
            if (gxHasDrawSyncPassed(allocation->mToken)) {
                release(allocation);
                allocation = mAllocations.mpHead;
            } else {
                allocation = 0;
            }
        } else {
            token = allocation->mToken;
            if (token == gDrawSyncToken) {
                sendToken();
            }
            while (!gxHasDrawSyncPassed(token)) {
            }
            freed += allocation->mToken;   // sic: the token, not the size
            release(allocation);
            if (freed >= needed) {
                allocation = 0;
            } else {
                allocation = mAllocations.mpHead;
            }
        }
    }
    return freeBytes();
}

void cSkinningBuffer::waitAll() {
    u16 token;
    cSkinningAllocation* allocation = mAllocations.mpHead;
    while (allocation) {
        token = allocation->mToken;
        if (token == gDrawSyncToken) {
            sendToken();
        }
        while (!gxHasDrawSyncPassed(token)) {
        }
        release(allocation);
        allocation = mAllocations.mpHead;
    }
}

// ---- skinning ----

// the buffer of the renderer's set-up (size, pieces)
void skinningInit(u32 size, u32 count) {
    gSkinningBuffer.create(size, count);
    gSkinnedVertices = 0;
}

// A source vertex: position and normal as s16, the two bones with the first one's share of 0x4000
struct sSkinSourceVertex {
  s16 mPosition[3];
  s16 mNormal[3];
  u16 mBoneA;
  u16 mBoneB;
  u16 mWeight;
  u8 pad_12[2];
};

// The skinned vertex: position as floats, normal as s16
struct sSkinnedVertex {
  f32 mPosition[3];
  s16 mNormal[3];
  u8 pad_12[2];
};

// A source vertex with a tangent frame: three s16 vectors after the position
struct sSkinSourceVertex32 {
  s16 mPosition[3];
  s16 mNormal[3];
  s16 mTangent[3];
  s16 mBinormal[3];
  u16 mBoneA;
  u16 mBoneB;
  u16 mWeight;
  u8 pad_1E[2];
};

struct sSkinnedVertex32 {
  f32 mPosition[3];
  s16 mNormal[3];
  s16 mTangent[3];
  s16 mBinormal[3];
  u8 pad_1E[2];
};

static inline sLockedCache* lockedCache() {
    return (sLockedCache*)OS_CACHE_BASE;
}

void skinDominantBone(sSkinnedVertex* output, sSkinSourceVertex* source, u32 count);
void skinBlended(sSkinnedVertex* output, sSkinSourceVertex* source, u32 count);
void skinBlendedTangentFrame(sSkinnedVertex32* output, const sSkinSourceVertex32* source, u32 count);

// skins the part's vertices into a piece of the buffer: the blended ones, then the one-bone ones
void skinMesh(sMeshVertices* mesh) {
    const sVertexFormat& format = kVertexFormats[mesh->mFormat];
    u8* piece = (u8*)gSkinningBuffer.allocate((format.mPositionBytes + format.mExtraBytes) * (mesh->mBlendedCount + mesh->mRigidCount));
    u8* source = mesh->mpSource;
    mesh->mpArrays[mesh->mFormat] = piece;
    gSkinnedVertices = piece;
    if (mesh->mFormat == 1) {
        sSkinnedVertex* vertices = (sSkinnedVertex*)piece;
        sSkinSourceVertex* sources = (sSkinSourceVertex*)source;
        if (mesh->mBlendedCount > 0) {
            skinBlended(vertices, sources, mesh->mBlendedCount);
        }
        if (mesh->mRigidCount > 0) {
            sources += mesh->mBlendedCount;
            vertices += mesh->mBlendedCount;
            skinDominantBone(vertices, sources, mesh->mRigidCount);
        }
    } else if (mesh->mFormat == 2) {
        if (mesh->mBlendedCount > 0) {
            skinBlendedTangentFrame((sSkinnedVertex32*)piece, (sSkinSourceVertex32*)source, mesh->mBlendedCount);
        }
    }
}

void skinMeshDone() {
    gSkinningBuffer.finish(gSkinnedVertices);
    gSkinnedVertices = 0;
}

// every vertex follows the bone with the larger share
void skinDominantBone(sSkinnedVertex* output, sSkinSourceVertex* source, u32 count) {
    sSkinnedVertex* out = output;
    for (u32 i = 0; i < count; i++) {
        u16 weight = source->mWeight;
        u16 boneA = source->mBoneA;
        u16 bone = source->mBoneB;
        if (weight > 0x2000) {
            bone = boneA;
        }
        const sBoneMatrix& m = lockedCache()->mBones[bone];
        f32 x = source->mPosition[0];
        f32 y = source->mPosition[1];
        f32 z = source->mPosition[2];
        f32 px = x * m.m[0][0] + y * m.m[0][1] + z * m.m[0][2] + m.m[0][3];
        f32 py = x * m.m[1][0] + y * m.m[1][1] + z * m.m[1][2] + m.m[1][3];
        f32 pz = x * m.m[2][0] + y * m.m[2][1] + z * m.m[2][2] + m.m[2][3];
        f32 nx = source->mNormal[0];
        f32 ny = source->mNormal[1];
        f32 nz = source->mNormal[2];
        f32 qx = nx * m.m[0][0] + ny * m.m[0][1] + nz * m.m[0][2];
        f32 qy = nx * m.m[1][0] + ny * m.m[1][1] + nz * m.m[1][2];
        f32 qz = nx * m.m[2][0] + ny * m.m[2][1] + nz * m.m[2][2];
        out->mPosition[0] = px;
        out->mPosition[1] = py;
        out->mPosition[2] = pz;
        out->mNormal[0] = (s16)qx;
        out->mNormal[1] = (s16)qy;
        out->mNormal[2] = (s16)qz;
        source++;
        out++;
    }
    DCFlushRange(output, count * sizeof(sSkinnedVertex));
}

// every vertex follows the blend of its two bones' matrices
void skinBlended(sSkinnedVertex* output, sSkinSourceVertex* source, u32 count) {
    sSkinnedVertex* out = output;
    for (u32 i = 0; i < count; i++) {
        f32 x = source->mPosition[0];
        f32 y = source->mPosition[1];
        f32 z = source->mPosition[2];
        const sBoneMatrix& a = lockedCache()->mBones[source->mBoneA];
        const sBoneMatrix& b = lockedCache()->mBones[source->mBoneB];
        f32 weight = 0.000061035156f * (f32)source->mWeight;
        f32 rest = 1.0f - weight;
        f32 row0[4];
        f32 row1[4];
        f32 row2[4];
        row0[0] = a.m[0][0] * weight + b.m[0][0] * rest;
        row0[1] = a.m[0][1] * weight + b.m[0][1] * rest;
        row0[2] = a.m[0][2] * weight + b.m[0][2] * rest;
        row0[3] = a.m[0][3] * weight + b.m[0][3] * rest;
        row1[0] = a.m[1][0] * weight + b.m[1][0] * rest;
        row1[1] = a.m[1][1] * weight + b.m[1][1] * rest;
        row1[2] = a.m[1][2] * weight + b.m[1][2] * rest;
        row1[3] = a.m[1][3] * weight + b.m[1][3] * rest;
        row2[0] = a.m[2][0] * weight + b.m[2][0] * rest;
        row2[1] = a.m[2][1] * weight + b.m[2][1] * rest;
        row2[2] = a.m[2][2] * weight + b.m[2][2] * rest;
        row2[3] = a.m[2][3] * weight + b.m[2][3] * rest;
        f32 px = x * row0[0] + y * row0[1] + z * row0[2] + row0[3];
        f32 py = x * row1[0] + y * row1[1] + z * row1[2] + row1[3];
        f32 pz = x * row2[0] + y * row2[1] + z * row2[2] + row2[3];
        f32 nx = source->mNormal[0];
        f32 ny = source->mNormal[1];
        f32 nz = source->mNormal[2];
        f32 qx = nx * row0[0] + ny * row0[1] + nz * row0[2];
        f32 qy = nx * row1[0] + ny * row1[1] + nz * row1[2];
        f32 qz = nx * row2[0] + ny * row2[1] + nz * row2[2];
        out->mPosition[0] = px;
        out->mPosition[1] = py;
        out->mPosition[2] = pz;
        out->mNormal[0] = (s16)qx;
        out->mNormal[1] = (s16)qy;
        out->mNormal[2] = (s16)qz;
        source++;
        out++;
    }
    DCFlushRange(output, count * sizeof(sSkinnedVertex));
}

// Each sum halved in place (`v /= 2.0f`)
// skinBlended for the vertices with a tangent frame; the three s16 vectors are halved (/ 2.0f: the compiler multiplies by 0.5)
void skinBlendedTangentFrame(sSkinnedVertex32* output, const sSkinSourceVertex32* source, u32 count) {
    sSkinnedVertex32* out = output;
    for (u32 i = 0; i < count; i++) {
        f32 x = source->mPosition[0];
        f32 y = source->mPosition[1];
        f32 z = source->mPosition[2];
        const sBoneMatrix& a = lockedCache()->mBones[source->mBoneA];
        const sBoneMatrix& b = lockedCache()->mBones[source->mBoneB];
        f32 weight = 0.000061035156f * (f32)source->mWeight;
        f32 rest = 1.0f - weight;
        f32 row0[4];
        f32 row1[4];
        f32 row2[4];
        row0[0] = a.m[0][0] * weight + b.m[0][0] * rest;
        row0[1] = a.m[0][1] * weight + b.m[0][1] * rest;
        row0[2] = a.m[0][2] * weight + b.m[0][2] * rest;
        row0[3] = a.m[0][3] * weight + b.m[0][3] * rest;
        row1[0] = a.m[1][0] * weight + b.m[1][0] * rest;
        row1[1] = a.m[1][1] * weight + b.m[1][1] * rest;
        row1[2] = a.m[1][2] * weight + b.m[1][2] * rest;
        row1[3] = a.m[1][3] * weight + b.m[1][3] * rest;
        row2[0] = a.m[2][0] * weight + b.m[2][0] * rest;
        row2[1] = a.m[2][1] * weight + b.m[2][1] * rest;
        row2[2] = a.m[2][2] * weight + b.m[2][2] * rest;
        row2[3] = a.m[2][3] * weight + b.m[2][3] * rest;
        f32 px = x * row0[0] + y * row0[1] + z * row0[2] + row0[3];
        f32 py = x * row1[0] + y * row1[1] + z * row1[2] + row1[3];
        f32 pz = x * row2[0] + y * row2[1] + z * row2[2] + row2[3];
        out->mPosition[0] = px;
        out->mPosition[1] = py;
        out->mPosition[2] = pz;
        f32 nx = source->mNormal[0];
        f32 ny = source->mNormal[1];
        f32 nz = source->mNormal[2];
        f32 qx = nx * row0[0] + ny * row0[1] + nz * row0[2];
        qx /= 2.0f;
        f32 qy = nx * row1[0] + ny * row1[1] + nz * row1[2];
        qy /= 2.0f;
        f32 qz = nx * row2[0] + ny * row2[1] + nz * row2[2];
        qz /= 2.0f;
        out->mNormal[0] = (s16)qx;
        out->mNormal[1] = (s16)qy;
        out->mNormal[2] = (s16)qz;
        f32 tx = source->mTangent[0];
        f32 ty = source->mTangent[1];
        f32 tz = source->mTangent[2];
        f32 ux = tx * row0[0] + ty * row0[1] + tz * row0[2];
        ux /= 2.0f;
        f32 uy = tx * row1[0] + ty * row1[1] + tz * row1[2];
        uy /= 2.0f;
        f32 uz = tx * row2[0] + ty * row2[1] + tz * row2[2];
        uz /= 2.0f;
        out->mTangent[0] = (s16)ux;
        out->mTangent[1] = (s16)uy;
        out->mTangent[2] = (s16)uz;
        f32 bx = source->mBinormal[0];
        f32 by = source->mBinormal[1];
        f32 bz = source->mBinormal[2];
        f32 vx = bx * row0[0] + by * row0[1] + bz * row0[2];
        vx /= 2.0f;
        f32 vy = bx * row1[0] + by * row1[1] + bz * row1[2];
        vy /= 2.0f;
        f32 vz = bx * row2[0] + by * row2[1] + bz * row2[2];
        vz /= 2.0f;
        out->mBinormal[0] = (s16)vx;
        out->mBinormal[1] = (s16)vy;
        out->mBinormal[2] = (s16)vz;
        source++;
        out++;
    }
    DCFlushRange(output, count * sizeof(sSkinnedVertex32));
}
