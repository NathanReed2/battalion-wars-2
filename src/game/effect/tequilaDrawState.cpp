// The 2D draw state of the renderer: the begin / end of a frame's draw pass (sprite state, fog, GX shadow state), the
// blend and effect modes, the fog and clip range setters, and cTequilaVertexBuffer, the small device object with the draw
// buffer's lock / unlock.
#include "game/cTequilaVertexBuffer.h"
#include "game/drawState.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cMatrix4x4.h"
#include "game/sU8Color.h"
#include "game/sU8ColorAligned.h"
#include "game/sU8ColorInit.h"
#include "game/sVector4.h"
#include "revolution/GX.h"
#include "revolution/MTX.h"
#include "game/sprite_unit_calls.h"
#include "game/engine_core_calls.h"
#include "game/sSprite.h"
#include "game/cParticleInterface.h"
#include "game/indirectCapturePass.h"

struct sSprite;

// SDK functions this unit uses that the SDK headers do not declare.
extern "C" {
void GXSetFogColor(sU8ColorAligned);
}

// Data of other units.
extern s8 gAlphaTestMode;                                 // alpha test mode last set
extern s32 gFogMode;                                // fog mode last set
extern u8 gAlphaCompareReference;                                 // alpha compare function last set
extern sU8ColorAligned gCurrentFogColour;                    // the fog colour
extern u32 gTequilaFogColour;                                // the fog colour as a word
extern f32 gTequilaFogStart;                                // fog start, fog end (tequilaTables reads them)
extern f32 gTequilaFogEnd;
extern sU8ColorAligned kColourByteBlack;                    // the clear colour

sVector4 gClipRange;                                    // near, far, 1 / (near - far) (tequilaTables copies them into its device)
static sVector4 sZero(0.0f, 0.0f, 0.0f, 0.0f);

int gDrawMode = -1;
static int sEffectMode = -1;

static int sBufferCount;
static void* sDrawBuffer;                               // never allocated in this unit
static int sDrawBufferLocked;
static sSprite* sBlankSprite;
static int sBlendMode;
static sU8ColorAligned sSavedFogColour(gProbeColour[0], gProbeColour[1], gProbeColour[2], gProbeColour[3]);
static f32 sSavedFogStart;
static f32 sSavedFogEnd;
static f32 sFogStart;
static f32 sFogEnd;
static sU8ColorInit sFogColour(gProbeColour[0], gProbeColour[1], gProbeColour[2], gProbeColour[3]);

cTequilaVertexBuffer::cTequilaVertexBuffer() {
    mDrawCount = 0;
    gClipRange.x = 0.0f;
    gClipRange.y = -1.0f;
    gClipRange.z = 1.0f;
}

cTequilaVertexBuffer::~cTequilaVertexBuffer() {
    mDrawCount = 0;
}

void* cTequilaVertexBuffer::lock() {
    sDrawBufferLocked = 1;
    return sDrawBuffer;
}

void cTequilaVertexBuffer::unlock() {
    sDrawBufferLocked = 0;
}

void cTequilaVertexBuffer::setDrawCount(int value) {
    mDrawCount = value;
}

extern "C" void drawSetMode(int mode) {
    gDrawMode = mode;
    tequilaSetDrawMode(mode);
}

void cTequilaVertexBuffer::applyDrawCount(int value) {
    setDrawCount(value);
}

void cTequilaVertexBuffer::drawBuffer() {}

bool initDrawState(int count) {
    sSprite* sprite = (sSprite*)spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = (sSprite*)spriteConstructFromTexture(sprite, 0);
    }
    sBlankSprite = sprite;
    sBlendMode = 0;
    spriteSetCullMode(sBlankSprite, 0);
    spriteSetKind(sBlankSprite, 0, 1);
    spriteSetKind(sBlankSprite, 1, 1);
    sDrawBufferLocked = 0;
    sBlendMode = 0;
    sBufferCount = count;
    return true;
}

void shutdownDrawState() {
    if (sBlankSprite) {
        spriteDestruct(sBlankSprite, 1);
        sBlankSprite = 0;
    }
    sDrawBufferLocked = 0;
    sBlendMode = 0;
    if (sDrawBuffer) {
        heapReleaseNoop(sDrawBuffer, sBufferCount * 0x18, 1, 10);
        sDrawBuffer = 0;
    }
}

void setFog(const sU8Color* colour, f32 start, f32 end) {
    gTequilaFogStart = start;
    gTequilaFogColour = *(const u32*)colour;
    gTequilaFogEnd = end;
    sFogStart = start;
    static_cast<sU8Color&>(sFogColour) = *colour;
    sFogEnd = end;
}

void setClipRange(f32 near, f32 far) {
    gClipRange.x = near;
    gClipRange.y = far;
    gClipRange.z = 1.0f / (near - far);
}

extern "C" void drawSetModeFilter(int a, int b) {
    particleInterfaceSetModeFilter(a, b);
}

extern "C" void drawSetFlaggedNodesOnly(int c) {
    tequilaSetFlaggedNodesOnly(c);
}

static inline u32 asWord(const sU8Color& colour) {
    return *(const u32*)&colour;
}

// Cached GX state: the call is skipped when the shadow already holds the value.
static inline void setZCompLocAfterTexture() {
    if (gGraphicsState.mZCompLoc != 0) {
        gGraphicsState.mZCompLoc = 0;
        GXSetZCompLoc(0);
    }
}

static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

static inline void setTevAlphaIn(u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[0].mTevAlphaIn != packed) {
        gGraphicsState.mStage[0].mTevAlphaIn = packed;
        GXSetTevAlphaIn(GX_TEVSTAGE0, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

void beginDrawPass() {
    tevSetUpSingleStage();
    spriteBind(sBlankSprite);
    tevSetUpSingleStage();
    setZCompLocAfterTexture();
    drawStateSetDepthTest(1);
    drawStateSetDepthUpdate(0);
    GXSetCurrentMtx(0);
    if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
        gGraphicsState.mChan[0].mCtrl = 0x8006;
        gGraphicsState.mChan[2].mCtrl = 0x8006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    sSavedFogColour = gCurrentFogColour;
    sSavedFogStart = gCurrentView->mFogStart;
    sSavedFogEnd = gCurrentView->mFogEnd;
    if (gFogMode != -1) {
        drawStateSetFogMode(-1);
    }
    gCurrentView->mFogStart = sFogStart;
    gCurrentView->mFogEnd = sFogEnd;
    if (gFogMode != 1) {
        drawStateSetFogMode(1);
    }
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
    if (gGraphicsState.mStage[0].mTevOrder != 0x80000) {           // stage 0: texture coordinate 0, map 0, colour channel 4
        gGraphicsState.mStage[0].mTevOrder = 0x80000;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    }
    if (gGraphicsState.mTexCoordGen[0] != 0x01F47841) {
        gGraphicsState.mTexCoordGen[0] = 0x01F47841;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    }
    if (gGraphicsState.mStage[0].mTevColorIn != 0x0F0A080F) {
        gGraphicsState.mStage[0].mTevColorIn = 0x0F0A080F;
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    }
    setTevAlphaIn(7, 4, 5, 7);
    if (gGraphicsState.mStage[0].mTevColorOp != 0x240) {
        gGraphicsState.mStage[0].mTevColorOp = 0x240;
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, 1, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[0].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[0].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
    setZCompLocAfterTexture();
    setFogBlend(0);
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_POS_XYZ, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_POS_XYZ, GX_F32, 0);
    if (gAlphaTestMode != 1 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(1, 0);
    }
    // the first three columns of the identity as the rows of a 3x4 matrix
    const cMatrix4x4& source = gIdentityMatrix;
    f32 mtx[3][4];
    mtx[0][0] = source.m[0][0];
    mtx[0][1] = source.m[1][0];
    mtx[0][2] = source.m[2][0];
    mtx[0][3] = source.m[3][0];
    mtx[1][0] = source.m[0][1];
    mtx[1][1] = source.m[1][1];
    mtx[1][2] = source.m[2][1];
    mtx[1][3] = source.m[3][1];
    mtx[2][0] = source.m[0][2];
    mtx[2][1] = source.m[1][2];
    mtx[2][2] = source.m[2][2];
    mtx[2][3] = source.m[3][2];
    PSMTXConcat(gCurrentView->mViewMatrix, mtx, mtx);
    GXLoadPosMtxImm(mtx, 0);
}

void endDrawPass() {
    setEffectMode(-1);
    setFogBlend(0);
    drawStateSetDepthTest(1);
    drawStateSetDepthUpdate(1);
    gCurrentView->mFogStart = sSavedFogStart;
    gCurrentView->mFogEnd = sSavedFogEnd;
    if (gFogMode != -1) {
        drawStateSetFogMode(-1);
    }
    GXSetFogColor(sSavedFogColour);
    gCurrentFogColour = sSavedFogColour;
    if (asWord(sSavedFogColour) != asWord(gCurrentFogColour)) {      // never true: the copy above just made them equal
        gCurrentFogColour = sSavedFogColour;
        drawStateSetFogMode(gFogMode);
    }
    if (gFogMode != 1) {
        drawStateSetFogMode(1);
    }
    spriteResetDrawState();
}

void setEffectMode(int mode) {
    if (sEffectMode != mode) {
        switch (sEffectMode) {
        case -1:
            break;
        case 0:
        case 1:
            leaveEffectMode();
            break;
        case 2:
            break;
        }
        switch (mode) {
        case -1:
            break;
        case 0:
        case 1:
            enterEffectMode();
            break;
        case 2:
            break;
        }
        sEffectMode = mode;
    }
}

void setFogBlend(int mode) {
    if (sBlendMode != mode) {
        if (mode == 1) {
            setBlendMode(1, 4, 5, 0);
            setTevAlphaIn(7, 4, 5, 7);
            GXSetFogColor(sSavedFogColour);
            gCurrentFogColour = sSavedFogColour;
        } else if (mode == 2) {
            setBlendMode(1, 1, 1, 0);
            setTevAlphaIn(4, 7, 7, 7);
            GXSetFogColor(kColourByteBlack);
            gCurrentFogColour = kColourByteBlack;
        }
        sBlendMode = mode;
    }
}

void enterEffectMode() {
    renderBeginIndirectCapturePass();
}

void leaveEffectMode() {
    renderEndIndirectCapturePass();
}

int cTequilaVertexBuffer::canDraw() {
    return 1;
}

// static initialiser (sZero, sSavedFogColour, sFogColour above)
