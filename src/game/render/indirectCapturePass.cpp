// A screen-warp pass of the renderer: renderBeginIndirectCapturePass makes a texture entry through the hud
// object and sets an indirect TEV stage that samples it, renderEndIndirectCapturePass undoes the setup. They are the two
// actions of the render mode switch.
#include "game/scene_renderer_calls.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/net/cGame.h"
#include "game/cWorldRenderer.h"
#include "game/sVector4.h"
#include "revolution/GX.h"
#include "revolution/MTX.h"
#include "game/textureLayer.h"

extern sTexture* gBoundTextures[8];                // the texture current in each map

extern cViewer* gCurrentView;               // the current view

static inline void setDither(u8 enable) {
    if (gGraphicsState.mDither != enable) {
        GXSetDither(enable);
        gGraphicsState.mDither = enable;
    }
}

static inline void setNumIndStages(u8 count) {
    if (gGraphicsState.mNumIndStages != count) {
        gGraphicsState.mNumIndStages = count;
        GXSetNumIndStages(count);
    }
}

static inline void setNumTevStages(u8 count) {
    if (gGraphicsState.mNumTevStages != count) {
        gGraphicsState.mNumTevStages = count;
        GXSetNumTevStages(count);
    }
}

static inline void setNumTexGens(u8 count) {
    if (gGraphicsState.mNumTexGens != count) {
        gGraphicsState.mNumTexGens = count;
        GXSetNumTexGens(count);
    }
}

static inline void setIndTexOrder(u32 stage, s32 texCoord, s32 texMap) {
    sIndTexOrderCache& order = gGraphicsState.mIndTexOrder[stage];
    if (order.mTexCoord != texCoord || order.mTexMap != texMap) {
        order.mTexCoord = texCoord;
        order.mTexMap = texMap;
        GXSetIndTexOrder((GXIndTexStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap);
    }
}

static inline void setTexCoordGen(u32 id, u32 type, u32 source, u32 matrix, u32 normalize, u32 postMatrix) {
    u32 packed = type | (source << 4) | (matrix << 9) | (normalize << 17) | (postMatrix << 18);
    if (gGraphicsState.mTexCoordGen[id] != packed) {
        gGraphicsState.mTexCoordGen[id] = packed;
        GXSetTexCoordGen2((GXTexCoordID)id, (GXTexGenType)type, (GXTexGenSrc)source, matrix, normalize, postMatrix);
    }
}

// id is a GXIndTexMtxID (1 to 3)
static inline void setIndTexMtx(u32 id, const f32 (*offset)[3], s8 scaleExp) {
    sIndTexMtxCache& mtx = gGraphicsState.mIndTexMtx[id - 1];
    if (mtx.mOffset != offset || mtx.mScaleExp != scaleExp) {
        mtx.mScaleExp = scaleExp;
        mtx.mOffset = offset;
        GXSetIndTexMtx((GXIndTexMtxID)id, offset, scaleExp);
    }
}

// the stage takes the indirect texture: not direct any more, and set every time
static inline void setTevIndirect(u32 stage, u32 indStage, u32 format, u32 bias, u32 matrix, u32 wrapS, u32 wrapT,
                                  u32 addPrev, u32 utcLod, u32 alphaSel) {
    gGraphicsState.mDirectMask &= ~(1 << stage);
    GXSetTevIndirect((GXTevStageID)stage, (GXIndTexStageID)indStage, (GXIndTexFormat)format, (GXIndTexBiasSel)bias, (GXIndTexMtxID)matrix, (GXIndTexWrap)wrapS, (GXIndTexWrap)wrapT, addPrev, utcLod, (GXIndTexAlphaSel)alphaSel);
}

static inline void setTevDirect(u32 stage) {
    if (!(gGraphicsState.mDirectMask & (1 << stage))) {
        GXSetTevDirect((GXTevStageID)stage);
        gGraphicsState.mDirectMask |= 1 << stage;
    }
}

static inline void setTevOrder(u32 stage, u32 texCoord, u32 texMap, u32 colour) {
    u32 packed = texCoord | (texMap << 8) | (colour << 17);
    if (gGraphicsState.mStage[stage].mTevOrder != packed) {
        gGraphicsState.mStage[stage].mTevOrder = packed;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap, (GXChannelID)colour);
    }
}

static inline void setTevColorIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevColorIn != packed) {
        gGraphicsState.mStage[stage].mTevColorIn = packed;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevAlphaIn != packed) {
        gGraphicsState.mStage[stage].mTevAlphaIn = packed;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

static inline void setTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | (scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevColorOp != packed) {
        gGraphicsState.mStage[stage].mTevColorOp = packed;
        GXSetTevColorOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | (scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevAlphaOp != packed) {
        gGraphicsState.mStage[stage].mTevAlphaOp = packed;
        GXSetTevAlphaOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevSwapTable(u32 table, s32 red, s32 green, s32 blue, s32 alpha) {
    sSwapTableCache& entry = gGraphicsState.mSwapTable[table];
    if (entry.mForce || entry.mChannel[0] != red || entry.mChannel[1] != green || entry.mChannel[2] != blue ||
        entry.mChannel[3] != alpha) {
        entry.mChannel[0] = red;
        entry.mChannel[1] = green;
        entry.mChannel[2] = blue;
        entry.mChannel[3] = alpha;
        GXSetTevSwapModeTable((GXTevSwapSel)table, (GXTevColorChan)red, (GXTevColorChan)green, (GXTevColorChan)blue, (GXTevColorChan)alpha);
        entry.mForce = 0;
    }
}

static inline void setTevSwapMode(u32 stage, s32 ras, s32 tex) {
    sSwapModeCache& mode = gGraphicsState.mSwapMode[stage];
    if (mode.mRas != ras || mode.mTex != tex) {
        mode.mRas = ras;
        mode.mTex = tex;
        GXSetTevSwapMode((GXTevStageID)stage, (GXTevSwapSel)ras, (GXTevSwapSel)tex);
    }
}

// the blend mode, packed as drawState packs it
static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

// binds the texture to the map unless the shadow says it is there already
static inline void setTexture(u32 slot, sTexture* texture) {
    if (gBoundTextures[slot] != texture) {
        if (texture) {
            textureBindToSlot(texture, slot);
        } else {
            gBoundTextures[slot] = texture;
        }
    }
}

// the indirect matrix sets with scale exponent -2
static const f32 kIndirectMatrix[2][3] = {{0.0f, 0.0f, 0.5f}, {0.0f, 0.5f, 0.0f}};

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);   // set by the static initialiser, nothing reads it

int sCaptureKey[2] = {0x6ABE, 0};                // the key the capture is made under; the second word is not read

sTexture* sCapture;                              // the entry, 0 when none
u8 sSavedDither;                                 // dithering as it was before the pass

extern "C" void renderBeginIndirectCapturePass() {
    u8 dither = gGraphicsState.mDither;
    setDither(0);
    sSavedDither = dither;
    sCapture = frameCopySlotForWholeView(gGame.mpWorldRenderer, sCaptureKey[0], 0, 6, -1, 3, 0, 0);
    setTexture(1, sCapture);
    setNumIndStages(1);
    setNumTevStages(2);
    setIndTexOrder(0, 0, 0);
    setNumTexGens(2);
    setTexCoordGen(0, 1, 4, 0x3C, 0, 0x7D);
    setTexCoordGen(1, 0, 0, 0x30, 0, 0x7D);
    setIndTexMtx(3, kIndirectMatrix, -2);
    setTevIndirect(0, 0, 0, 7, 3, 0, 0, 0, 0, 0);
    setTevOrder(0, 1, 1, 4);

    // texture matrix: the projection's x and y scale (halved, x mirrored) with 0.5 offsets, concatenated with the view matrix
    f32 projection[3][4];
    f32 result[3][4];
    PSMTXCopy(gCurrentView->mProjection, projection);
    projection[0][0] *= -0.5f;
    projection[0][1] = 0.0f;
    projection[0][2] = 0.5f;
    projection[0][3] = 0.0f;
    projection[1][0] = 0.0f;
    projection[1][1] *= 0.5f;
    projection[1][2] = 0.5f;
    projection[1][3] = 0.0f;
    projection[2][0] = 0.0f;
    projection[2][1] = 0.0f;
    projection[2][2] = 1.0f;
    projection[2][3] = 0.0f;
    PSMTXConcat(projection, gCurrentView->mViewMatrix, result);
    GXLoadTexMtxImm(result, 0x30, GX_MTX_3x4);

    setTevColorIn(0, 8, 12, 15, 15);
    setTevColorOp(0, 0, 0, 0, 1, 0);
    setTevAlphaIn(0, 7, 7, 7, 7);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevSwapTable(1, 3, 3, 3, 0);
    setTevSwapMode(1, 0, 1);
    setTevOrder(1, 0, 0, 4);
    setTevDirect(1);
    setTevAlphaIn(1, 7, 4, 5, 7);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0, 15, 15, 15);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setBlendMode(1, 4, 5, 0);
}

extern "C" void renderEndIndirectCapturePass() {
    setNumIndStages(0);
    setTevDirect(0);
    setTevSwapMode(1, 0, 0);
    if (sCapture) {
        frameCopyReleaseSlot(gGame.mpWorldRenderer, sCapture, sCaptureKey[0]);
    }
    setDither(sSavedDither);
}
