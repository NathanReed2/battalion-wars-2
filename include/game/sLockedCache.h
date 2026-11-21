// The locked cache window (OS_CACHE_BASE, revolution/OS/OSCache.h): loadLockedCache copies the
// renderer's matrices into it, and the drawable lists (cPoolListRegistry) read the view frustum and the view number from it.
#ifndef GAME_SLOCKEDCACHE_H
#define GAME_SLOCKEDCACHE_H

#include "game/cFrustum.h"
#include "game/kuju_ps.h"
#include "game/sMeshVertices.h"

// One matrix row (4 floats), copied as two float pairs.
struct sMatRow {
    f32 v[4];
    sMatRow& operator=(const sMatRow& other) {
        psCopyVec4(this, &other);
        return *this;
    }
};

// 17 rows copied member by member
struct sMatRows17 {
    sMatRow a[8];
    sMatRow b[6];
    sMatRow c[3];
};

// One matrix row copied with the other pair order
struct sMatRowLo {
    f32 v[4];
    sMatRowLo& operator=(const sMatRowLo& other) {
        psCopyVec4HiFirst(this, &other);
        return *this;
    }
};

// Four rows copied with the other pair order
struct sMatRows4 {
    sMatRowLo r[4];
};

// A bone's matrix in the locked cache: the 3x4 rows are read by the
// vertex's bone number; the rest is not read there.
struct sBoneMatrix {
  f32 m[3][4];
  f32 mNormal[3][4];          // loaded as the normal (and texture) matrix
};

// A vertex as the particle draw calls write it to the GX FIFO: position, colour, texture coordinate (0x18 bytes)
struct sTequilaStripVertex {
  f32 mPosition[3];
  u32 mColour;                 // the alpha is the last byte
  f32 mUv[2];
};

// The view block of the cache
struct sCacheViewBlock {
  sMatRows4 matrices;
  u32 mViewNumber;                 // the number of the view being drawn (getView)
  f32 mZoomInverse;
  f32 mOne;
  u8 pad_4C[4];
  sMatRow m190;
};

// Layout of the locked cache after loadLockedCache.
struct sLockedCache {
  sMatRows17 m000;        // the view frustum: 17 rows, as cFrustum (8 corners, 6 planes, min, max, one more)
  f32 m110[12];
  f32 m140[12];           // 3x4 matrix, rotation part scaled; also read as the view block (lockedCacheLoadViewState)
  sMatRows4 m170;         // the view's cAttachPoint (its rows and position); its last word is also read as the number of the view being drawn
  u32 m1B0;
  u8 pad_1B4[0x44];
  f32 m1F8[12];           // 3x4 matrix: the patch draw writes m140 moved by the chunk origin here for position matrix 0
  f32 m228[12];           // 3x4 uniform scale matrix
  u8 pad_258[0x18];
  u8 mJointQuery[0x10];   // the query the model draw hands to the joint walk
  sVertexFormat mFormats[10];     // copies kVertexFormats (10 formats, 12 bytes each)
  u8 pad_2F8[0x368 - 0x2F8];
  sBoneMatrix mBones[1];  // indexed by the vertex's bone number; the remaining bones are in pad_3C8
    // scratch values
  u8 pad_3C8[0x790 - 0x3C8];
  u8 mParticleRecords[0x400];  // the start of the particle grids' visible records (particleGridWriteVisibleRecords)
  f32 mCellBoxMin[4];         // a cell's box (x, z of its corner; y the chunk's lowest height), tested against the view plane
  f32 mCellBoxMax[4];         // 64 further in x and z; y the chunk's highest height
  u8 pad_BB0[0x1B68 - 0xBB0];
  u32 mClearedBonesHigh;              // cleared together
  u32 mClearedBonesLow;
  u8 pad_1B70[0x1C10 - 0x1B70];
    // the depth fade of the sprites and the two vertices the strip keeps for its restart
  f32 mFadeStartDepth;       // a sprite deeper than this fades out
  f32 mFarDepth;             // deeper than this it is not drawn
  f32 mDepthFadeRate;        // its alpha is multiplied by this times the distance to mFarDepth
  u8 mAlphaByte;             // the faded alpha, stored as a u8
  u8 pad_1C1D[3];
  f32 mViewPlane[4];         // x, y, z dotted with a sprite's position plus [3] is its depth
  u8 pad_1C30[0x10];
  f32 mSpriteAxes[3][4];    // a sprite's rotation
  sTequilaStripVertex mStrip[2];     // the last two vertices written, alternately (mStripNext)
  u32 mStripNext;            // 0 or 1
  u32 mVerticesWritten;              // cleared after every draw call
  u32 mVertexCount;          // the vertex count of the draw call
  u8 mColour[4];            // a sprite particle's colour being built
  u8 mParentColour[4];      // the parent's colour range at the particle's time
  u8 pad_1CB4[4];
  f32 mPoint[4];             // x, y, z of an instance and its scale
  u8 pad_1CC8[0x110];
  f32 mFadeEnd;
  u8 pad_1DDC[4];
  f32 mFadeRate;

    // the number of the view being drawn is also the shift count of the per-view model flags (cAnimatedModel::mFlags)
    int getView() const { return *(const int*)&m170.r[1]; }
    const cFrustum* getFrustum() const { return (const cFrustum*)&m000; }
};

#endif
