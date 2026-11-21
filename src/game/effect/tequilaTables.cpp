// The table of sine and cosine the effect engine copies into its block, the engine's fog and clip set-up, and a zero vector.
#include "game/sVector4.h"
#include "game/msl_math_calls.h"
#include "game/cViewer.h"
#include "game/cWorld.h"
#include "game/cMatrix4x4.h"
#include "game/drawState.h"
#include "game/scalar_ops.h"
#include "game/tequilaMatrix.h"
#include "game/cRenderTarget.h"

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long size);
}

struct sSinCos {
    f32 mSin;
    f32 mCos;
};

sSinCos gSinCosTable[512];              // a full circle in 511 steps (512 entries)
u8 gTequilaSinCosTableCopied;                        // 1 while the engine holds the table

extern f32 gTequilaFogStart;                // the effects' fog start and end (tequilaDrawState sets them)
extern f32 gTequilaFogEnd;
extern cViewer* gCurrentView;      // the current view

// The part of the engine's locked-cache block the fog and clip set-up writes
struct sTequilaViewSetup {
  u8 pad_0000[0x1C00];
  f32 mFogScale;                 // 1 / (start - end)
  f32 mOne;
  f32 mZero;
  f32 mFogOffset;                // -start / (start - end)
  f32 mFogStart;
  f32 mFogEnd;
  f32 mFogInverseRange;          // 1 / (end - start)
  u8 pad_1C1C[4];
  f32 mViewPlane[4];            // the view's plane vector
  u8 pad_1C30[0x1CA0 - 0x1C30];
  s32 mStripNext;
  s32 mVerticesWritten;
  s32 mVertexCount;
  u8 pad_1CAC[0x1CC8 - 0x1CAC];
  cFrustum mFrustum;
  f32 mClipRange[3];             // gClipRange's near, far, 1 / (near - far)
};

extern "C" {

void tequilaFillSinCosTable() {
    u32 i;
    sSinCos* entry = gSinCosTable;
    for (i = 0; i < 512; i++, entry++) {
        f32 angle = 6.2831855f * (f32)i / 511.0f;
        entry->mSin = (f32)sin(angle);
        entry->mCos = (f32)cos(angle);
    }
}

void tequilaCopySinCosTable(void* block) {
    memcpy((u8*)block + 0xC00, gSinCosTable, sizeof(gSinCosTable));
    tequilaSetQuantisationRegisters();
    gTequilaSinCosTableCopied = 1;
}

void tequilaClearSinCosCopyFlag() {
    gTequilaSinCosTableCopied = 0;
}

// the fog terms from the effects' fog range, the view's frustum (its far plane at most the fog end), the clip range
void tequilaSetUpFogAndClip(sTequilaViewSetup* block) {
    f32 one = 1.0f;
    f32 width;
    f32 start = gTequilaFogStart;
    f32 end = gTequilaFogEnd;
    width = end - start;
    f32 scale = one / (start - end);
    block->mFogStart = start;
    block->mFogEnd = end;
    block->mFogOffset = -start * scale;
    block->mFogInverseRange = one / width;
    block->mFogScale = scale;
    block->mOne = one;
    block->mZero = 0.0f;
    cViewer* view = gCurrentView;
    block->mViewPlane[0] = view->mDepthPlane[0];
    block->mViewPlane[1] = view->mDepthPlane[1];
    block->mViewPlane[2] = view->mDepthPlane[2];
    block->mViewPlane[3] = view->mDepthPlane[3];
    f32 range[2];
    range[0] = view->mNearClip;
    range[1] = minByDifference(view->mFarClip, gTequilaFogEnd);
    f32 water = gWorldInstance->mWaterLevel;
    frustumBuildFromCamera(&block->mFrustum, (const cMatrix4x4*)&view->mAttach, range, view->mFovTangent, view->mbMirroredAtWater,
                           water);
    block->mClipRange[0] = gClipRange.x;
    block->mClipRange[1] = gClipRange.y;
    block->mClipRange[2] = gClipRange.z;
    block->mStripNext = 0;
    block->mVerticesWritten = 0;
    block->mVertexCount = 0x10;
}

}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
