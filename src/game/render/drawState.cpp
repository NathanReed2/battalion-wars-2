// The scene renderer's frame and draw state: the queue of calls that wait for a frame, the GX state cache, the lights,
// the 2D layer and the viewport state.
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
#include "game/sU8ColorInit.h"
#include "game/gamefile_calls.h"
#include "game/cWorld.h"
#include "game/cProbeHit.h"
#include "game/drawState.h"
#include "game/cAnimationStretchBlend.h"
#include "game/cBezierDecal.h"
#include "game/cFlatDecal.h"
#include "game/video.h"
#include "game/net/cBackgroundThread.h"
#include "game/sSprite.h"
#include "game/cSkinningBuffer.h"
#include "game/cShoreGrids.h"
#include "game/textureLayer.h"

extern sU8ColorInit gAmbientColour;                   // the ambient and material colour of the draw state
extern sU8ColorInit gMaterialColour;
extern cViewer* gCurrentView;                  // the current view
extern sVector4 gAxisZ;
extern const sVec2 kVec2Zero;
extern cLog* gActiveLog;                  // active log

u8 gAlphaTestMode = 5;                                // alpha test mode last set; 5: none yet
volatile int gFogMode = -1;    // volatile: spriteBind and spriteBindWithTevColour3 read it again after the calls
u8 gJointViewPlaneTest = 1;
u8 gAlphaLevel = 0xFF;
u8 gColourUpdateEnabled = 1;
u8 gAlphaUpdateCached = 1;

struct sQueuedCall* gQueuedCalls;
u32 gQueuedCallHead;
u32 gQueuedCallTail;
u32 gQueuedCallUnused;                                   // not referenced
s32 gVtxDescCachedPos;
s32 gVtxDescCachedClr0;
s32 gVtxDescCachedNrm;
s32 gVtxDescCachedTex0;
s32 gVtxDescCachedTex1;
s32 gVtxDescCachedPnMtxIdx;
u8 gAlphaCompareReference;
u32 gFrameCounter;

// ---- the queue of calls that wait for a frame (2048 entries of 16 bytes) ----

struct sQueuedCall {
  void (*mpFunction)(void*, void*);
  void* mpArgument;                     // zero: the entry is empty
  void* mpData;
  u32 mFrame;
};

extern sQueuedCall* gQueuedCalls;
extern u32 gQueuedCallHead;                            // next free entry
extern u32 gQueuedCallTail;                            // next entry to run

extern "C" int queuedCallsInit() {
    gQueuedCallHead = 0;
    gQueuedCallTail = 0;
    gQueuedCalls = (sQueuedCall*)heapAlloc(0x2000, gCurrentMemoryFrame, 4);
    return 1;
}

extern "C" void queuedCallsRunAll() {
    while (gQueuedCallTail != gQueuedCallHead) {
        sQueuedCall* call = &gQueuedCalls[gQueuedCallTail];
        if (call->mpArgument) {
            call->mpFunction(call->mpArgument, call->mpData);
        }
        gQueuedCallTail = (gQueuedCallTail + 1) & 0x7FF;
    }
}

extern "C" int queuedCallsPush(void (*function)(void*, void*), void* argument, void* data, u32 frame) {
    u32 head = gQueuedCallHead;
    if (((head + 1) & 0x7FF) != gQueuedCallTail) {
        gQueuedCalls[head].mpArgument = argument;
        gQueuedCalls[gQueuedCallHead].mpFunction = function;
        gQueuedCalls[gQueuedCallHead].mpData = data;
        gQueuedCalls[gQueuedCallHead].mFrame = frame;
        gQueuedCallHead = (gQueuedCallHead + 1) & 0x7FF;
        return 1;
    }
    return 0;
}

extern "C" void queuedCallsRunForFrame(u32 frame) {
    u32 index = gQueuedCallTail;
    while (index != gQueuedCallHead) {
        sQueuedCall* call = &gQueuedCalls[index];
        if (call->mpArgument && call->mFrame == frame) {
            call->mpFunction(call->mpArgument, call->mpData);
            call->mpArgument = 0;
        }
        index++;
        index &= 0x7FF;
    }
    while (gQueuedCallTail != gQueuedCallHead && gQueuedCalls[gQueuedCallTail].mpArgument == 0) {
        gQueuedCallTail = (gQueuedCallTail + 1) & 0x7FF;
    }
}

extern "C" void queuedCallsRunMatching(void (*function)(void*, void*), void* data) {
    u32 index = gQueuedCallTail;
    while (index != gQueuedCallHead) {
        sQueuedCall* call = &gQueuedCalls[index];
        if (call->mpArgument && call->mpFunction == function && call->mpData == data) {
            call->mpFunction(call->mpArgument, call->mpData);
            call->mpArgument = 0;
        }
        index++;
        index &= 0x7FF;
    }
    while (gQueuedCallTail != gQueuedCallHead && gQueuedCalls[gQueuedCallTail].mpArgument == 0) {
        gQueuedCallTail = (gQueuedCallTail + 1) & 0x7FF;
    }
}

extern "C" f32 draw2dDepthToZ(u16 value) {
    return 16384.0f - (f32)value;
}

// ---- the draw state of the renderer ----

extern u8 gColourUpdateEnabled;
extern u8 gAlphaUpdateCached;
extern u32 gFrameCounter;
extern u32 gLastFrameNumber;
extern GXColor kColourByteGrey;

extern "C" {
void profilerBeginDraw(int a);
}

extern const GXColor kFrameClearColour = {0, 0, 0, 0};     // the colour the frame buffer is cleared to
// a second zero colour no function reads
extern const GXColor kFrameClearColourSpare;
__declspec(export) const GXColor kFrameClearColourSpare = {0, 0, 0, 0};
extern sTexture* gDefaultTexture;

extern "C" void rendererInitGXState(int skinningSize) {
    Mtx identity;
    PSMTXIdentity(identity);
    GXLoadTexMtxImm(identity, 0x1E, GX_MTX_3x4);
    GXLoadTexMtxImm(identity, 0x21, GX_MTX_3x4);
    gFrameCounter = 0;
    gLastFrameNumber = 0;
    gxSetDepthTest(1, 3, 1);
    GXSetCopyClear(kFrameClearColour, 0xFFFFFF);
    GXClearVtxDesc();
    if (gGraphicsState.mCull != 2) {
        gGraphicsState.mCull = 2;
        GXSetCullMode(GX_CULL_BACK);
    }
    gxSetAlphaCompareMode(1, 0);
    lightsInitUnattenuated();
    gxResetToDefaultDrawState();
    gDefaultTexture = new sTexture;
    textureSetUpCheckerboard(gDefaultTexture, 0, 0xC0, -0x40);
    skinningInit(skinningSize, 0x200);
    GXSetColorUpdate(gColourUpdateEnabled);
    GXSetAlphaUpdate(gAlphaUpdateCached);
    textureCreateAlphaDistFadeRamp();
    textureCreateAlphaDistChop();
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX0, GX_POS_XYZ, GX_S16, 0xC);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX1, GX_POS_XYZ, GX_S16, 0xC);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_NRM, GX_POS_XY, GX_S8, 6);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_TEX0, GX_POS_XYZ, GX_S16, 0xB);
}

extern "C" void drawStateSetDebugMode(int) {}

extern "C" void frameBegin() {
    profilerBeginDraw(0);
    bezierDecalsUpdateFades();
    decalUpdateFades();
    drawQueueReset();
    gxSetCurrentThread();
}

extern "C" void frameDrawFinish() {}

extern "C" void frameEnd() {
    GXSetColorUpdate(gColourUpdateEnabled);
    GXSetAlphaUpdate(gAlphaUpdateCached);
    gxSetDepthTest(1, 3, 1);
    gxSetColorUpdateCached(1);
    frameRunQueuedCallsAndAdvance();
}

extern "C" int frameRunQueuedCallsAndAdvance() {
    profilerEndFrame();
    videoEndFrame();
    queuedCallsRunForFrame(gFrameCounter);
    u32 frame = gFrameCounter;
    gFrameCounter = frame + 1;
    gLastFrameNumber = frame + 1;
    return 1;
}

extern "C" void tevSetUpSingleStage() {
    if (gGraphicsState.mNumChans != 1) {
        gGraphicsState.mNumChans = 1;
        GXSetNumChans(1);
    }
    if (gGraphicsState.mNumTexGens != 1) {
        gGraphicsState.mNumTexGens = 1;
        GXSetNumTexGens(1);
    }
    if (gGraphicsState.mNumTevStages != 1) {
        gGraphicsState.mNumTevStages = 1;
        GXSetNumTevStages(1);
    }
    if (gGraphicsState.mNumIndStages != 0) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    if (gGraphicsState.mStage[0].mTevOrder != 0x80000) {
        gGraphicsState.mStage[0].mTevOrder = 0x80000;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    }
    if (gGraphicsState.mTexCoordGen[0] != 0x1F47841) {
        gGraphicsState.mTexCoordGen[0] = 0x1F47841;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    }
    if (gGraphicsState.mStage[1].mTevOrder != 0x1FEFFFF) {
        gGraphicsState.mStage[1].mTevOrder = 0x1FEFFFF;
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    }
}

extern "C" void gxSetAmbientColour(const GXColor* colour) {
    gAmbientColour.r = colour->r;
    gAmbientColour.g = colour->g;
    gAmbientColour.b = colour->b;
    gAmbientColour.a = colour->a;
    u32 word = *(u32*)&gAmbientColour;
    if (gGraphicsState.mChan[0].mAmbient != word || gGraphicsState.mChan[2].mAmbient != word) {
        gGraphicsState.mChan[0].mAmbient = word;
        gGraphicsState.mChan[2].mAmbient = word;
        GXSetChanAmbColor(GX_COLOR0A0, *(GXColor*)&word);
    }
}

extern "C" void gxResetMaterialColor() {
    gMaterialColour.r = kColourByteGrey.r;
    gMaterialColour.g = kColourByteGrey.g;
    gMaterialColour.b = kColourByteGrey.b;
    gMaterialColour.a = kColourByteGrey.a;
}

extern "C" void lightsInitUnattenuated() {
    for (u32 i = 0; i < 2; i++) {
        lightInitUnattenuated(&gSceneLights[i]);
    }
}

extern "C" void lightsMarkPositionDirty() {
    for (u32 i = 0; i < 2; i++) {
        lightMarkPositionDirty(&gSceneLights[i]);
    }
}

extern "C" void drawStateSetDepthUpdate(int update) {
    if (update != (u32)(gDrawFlags.mFlag7 != 0)) {
        gxSetDepthTest(gDrawFlags.mFlag6 != 0, gDrawFlags.mFunction, update);
    }
}

extern "C" void drawStateSetDepthTest(int enable) {
    if (enable != (u32)(gDrawFlags.mFlag6 != 0)) {
        gxSetDepthTest(enable, gDrawFlags.mFunction, gDrawFlags.mFlag7 != 0);
    }
}

extern "C" void gxSetDepthTest(int enable, int function, int update) {
    gDrawFlags.mFlag6 = enable;
    gDrawFlags.mFlag7 = update;
    gDrawFlags.mFunction = function;
    GXSetZMode(enable, (GXCompare)function, update);
}

// the blend mode, sent to GX only when it changed (the cache holds type | source << 2 | destination << 5 | logic << 8)
static inline void setBlendMode(int type, int source, int destination, int logicOp) {
    u16 key = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != key) {
        gGraphicsState.mBlendMode = key;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

// the fog goes on for 1 and 4 .. 7, off for the others
extern "C" void drawStateSetBlendMode(int mode) {
    switch (mode) {
    case 0:
    case 1:
    default:
        setBlendMode(1, 4, 5, 0);
        break;
    case 2:
        setBlendMode(1, 4, 1, 0);
        break;
    case 3:
        setBlendMode(1, 2, 4, 0);
        break;
    case 4:
        setBlendMode(2, 4, 5, 3);
        break;
    case 5:
        setBlendMode(1, 5, 4, 0);
        break;
    case 6:
        setBlendMode(1, 1, 4, 0);
        break;
    case 7:
        setBlendMode(1, 0, 1, 3);
        break;
    }
    switch (mode) {
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
        if (gFogMode != 1) {
            drawStateSetFogMode(1);
        }
        break;
    default:
        if (gFogMode != 0) {
            drawStateSetFogMode(0);
        }
        break;
    }
    spriteResetDrawState();
}

// ---- fog and alpha test ----

#include "game/sU8ColorAligned.h"
#include "game/scalar_ops.h"
#include "revolution/GX.h"
#include "revolution/MTX.h"
#include "revolution/OS.h"
extern sU8ColorAligned gCurrentFogColour;                // the fog colour
extern sVec2 gTexMatrixOffsets[2];                       // the offsets of the two fade matrices
extern f32 gTexMatrixScale;

// the far plane through a getter
static inline f32 viewFar(const cViewer& view) { return view.mGXFarClip; }

extern "C" void drawStateSetFogMode(int mode) {
    gFogMode = mode;
    if (mode == 1) {
        sU8ColorAligned color = gCurrentFogColour;
        cViewer* view = gCurrentView;
        GXSetFog(GX_FOG_PERSP_LIN, view->mFogStart, view->mFogEnd, view->mNearClip, viewFar(*view), *(GXColor*)&color);
    } else if (mode == 0) {
        sU8ColorAligned color = gCurrentFogColour;
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, *(GXColor*)&color);
    }
}

// the reference is a u8 (no clrlwi before GXSetAlphaCompare)
extern "C" void gxSetAlphaCompareMode(int mode, u8 reference) {
    *(u8*)&gAlphaTestMode = mode;                     // sprite_calls.h declares it bool; the modes are 0, 1 and 2
    gAlphaCompareReference = reference;
    if (mode == 1) {
        GXSetAlphaCompare(GX_GREATER, reference, GX_AOP_AND, GX_GREATER, reference);
    } else if (mode == 0) {
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    } else if (mode == 2) {
        GXSetAlphaCompare(GX_LESS, reference, GX_AOP_AND, GX_LESS, reference);
    }
}

extern "C" void gxSetTexMatrixOffset(const f32* a, f32 value) {
    gTexMatrixOffsets[0].x = a[0];
    gTexMatrixOffsets[0].y = a[1];
    gTexMatrixScale = value;
    gxLoadScaledTexMatrixPair();
}

extern "C" void gxSetTexMatrixOffsetPair(const f32* a, const f32* b, f32 value) {
    gTexMatrixOffsets[0].x = a[0];
    gTexMatrixOffsets[0].y = a[1];
    gTexMatrixOffsets[1].x = b[0];
    gTexMatrixOffsets[1].y = b[1];
    gTexMatrixScale = value;
    gxLoadScaledTexMatrixPair();
}

// a 3 x 4 matrix from four columns (rows x, y, z of each)
static inline void mtxFromColumns(f32 (*m)[4], const sVector4& c0, const sVector4& c1, const sVector4& c2, const sVector4& c3) {
    m[0][0] = c0.x;
    m[0][1] = c1.x;
    m[0][2] = c2.x;
    m[0][3] = c3.x;
    m[1][0] = c0.y;
    m[1][1] = c1.y;
    m[1][2] = c2.y;
    m[1][3] = c3.y;
    m[2][0] = c0.z;
    m[2][1] = c1.z;
    m[2][2] = c2.z;
    m[2][3] = c3.z;
}

// texture matrices 0x1E and 0x21; the second matrix takes the second offset pair of gTexMatrixOffsets
extern "C" void gxLoadScaledTexMatrixPair() {
    sVector4 columns[4];
    f32 matrix[3][4];
    sVector4 axisX = psScale4XyFirst(*(const sVector4*)gIdentityMatrix.m[0], gTexMatrixScale);
    sVector4 axisY = psScale4(*(const sVector4*)gIdentityMatrix.m[1], gTexMatrixScale);
    psCopyVec4(&columns[3], gIdentityMatrix.m[3]);
    psCopyVec4(&columns[0], &axisX);
    psCopyVec4(&columns[1], &axisY);
    columns[2].x = gTexMatrixOffsets[0].x;
    columns[2].y = gTexMatrixOffsets[0].y;
    columns[2].z = 1.0f;
    columns[2].w = 0.0f;
    mtxFromColumns(matrix, columns[0], columns[1], columns[2], columns[3]);
    GXLoadTexMtxImm(matrix, 0x1E, GX_MTX_3x4);
    columns[2].x = gTexMatrixOffsets[1].x;
    columns[2].y = gTexMatrixOffsets[1].y;
    mtxFromColumns(matrix, columns[0], columns[1], columns[2], columns[3]);
    GXLoadTexMtxImm(matrix, 0x21, GX_MTX_3x4);
}

// the two alpha ramp textures the renderer makes: 8 x 4 bytes each, the first a ramp rising along both axes, the second a hard step
// the light of the renderer as it is made: pointing along +z, grey, both flags of the state set
inline sLight::sLight() {
    mDirection[0] = gAxisZ.x;
    mDirection[1] = gAxisZ.y;
    mDirection[2] = gAxisZ.z;
    mDirection[3] = gAxisZ.w;
    mColour = kColourByteGrey;
    mLoadedColour = kColourByteGrey;
    mFlags = 3;
    mShininess = 128.0f;
}

sLight gSceneLights[2];
sU8ColorInit gAmbientColour(kColourByteGrey.r, kColourByteGrey.g, kColourByteGrey.b, kColourByteGrey.a);   // the ambient colour of the draw state
sU8ColorInit gMaterialColour(kColourByteGrey.r, kColourByteGrey.g, kColourByteGrey.b, kColourByteGrey.a);   // the material colour
sVec2 gTexMatrixOffsets[2] = {kVec2Zero};
f32 gTexMatrixScale;
sU8ColorAligned gCurrentFogColour(0, 0, 0, 0);
u8 gDrawPass;
u8 gDrawLevel;
sDrawFlags gDrawFlags;
sTexture* gDefaultTexture;

u8 gAlphaDistFadeRampTexels[32] __attribute__((aligned(32)));   // texel data: GX takes the address >> 5
u8 gAlphaDistChopTexels[32] __attribute__((aligned(32)));
sTexture* gAlphaDistFadeRampTexture;
sTexture* gAlphaDistChopTexture;

// an 8 x 4 ramp, (y / 3) * (x / 7) * 255
// y / 3 written in the inner loop
extern "C" void textureCreateAlphaDistFadeRamp() {
    u8* texel = gAlphaDistFadeRampTexels;
    for (f32 y = 0.0f; y < 4.0f; y += 1.0f) {
        for (f32 x = 0.0f; x < 8.0f; x += 1.0f) {
            *texel++ = (u8)(255.0f * ((y / 3.0f) * (x / 7.0f)));
        }
    }
    gAlphaDistFadeRampTexture = new sTexture;
    textureSetUp(gAlphaDistFadeRampTexture, "AlphaDistFadeRamp", 8, 4, 1, 1, gAlphaDistFadeRampTexels, 3, 0, 0);
}

extern "C" void textureCreateAlphaDistChop() {
    u8* texel = gAlphaDistChopTexels;
    for (u32 y = 0; y < 4; y++) {
        for (u32 x = 0; x < 8; x++) {
            *texel++ = x < 4 ? 255 : 0;     // opaque in the near half
        }
    }
    gAlphaDistChopTexture = new sTexture;
    textureSetUp(gAlphaDistChopTexture, "AlphaDistChop", 8, 4, 1, 1, gAlphaDistChopTexels, 3, 0, 0);
    textureSetFilters(gAlphaDistChopTexture, 0, 0);
}

extern "C" void gxResetToDefaultDrawState() {
    static sU8ColorInit sBlack(0, 0, 0, 255);
    static sVector4 sUnitRect(0.0f, 0.0f, 1.0f, 1.0f);
    drawStateSetDepthUpdate(1);
    drawStateSetDepthTest(1);
    if (gFogMode != -1) {
        drawStateSetFogMode(-1);
    }
    gJointViewPlaneTest = 1;
    if (*(u8*)&gAlphaTestMode != 0 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(0, 0);
    }
    gxResetMaterialColor();
    if (gAlphaLevel != 0xFF) {
        gAlphaLevel = 0xFF;
    }
    if (gGraphicsState.mCull != 2) {
        gGraphicsState.mCull = 2;
        GXSetCullMode(GX_CULL_BACK);
    }
    setBlendMode(0, 4, 5, 0);
    u32 colour = *(u32*)gProbeColour;
    if (gGraphicsState.mChan[0].mMaterial != colour || gGraphicsState.mChan[2].mMaterial != colour) {
        gGraphicsState.mChan[0].mMaterial = colour;
        gGraphicsState.mChan[2].mMaterial = colour;
        GXSetChanMatColor(GX_COLOR0A0, *(GXColor*)&colour);
    }
    spriteResetDrawState();
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_8_8);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_8_8);
}

extern "C" void draw2dBegin(int, int) {
    videoDrawStateStub();
}

// the filled rectangle between two corners given as shorts
extern "C" void draw2dFillRect(const s16* from, const s16* to, u16 layer, const u8* colour) {
    sVec2 corner0;
    sVec2 corner1;
    corner0.x = from[0];
    corner0.y = from[1];
    corner1.x = to[0];
    corner1.y = to[1];
    draw2dFillRectFloats(&corner0, &corner1, layer, colour);
}

// ---- the quad and triangle draws of the 2D layer ----

extern sTexture* gBoundTextures[8];                   // the texture bound to unit 0; its size scales the texture coordinates

// A vertex of the draws below, kept on the stack until the FIFO write: the position (w is never sent), the colour and,
// for the textured draws, the texture coordinates.
struct sFlatVertex {
  sVector4 mPos;                       // x, y, depth, 1.0
  sU8Color mColour;
};

struct sTexturedVertex : sFlatVertex {
  sVec2 mUV;
};

// The quads go out as corners 0, 3, 2, 1 (the triangle as 0, 2, 1): the reverse winding of the order they are built.
static inline void sendVertex(const sFlatVertex& v) {
    gGxFifo.f = v.mPos.x;
    gGxFifo.f = v.mPos.y;
    gGxFifo.f = v.mPos.z;
    gGxFifo.uc = v.mColour.r;
    gGxFifo.uc = v.mColour.g;
    gGxFifo.uc = v.mColour.b;
    gGxFifo.uc = v.mColour.a;
}

static inline void sendVertex(const sTexturedVertex& v) {
    sendVertex((const sFlatVertex&)v);
    gGxFifo.f = v.mUV.x;
    gGxFifo.f = v.mUV.y;
}

// The same vertex with its texture coordinate through GXTexCoord2f32 (draw2dTexturedBoxFloatsInState)
static inline void sendVertexTexCoord(const sTexturedVertex& v) {
    sendVertex((const sFlatVertex&)v);
    f32 y = v.mUV.y;
    GXTexCoord2f32(v.mUV.x, y);
}

// The state of the flat draws: colour only (no texture), one channel on the vertex colour (GX_SRC_VTX, lighting off), one TEV stage on it.
static inline void setUpFlatState() {
    if (gGraphicsState.mStage[0].mTevOrder != 0x8FFFF) {
        gGraphicsState.mStage[0].mTevOrder = 0x8FFFF;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }
    tevStageSetInputsForMode(0, 4);
    if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
        gGraphicsState.mChan[0].mCtrl = 0x8006;
        gGraphicsState.mChan[2].mCtrl = 0x8006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    if (gGraphicsState.mNumTexGens) {
        gGraphicsState.mNumTexGens = 0;
        GXSetNumTexGens(0);
    }
    if (gGraphicsState.mNumChans != 1) {
        gGraphicsState.mNumChans = 1;
        GXSetNumChans(1);
    }
    if (gGraphicsState.mNumTevStages != 1) {
        gGraphicsState.mNumTevStages = 1;
        GXSetNumTevStages(1);
    }
    if (gGraphicsState.mNumIndStages) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    spriteResetDrawState();
}

static inline void setUpFlatDraw() {
    gxSetVtxDescCached(1, 1, 0, 0, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    viewSet2D(gCurrentView, 1);
    setUpFlatState();
}

// x and y by reference: the loads then happen in this order, x first
static inline void setFlatVertex(sFlatVertex& v, const f32& x, const f32& y, f32 z, const u8* colour) {
    v.mPos.x = x;
    v.mPos.y = y;
    v.mPos.z = z;
    v.mPos.w = 1.0f;
    v.mColour.r = colour[0];
    v.mColour.g = colour[1];
    v.mColour.b = colour[2];
    v.mColour.a = colour[3];
}

static inline void setFlatVertex(sFlatVertex& v, const s16* pos, f32 z, const u8* colour) {
    v.mPos.x = pos[0];
    v.mPos.y = pos[1];
    v.mPos.z = z;
    v.mPos.w = 1.0f;
    v.mColour.r = colour[0];
    v.mColour.g = colour[1];
    v.mColour.b = colour[2];
    v.mColour.a = colour[3];
}

extern "C" void draw2dFillRectFloats(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const u8* colour) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sFlatVertex v[4];
    setFlatVertex(v[0], topLeft->x, topLeft->y, z, colour);
    setFlatVertex(v[1], topLeft->x, bottomRight->y, z, colour);
    setFlatVertex(v[2], bottomRight->x, bottomRight->y, z, colour);
    setFlatVertex(v[3], bottomRight->x, topLeft->y, z, colour);
    setUpFlatDraw();
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertex(v[0]);
    sendVertex(v[3]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

extern "C" void draw2dQuadFourColours(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const u8* colourA, const u8* colourB,
                            const u8* colourC, const u8* colourD, u16 depth) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sFlatVertex v[4];
    setFlatVertex(v[0], a->x, a->y, z, colourA);
    setFlatVertex(v[1], b->x, b->y, z, colourB);
    setFlatVertex(v[2], c->x, c->y, z, colourC);
    setFlatVertex(v[3], d->x, d->y, z, colourD);
    setUpFlatDraw();
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertex(v[0]);
    sendVertex(v[3]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

extern "C" void draw2dTriangleShorts(const s16* a, const s16* b, const s16* c, const u8* colourA, const u8* colourB, const u8* colourC,
                            u16 depth) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sFlatVertex v[3];
    setFlatVertex(v[0], a, z, colourA);
    setFlatVertex(v[1], b, z, colourB);
    setFlatVertex(v[2], c, z, colourC);
    setUpFlatDraw();
    GXBegin(GX_TRIANGLES, GX_VTXFMT6, 3);
    sendVertex(v[0]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

static inline void setTexturedVertex(sTexturedVertex& v, const sVec2* pos, f32 z, const sVec2* uv, f32 uScale, f32 vScale,
                                     const sU8Color* colour) {
    v.mPos.x = pos->x;
    v.mPos.y = pos->y;
    v.mPos.z = z;
    v.mPos.w = 1.0f;
    v.mColour.r = colour->r;
    v.mColour.g = colour->g;
    v.mColour.b = colour->b;
    v.mColour.a = colour->a;
    v.mUV.x = uv->x * uScale;
    v.mUV.y = uv->y * vScale;
}

static inline void setTexturedVertex(sTexturedVertex& v, const sVec2* pos, f32 z, const sVec2* uv, f32 uScale, f32 vScale,
                                     const u8* colour) {
    v.mPos.x = pos->x;
    v.mPos.y = pos->y;
    v.mPos.z = z;
    v.mPos.w = 1.0f;
    v.mColour.r = colour[0];
    v.mColour.g = colour[1];
    v.mColour.b = colour[2];
    v.mColour.a = colour[3];
    v.mUV.x = uv->x * uScale;
    v.mUV.y = uv->y * vScale;
}

// x, y and the texture coordinates by reference: the loads then happen in this order
static inline void setTexturedVertex(sTexturedVertex& v, const f32& x, const f32& y, f32 z, const f32& uvX, const f32& uvY, f32 uScale, f32 vScale,
                                     const sU8Color* colour) {
    v.mPos.x = x;
    v.mPos.y = y;
    v.mPos.z = z;
    v.mPos.w = 1.0f;
    v.mColour.r = colour->r;
    v.mColour.g = colour->g;
    v.mColour.b = colour->b;
    v.mColour.a = colour->a;
    v.mUV.x = uvX * uScale;
    v.mUV.y = uvY * vScale;
}

// The state of the textured draws: three vertex attributes, no culling; the colour is not set up here.
static inline void setUpTexturedDraw() {
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_POS_XYZ, GX_F32, 0);
    viewSet2D(gCurrentView, 1);
    if (gGraphicsState.mCull) {
        gGraphicsState.mCull = 0;
        GXSetCullMode(GX_CULL_NONE);
    }
}

static inline f32 reciprocal(u16 size) {
    return 1.0f / (f32)size;
}

extern "C" void draw2dTexturedQuad(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const sVec2* uvA, const sVec2* uvB,
                            const sVec2* uvC, const sVec2* uvD, u16 depth, const sU8Color* colour) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sTexture* texture = gBoundTextures[0];
    f32 uScale = texture ? reciprocal(texture->getWidth()) : 1.0f;
    f32 vScale = texture ? reciprocal(texture->getHeight()) : 1.0f;
    sTexturedVertex v[4];
    setTexturedVertex(v[0], a, z, uvA, uScale, vScale, colour);
    setTexturedVertex(v[1], b, z, uvB, uScale, vScale, colour);
    setTexturedVertex(v[2], c, z, uvC, uScale, vScale, colour);
    setTexturedVertex(v[3], d, z, uvD, uScale, vScale, colour);
    setUpTexturedDraw();
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertex(v[0]);
    sendVertex(v[3]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

extern "C" void draw2dTexturedQuadFourColours(const sVec2* a, const sVec2* b, const sVec2* c, const sVec2* d, const sVec2* uvA, const sVec2* uvB,
                            const sVec2* uvC, const sVec2* uvD, u16 depth, const sU8Color* colourA, const sU8Color* colourB,
                            const sU8Color* colourC, const sU8Color* colourD) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sTexture* texture = gBoundTextures[0];
    f32 uScale = texture ? reciprocal(texture->getWidth()) : 1.0f;
    f32 vScale = texture ? reciprocal(texture->getHeight()) : 1.0f;
    sTexturedVertex v[4];
    setTexturedVertex(v[0], a, z, uvA, uScale, vScale, colourA);
    setTexturedVertex(v[1], b, z, uvB, uScale, vScale, colourB);
    setTexturedVertex(v[2], c, z, uvC, uScale, vScale, colourC);
    setTexturedVertex(v[3], d, z, uvD, uScale, vScale, colourD);
    setUpTexturedDraw();
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertex(v[0]);
    sendVertex(v[3]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

extern "C" void draw2dTexturedBoxShorts(const s16* from, const s16* to, u16 depth, const u16* uvFrom, const u16* uvTo, const u8* colour) {
    sVec2 pos0;
    sVec2 pos1;
    sVec2 pos2;
    sVec2 pos3;
    pos0.x = from[0];
    pos0.y = from[1];
    pos1.x = from[0];
    pos1.y = to[1];
    pos2.x = to[0];
    pos2.y = to[1];
    pos3.x = to[0];
    pos3.y = from[1];
    sVec2 uv0;
    sVec2 uv1;
    sVec2 uv2;
    sVec2 uv3;
    uv0.x = uvFrom[0];
    uv0.y = uvFrom[1];
    uv1.x = uvFrom[0];
    uv1.y = uvTo[1];
    uv2.x = uvTo[0];
    uv2.y = uvTo[1];
    uv3.x = uvTo[0];
    uv3.y = uvFrom[1];
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sTexture* texture = gBoundTextures[0];
    f32 uScale = texture ? reciprocal(texture->getWidth()) : 1.0f;
    f32 vScale = texture ? reciprocal(texture->getHeight()) : 1.0f;
    sTexturedVertex v[4];
    setTexturedVertex(v[0], &pos0, z, &uv0, uScale, vScale, colour);
    setTexturedVertex(v[1], &pos1, z, &uv1, uScale, vScale, colour);
    setTexturedVertex(v[2], &pos2, z, &uv2, uScale, vScale, colour);
    setTexturedVertex(v[3], &pos3, z, &uv3, uScale, vScale, colour);
    setUpTexturedDraw();
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertex(v[0]);
    sendVertex(v[3]);
    sendVertex(v[2]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

// ---- the viewport and vertex state ----

u32 gCullMode;                                   // cull mode last set
extern s32 gVtxDescCachedPos;
extern s32 gVtxDescCachedClr0;
extern s32 gVtxDescCachedNrm;
extern s32 gVtxDescCachedTex0;
extern s32 gVtxDescCachedTex1;
extern s32 gVtxDescCachedPnMtxIdx;

extern "C" void draw2dBeginState() {
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_POS_XYZ, GX_F32, 0);
    viewSet2D(gCurrentView, 1);
    int cull = gGraphicsState.mCull;
    gCullMode = cull;
    if (cull > 3 || cull < 0) {
        gCullMode = 0;
    }
    if (cull != 0) {
        gGraphicsState.mCull = 0;
        GXSetCullMode(GX_CULL_NONE);
    }
}

extern "C" void draw2dTexturedBoxShortsInState(const s16* topLeft, const s16* bottomRight, u16 depth, const u16* uvTopLeft, const u16* uvBottomRight, const sU8Color* colour) {
    sVec2 topLeftF;
    sVec2 bottomRightF;
    sVec2 uvTopLeftF;
    sVec2 uvBottomRightF;
    topLeftF.x = topLeft[0];
    topLeftF.y = topLeft[1];
    bottomRightF.x = bottomRight[0];
    bottomRightF.y = bottomRight[1];
    uvTopLeftF.x = uvTopLeft[0];
    uvTopLeftF.y = uvTopLeft[1];
    uvBottomRightF.x = uvBottomRight[0];
    uvBottomRightF.y = uvBottomRight[1];
    draw2dTexturedBoxFloatsInState(&topLeftF, &bottomRightF, depth, &uvTopLeftF, &uvBottomRightF, colour);
}

extern "C" void draw2dTexturedBoxFloatsShortUvInState(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const u16* uvTopLeft, const u16* uvBottomRight, const sU8Color* colour) {
    sVec2 uvTopLeftF;
    sVec2 uvBottomRightF;
    uvTopLeftF.x = uvTopLeft[0];
    uvTopLeftF.y = uvTopLeft[1];
    uvBottomRightF.x = uvBottomRight[0];
    uvBottomRightF.y = uvBottomRight[1];
    draw2dTexturedBoxFloatsInState(topLeft, bottomRight, depth, &uvTopLeftF, &uvBottomRightF, colour);
}

// the draw state is the caller's (draw2dBeginState)
extern "C" void draw2dTexturedBoxFloatsInState(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const sVec2* uvTopLeft, const sVec2* uvBottomRight,
                            const sU8Color* colour) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sTexture* texture = gBoundTextures[0];
    f32 uScale = texture ? reciprocal(texture->getWidth()) : 1.0f;
    f32 vScale = texture ? reciprocal(texture->getHeight()) : 1.0f;
    sTexturedVertex v[4];
    setTexturedVertex(v[0], topLeft->x, topLeft->y, z, uvTopLeft->x, uvTopLeft->y, uScale, vScale, colour);
    setTexturedVertex(v[1], topLeft->x, bottomRight->y, z, uvTopLeft->x, uvBottomRight->y, uScale, vScale, colour);
    setTexturedVertex(v[2], bottomRight->x, bottomRight->y, z, uvBottomRight->x, uvBottomRight->y, uScale, vScale, colour);
    setTexturedVertex(v[3], bottomRight->x, topLeft->y, z, uvBottomRight->x, uvTopLeft->y, uScale, vScale, colour);
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    sendVertexTexCoord(v[0]);
    sendVertexTexCoord(v[3]);
    sendVertexTexCoord(v[2]);
    sendVertexTexCoord(v[1]);
}

extern "C" void draw2dEndState() {
    u32 mode = gCullMode;
    if (gGraphicsState.mCull != (u8)mode) {
        gGraphicsState.mCull = mode;
        GXSetCullMode((GXCullMode)mode);
    }
    viewSet2D(gCurrentView, 0);
}

extern "C" void draw2dTexturedBox(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const u16* uvTopLeft, const u16* uvBottomRight, const sU8Color* colour) {
    draw2dBeginState();
    draw2dTexturedBoxFloatsShortUvInState(topLeft, bottomRight, depth, uvTopLeft, uvBottomRight, colour);
    draw2dEndState();
}

extern "C" void draw2dTexturedBoxFloats(const sVec2* topLeft, const sVec2* bottomRight, u16 depth, const sVec2* uvTopLeft, const sVec2* uvBottomRight, const sU8Color* colour) {
    draw2dBeginState();
    draw2dTexturedBoxFloatsInState(topLeft, bottomRight, depth, uvTopLeft, uvBottomRight, colour);
    draw2dEndState();
}

extern "C" void draw2dTexturedBoxS16(const void* topLeft, const void* bottomRight, u16 depth, const void* uvTopLeft, const void* uvBottomRight, const sU8Color* colour) {
    draw2dBeginState();
    draw2dTexturedBoxShortsInState((const s16*)topLeft, (const s16*)bottomRight, depth, (const u16*)uvTopLeft, (const u16*)uvBottomRight, colour);
    draw2dEndState();
}

extern "C" void draw2dLineShorts(const s16* from, const s16* to, u16 depth, const u8* colour) {
    f32 z = draw2dDepthToZ(depth);
    if (z < 0.0f) {
        return;
    }
    sFlatVertex v[2];
    setFlatVertex(v[0], from, z, colour);
    setFlatVertex(v[1], to, z, colour);
    setUpFlatDraw();
    GXBegin(GX_LINES, GX_VTXFMT6, 2);
    sendVertex(v[0]);
    sendVertex(v[1]);
    viewSet2D(gCurrentView, 0);
}

extern u8 gModelDrawStateActive;                             // set while the models' draw state is active (cNodeHierarchy); resets the vertex cache while it is set

// A vertex of the world line: position and colour, kept in the function's static buffer until the FIFO write.
struct sLineVertex {
    sLineVertex() {}                                // empty: the static needs only its guard
  f32 mPos[3];
  u8 mColour[4];
};

static inline void sendVertex(const sLineVertex& v) {
    gGxFifo.f = v.mPos[0];
    gGxFifo.f = v.mPos[1];
    gGxFifo.f = v.mPos[2];
    gGxFifo.uc = v.mColour[0];
    gGxFifo.uc = v.mColour[1];
    gGxFifo.uc = v.mColour[2];
    gGxFifo.uc = v.mColour[3];
}

// matrix columns 0..2 become the rows of a 3x4 for position matrix 0; nothing is drawn without a current view
extern "C" void draw3dLineTwoColours(const f32* from, const f32* to, const u8* colourFrom, const u8* colourTo, const cMatrix4x4* matrix) {
    if (!gCurrentView) {
        return;
    }
    f32 mtx[3][4];
    mtx[0][0] = matrix->m[0][0];
    mtx[0][1] = matrix->m[1][0];
    mtx[0][2] = matrix->m[2][0];
    mtx[0][3] = matrix->m[3][0];
    mtx[1][0] = matrix->m[0][1];
    mtx[1][1] = matrix->m[1][1];
    mtx[1][2] = matrix->m[2][1];
    mtx[1][3] = matrix->m[3][1];
    mtx[2][0] = matrix->m[0][2];
    mtx[2][1] = matrix->m[1][2];
    mtx[2][2] = matrix->m[2][2];
    mtx[2][3] = matrix->m[3][2];
    static sLineVertex sVertices[2];
    sVertices[0].mColour[0] = colourFrom[0];
    sVertices[0].mColour[1] = colourFrom[1];
    sVertices[0].mColour[2] = colourFrom[2];
    sVertices[0].mColour[3] = colourFrom[3];
    sVertices[0].mPos[0] = from[0];
    sVertices[0].mPos[1] = from[1];
    sVertices[0].mPos[2] = from[2];
    sVertices[1].mColour[0] = colourTo[0];
    sVertices[1].mColour[1] = colourTo[1];
    sVertices[1].mColour[2] = colourTo[2];
    sVertices[1].mColour[3] = colourTo[3];
    sVertices[1].mPos[0] = to[0];
    sVertices[1].mPos[1] = to[1];
    sVertices[1].mPos[2] = to[2];
    setUpFlatState();
    u8 kept = gModelDrawStateActive;
    if (kept) {
        gxClearVtxDescCached();
        gModelDrawStateActive = 0;
    }
    gxSetVtxDescCached(1, 1, 0, 0, 0, 0);
    gModelDrawStateActive = kept;
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    PSMTXConcat(gCurrentView->mViewMatrix, mtx, mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXBegin(GX_LINES, GX_VTXFMT6, 2);
    const sLineVertex& a = sVertices[0];
    const sLineVertex& b = sVertices[1];
    sendVertex(a);
    sendVertex(b);
}

extern "C" void gxDrawDoneDirect() {
    GXDrawDone();
}

// returns the previous setting
extern "C" u32 gxSetColorUpdateCached(u32 enable) {
    u8 old = gColourUpdateEnabled;
    if (old == enable) {
        return enable;
    }
    gColourUpdateEnabled = enable;
    GXSetColorUpdate(enable);
    return old;
}

// returns the previous setting
extern "C" u32 gxSetAlphaUpdateCached(u32 enable) {
    u8 old = gAlphaUpdateCached;
    if (old == enable) {
        return enable;
    }
    gAlphaUpdateCached = enable;
    GXSetAlphaUpdate(enable);
    return old;
}

extern "C" void gxClearVtxDescCached() {
    GXClearVtxDesc();
    gVtxDescCachedPos = -1;
    gVtxDescCachedClr0 = -1;
    gVtxDescCachedNrm = -1;
    gVtxDescCachedTex0 = -1;
    gVtxDescCachedTex1 = -1;
    gVtxDescCachedPnMtxIdx = -1;
}

extern "C" void gxSetVtxDescCached(int a, int b, int c, int d, int e, int f) {
    if (gVtxDescCachedPos != a) {
        GXSetVtxDesc(GX_VA_POS, (GXAttrType)a);
        gVtxDescCachedPos = a;
    }
    if (gVtxDescCachedClr0 != b) {
        GXSetVtxDesc(GX_VA_CLR0, (GXAttrType)b);
        gVtxDescCachedClr0 = b;
    }
    if (gVtxDescCachedNrm != c) {
        GXSetVtxDesc(GX_VA_NRM, (GXAttrType)c);
        gVtxDescCachedNrm = c;
    }
    if (gVtxDescCachedTex0 != d) {
        GXSetVtxDesc(GX_VA_TEX0, (GXAttrType)d);
        gVtxDescCachedTex0 = d;
    }
    if (gVtxDescCachedTex1 != e) {
        GXSetVtxDesc(GX_VA_TEX1, (GXAttrType)e);
        gVtxDescCachedTex1 = e;
    }
    if (gVtxDescCachedPnMtxIdx != f) {
        GXSetVtxDesc(GX_VA_PNMTXIDX, (GXAttrType)f);
        gVtxDescCachedPnMtxIdx = f;
    }
    GXSetVtxDesc(GX_VA_NBT, GX_NONE);
}
