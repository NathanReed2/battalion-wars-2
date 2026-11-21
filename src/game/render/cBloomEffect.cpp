// Bloom: the overlay that copies the frame, blurs its bright parts and draws them back over it.
#include "game/net/cGame.h"
#include "game/sGraphicsState.h"
#include "game/cWorldRenderer.h"
#include "game/net/sRenderSettings.h"
#include "game/cLevelSettings.h"
#include "game/cRenderParams.h"
#include "game/scene_renderer_calls.h"
#include "revolution/GX.h"
#include "game/sTexture.h"
#include "MSL/math.h"
#include "game/sVectorXZ.h"
#include "game/fastSqrt.h"
#include "game/cPhysicsObject.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/sU8ColorInit.h"
#include "game/sShort2.h"
#include "game/scalar_ops.h"
#include "game/cBloomEffect.h"
#include "game/textureLayer.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"

// moves an xz position by the renderer's rate for the time (at most 25)
extern "C" f32 positionAdvanceByRendererRate(f32* position, f32 time) {
    if (time > 0.0f) {
        f32 step = minByDifference(time, 25.0f);
        sRenderSettings* renderer = gRenderParams;
        position[0] += renderer->mDriftRateX * step;
        position[1] += renderer->mDriftRateZ * step;
        return 1.0f;
    }
    return 1.0f;
}

// a point on the ground, from x and z
struct sFlatPoint : public sVectorXZ {
    sFlatPoint(f32 px, f32 pz) {
        x = px;
        z = pz;
    }
};

// the four corners of a 2D turn: xz rows
struct sMatrixXZ {
  sVectorXZ mRow[4];
};

static inline sVectorXZ operator+(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ sum;
    sum.x = a.x + b.x;
    sum.z = a.z + b.z;
    return sum;
}

static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ difference;
    difference.x = a.x - b.x;
    difference.z = a.z - b.z;
    return difference;
}

static inline sVectorXZ operator*(const sVectorXZ& v, f32 factor) {
    sVectorXZ product;
    product.x = v.x * factor;
    product.z = v.z * factor;
    return product;
}

static inline f32 lengthOf(const sVectorXZ& v) {
    return psSqrtNewton(v.x * v.x + v.z * v.z);
}

// scales v to the length, or zeroes it when it is too short to have a direction
static inline void setLength(sVectorXZ& v, f32 length) {
    f32 current = squareRoot(v.x * v.x + v.z * v.z);
    if (current > 1e-6f) {
        f32 scale = length / current;
        v.x *= scale;
        v.z *= scale;
    } else {
        v.x = v.z = 0.0f;
    }
}

extern "C" void flatQuadCornersFromAxes(sMatrixXZ* out, const sVectorXZ* centre, const sVectorXZ* along, const sVectorXZ* across) {
    out->mRow[1] = *centre + *across - *along;
    out->mRow[0] = *centre - *across - *along;
    out->mRow[3] = *centre + *across + *along;
    out->mRow[2] = *centre - *across + *along;
}

// the reach is setLength's argument itself
extern "C" void flatQuadAlongSegment(sMatrixXZ* out, f32 time, f32 width, const sVector4* from, const sVector4* to) {
    sFlatPoint a(from->x, from->z);
    sFlatPoint b(to->x, to->z);
    sVectorXZ centre;
    centre = (a + b) * 0.5f;
    width *= positionAdvanceByRendererRate(&centre.x, time);
    sVectorXZ difference;
    difference = a - b;
    sVectorXZ along;
    along = difference;
    f32 length = lengthOf(difference);
    setLength(along, width * (1.0f + length));
    sVectorXZ across;
    across.z = -along.x;
    across.x = along.z;
    setLength(across, width);
    flatQuadCornersFromAxes(out, &centre, &along, &across);
}

// the scaled lengths are setLength's arguments, as flatQuadAlongSegment's reach
extern "C" void flatQuadFromPlacement(sMatrixXZ* out, f32 time, f32 width, const sMatrix* placement) {
    sVectorXZ centre;
    centre.x = placement->mRow[3].x;
    centre.z = placement->mRow[3].z;
    width *= positionAdvanceByRendererRate(&centre.x, time);
    sFlatPoint along(placement->mRow[2].x, placement->mRow[2].z);
    setLength(along, width * lengthOf(along));
    sFlatPoint across(placement->mRow[0].x, placement->mRow[0].z);
    setLength(across, width * lengthOf(across));
    flatQuadCornersFromAxes(out, &centre, &along, &across);
}

extern "C" int compareRecordsByFloatAt8(const f32* a, const f32* b) {
    if (a[2] == b[2]) {
        return 0;
    }
    if (a[2] > b[2]) {
        return 1;
    }
    return -1;
}

extern "C" int qsortCompareRecordsByFloatAt8(const f32* a, const f32* b) {
    return compareRecordsByFloatAt8(a, b);
}

// One of the overlay's records and one of the descriptions it is made from.
// a TEV stage of an entry: GXSetTevOrder, GXSetTevKColorSel, the colour and alpha inputs and operations
struct sBloomPassTevStage {
  u32 mTexCoord;
  u32 mTexMap;
  u32 mChannel;
  u32 mKColorSel;
  u32 mColorIn[4];
  u32 mColorOp;
  u32 mColorBias;
  u32 mColorScale;
  u8 mColorClamp;
  u32 mColorReg;
  u32 mAlphaIn[4];
  u32 mAlphaOp;
  u32 mAlphaBias;
  u32 mAlphaScale;
  u8 mAlphaClamp;
  u32 mAlphaReg;
};

// a texture coordinate generation of an entry (GXSetTexCoordGen2 with no normalising, post matrix 0x7D)
struct sBloomPassTexGen {
  u32 mType;
  u32 mSource;
  u32 mMatrix;
};

// a texture matrix of an entry: GXLoadTexMtxImm's arguments
struct sBloomPassTexMtx {
  f32 mMatrix[3][4];
  u32 mId;
  u32 mType;
};

// one pass's GX set-up (entryBuildFromBlur builds it from a description, entryApplyGXState applies it)
struct sBloomPass {
  u32 mNumTevStages;
  u32 mNumTexGens;
  u32 mNumTexMtx;
  sBloomPassTevStage mStages[16];
  sBloomPassTexGen mTexGens[8];
  sBloomPassTexMtx mTexMtx[10];
  GXColor mKColor[3];
  u8 mAlpha;                                      // the pass's draw alpha (bloomBlurPass)
  u32 mBlendMode;                                 // drawStateSetBlendMode's mode
};

// a tap of a description: an offset and its weight
struct sBloomBlurTap {
  f32 mOffsetX;
  f32 mOffsetY;
  f32 mWeight;
};

// a description: sBloomBlurKey0 and the 12 objects after it
struct sBloomBlurDesc {
  u32 mCount;                                      // taps used
  u8 mbCentreTapStage;
  f32 mCentreWeight;
  sBloomBlurTap mTaps[8];
};

// The overlay: two records for the description of the level's render parameters.
class cBloomEffect {
public:
    cBloomEffect();
    ~cBloomEffect();

  u16 mWidth;                                    // the frame copy's size (bloomRender)
  u16 mHeight;
  int mBlurFilter;                                    // -1, then the render parameters' blur filter it was built for
  sBloomPass mEntries[2];
  u32 mCount;
};

// the larger of two values read through references
static inline u32 maxOf(const u32& a, const u32& b) { return a > b ? a : b; }

// the smaller of two values taken by value
template <class T> static inline T minByValue(T a, T b) { return a < b ? a : b; }

extern "C" {
u32 bloomCopyBlurFilterPasses(cBloomEffect* self, sBloomBlurDesc* items, u32 key);
void entryApplyGXState(const sBloomPass* entry);
void entryBuildFromBlur(cBloomEffect* self, sBloomPass* entry, const sBloomBlurDesc* item, u16 width, u16 height);
void qsort(void*, unsigned long, unsigned long, int (*)(const void*, const void*));
void bloomRender(cBloomEffect* self, cViewer* view);
void bloomDrawBrightQuarter(cBloomEffect* self, sTexture* bright, sTexture* frame);
sTexture* bloomBlurPass(cBloomEffect* self, sTexture* source, sBloomPass* entry);
void bloomComposite(cBloomEffect* self, sTexture* frame, sTexture* blurred, sTexture* bright, f32 modulate);
void bloomCompositeThroughMask(cBloomEffect* self, sTexture* frame, sTexture* blurred, sTexture* bright, f32 modulate);
}

extern u8 gBloomRampBlock[0x220];                                  // the ramp's block (defined at the end); the aligned ramp lives in it
u16* gBloomRamp;                                              // gBloomRampBlock aligned to 32 bytes: a 256-entry ramp

cBloomEffect::cBloomEffect() {
    mBlurFilter = -1;
    mCount = 0;
    if (gBloomRamp == 0) {
        gBloomRamp = (u16*)(((u32)gBloomRampBlock + 0x1F) & ~0x1F);
        bloomBuildRampFromRenderParams();
    }
}

extern "C" void bloomBuildRampFromRenderParams() {
    cRenderParams* params = 0;
    if (gLevelSettings) {
        params = gLevelSettings->mpCurrentRenderParams;
    }
    int first = 0xDC;
    int second = 10;
    if (params) {
        first = (u8)(params->mBloomBrightnessThreshold + 0x10);
        second = params->mBloomBrightnessSmoothness;
    }
    bloomBuildBrightnessRamp(first, second);
}

// the curve is converted twice: a macro
#define MIN_OF(a, b) ((a) < (b) ? (a) : (b))

// the ramp of IA8 texels: 0 up to the threshold less the smoothness, full above it plus the smoothness, a curve
// of 181^(i / smoothness) around 0x80 between
extern "C" void bloomBuildBrightnessRamp(u8 threshold, u8 smoothness) {
    int i;
    for (i = threshold + smoothness + 1; i < 256; i++) {
        gBloomRamp[i] = 0xFFFF;
    }
    for (i = threshold - (smoothness + 1); i >= 0; i--) {
        gBloomRamp[i] = 0;
    }
    gBloomRamp[threshold] = 0x8080;
    if (smoothness != 0) {
        f32 factor = pow(181.0, 1.0f / smoothness);
        f32 value = 1.0f;
        for (i = 1; i <= smoothness; i++) {
            value *= factor;
            u8 level = MIN_OF((u8)(127.0f * ((value - 1.0f) / (1.0f + value))), 127);
            u8 above = level + 0x80;
            if ((u32)(threshold + i) < 256) {
                gBloomRamp[threshold + i] = (above << 8) | above;
            }
            u8 below = 0x80 - level;
            if (threshold - i >= 0) {
                gBloomRamp[threshold - i] = (below << 8) | below;
            }
        }
    }
}

cBloomEffect::~cBloomEffect() {
}

extern cBloomEffect gBloomEffect;
u8 gBloomUseMask;
extern sTexture* gBoundTextures[8];                               // the textures bound last

// the texture matrix bloomComposite loads, with its id and type
struct sTexMtxRecord {
  Mtx mMtx;
  u32 mId;
  u32 mType;
};
extern sTexMtxRecord gBloomCompositeTexMtx;

extern "C" {
void bloomSetTintStages(cBloomEffect* self, u16 outReg);
sTexture* frameCopySlotForWholeViewFull(cBloomEffect* self);
sTexture* frameCopySlotForWholeViewHalvedPalette(cBloomEffect* self);
sTexture* frameCopySlotQuarterSizeAtViewOffset(cBloomEffect* self);
void entriesRebuildIfRenderKeyChanged(cBloomEffect* self, const sTexture* source);
void gameReleaseTextureSlots(cBloomEffect* self, sTexture* first, sTexture* third, sTexture* second);
}

// the GX shadow state setters (as indirectCapturePass's): each call only when the shadow differs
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

static inline void setTexCoordGen(u32 id, u32 type, u32 source, u32 matrix, u32 normalize, u32 postMatrix) {
    u32 packed = type | (source << 4) | (matrix << 9) | (normalize << 17) | (postMatrix << 18);
    if (gGraphicsState.mTexCoordGen[id] != packed) {
        gGraphicsState.mTexCoordGen[id] = packed;
        GXSetTexCoordGen2((GXTexCoordID)id, (GXTexGenType)type, (GXTexGenSrc)source, matrix, normalize, postMatrix);
    }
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
    u32 packed = a | (b << 8) | (c << 16) | (d << 24);
    if (gGraphicsState.mStage[stage].mTevColorIn != packed) {
        gGraphicsState.mStage[stage].mTevColorIn = packed;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = a | (b << 8) | (c << 16) | (d << 24);
    if (gGraphicsState.mStage[stage].mTevAlphaIn != packed) {
        gGraphicsState.mStage[stage].mTevAlphaIn = packed;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

static inline void setTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = (u16)op | ((u16)bias << 4) | ((u16)scale << 6) | (clamp << 9) | ((u16)outReg << 10);
    if (gGraphicsState.mStage[stage].mTevColorOp != packed) {
        gGraphicsState.mStage[stage].mTevColorOp = packed;
        GXSetTevColorOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = (u16)op | ((u16)bias << 4) | ((u16)scale << 6) | (clamp << 9) | ((u16)outReg << 10);
    if (gGraphicsState.mStage[stage].mTevAlphaOp != packed) {
        gGraphicsState.mStage[stage].mTevAlphaOp = packed;
        GXSetTevAlphaOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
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

static inline void setTevSwapMode(u32 stage, s32 ras, s32 tex) {
    sSwapModeCache& mode = gGraphicsState.mSwapMode[stage];
    if (mode.mRas != ras || mode.mTex != tex) {
        mode.mRas = ras;
        mode.mTex = tex;
        GXSetTevSwapMode((GXTevStageID)stage, (GXTevSwapSel)ras, (GXTevSwapSel)tex);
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

static inline void setTevKColor(u32 id, GXColor colour) {
    u32 packed = *(u32*)&colour;
    if (packed != gGraphicsState.mTevKColor[id]) {
        gGraphicsState.mTevKColor[id] = packed;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

// setTevKColor with the colour by reference
static inline void setTevKColorRef(u32 id, const GXColor& colour) {
    u32 packed = *(u32*)&colour;
    if (packed != gGraphicsState.mTevKColor[id]) {
        gGraphicsState.mTevKColor[id] = packed;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

// sets the dither unless the shadow says it is set
static inline void setDither(u8 enable) {
    if (gGraphicsState.mDither != enable) {
        GXSetDither(enable);
        gGraphicsState.mDither = enable;
    }
}

void bloomDraw(cViewer* view) {
    if (gLevelSettings->mpCurrentRenderParams->mBloomEnabled) {
        u8 dither = gGraphicsState.mDither;
        setDither(0);
        bloomRender(&gBloomEffect, view);
        setDither(dither);
    }
}

// the filter passes bloomCopyBlurFilterPasses hands out: 1 for render key 0, 2 for keys 1-6. 13 objects, not an array.
sBloomBlurDesc sBloomBlurKey0 = {4, 1, 0.20408162f, {{1.2307693f, 1.3333334f, 0.18877551f}, {-1.2307693f, -1.3333334f, 0.18877551f}, {-1.3333334f, 1.2307693f, 0.18877551f}, {1.3333334f, -1.2307693f, 0.18877551f}}};
sBloomBlurDesc sBloomBlurKey1X = {2, 1, 0.4314f, {{1.15f, 0.0f, 0.2843f}, {-1.15f, 0.0f, 0.2843f}}};
sBloomBlurDesc sBloomBlurKey1Y = {2, 0, 0.4314f, {{0.0f, 1.15f, 0.2843f}, {0.0f, -1.15f, 0.2843f}}};
sBloomBlurDesc sBloomBlurKey2X = {4, 0, 0.0f, {{0.6185f, 0.0f, 0.3389f}, {2.3135f, 0.0f, 0.1611f}, {-0.6185f, 0.0f, 0.3389f}, {-2.3135f, 0.0f, 0.1611f}}};
sBloomBlurDesc sBloomBlurKey2Y = {4, 0, 0.0f, {{0.0f, 0.6185f, 0.3389f}, {0.0f, 2.3135f, 0.1611f}, {0.0f, -0.6185f, 0.3389f}, {0.0f, -2.3135f, 0.1611f}}};
sBloomBlurDesc sBloomBlurKey3X = {4, 1, 0.251f, {{1.36f, 0.0f, 0.3186f}, {-1.36f, 0.0f, 0.3186f}, {3.5f, 0.0f, 0.0559f}, {-3.5f, 0.0f, 0.0559f}}};
sBloomBlurDesc sBloomBlurKey3Y = {4, 0, 0.251f, {{0.0f, 1.36f, 0.3186f}, {0.0f, -1.36f, 0.3186f}, {0.0f, 3.5f, 0.0559f}, {0.0f, -3.5f, 0.0559f}}};
sBloomBlurDesc sBloomBlurKey4X = {6, 0, 0.0f, {{0.647f, 0.0f, 0.2357f}, {2.3892f, 0.0f, 0.1922f}, {4.4175f, 0.0f, 0.0721f}, {-4.4175f, 0.0f, 0.0721f}, {-2.3892f, 0.0f, 0.1922f}, {-0.647f, 0.0f, 0.2357f}}};
sBloomBlurDesc sBloomBlurKey4Y = {6, 0, 0.0f, {{0.0f, 0.647f, 0.2357f}, {0.0f, 2.3892f, 0.1922f}, {0.0f, 4.4175f, 0.0721f}, {0.0f, -4.4175f, 0.0721f}, {0.0f, -2.3892f, 0.1922f}, {0.0f, -0.647f, 0.2357f}}};
sBloomBlurDesc sBloomBlurKey5X = {6, 1, 0.135f, {{1.4471f, 0.0f, 0.2431f}, {3.3865f, 0.0f, 0.1335f}, {5.458f, 0.0f, 0.0559f}, {-1.4471f, 0.0f, 0.2431f}, {-3.3865f, 0.0f, 0.1335f}, {-5.458f, 0.0f, 0.0559f}}};
sBloomBlurDesc sBloomBlurKey5Y = {6, 0, 0.135f, {{0.0f, 1.4471f, 0.2431f}, {0.0f, 3.3865f, 0.1335f}, {0.0f, 5.458f, 0.0559f}, {0.0f, -1.4471f, 0.2431f}, {0.0f, -3.3865f, 0.1335f}, {0.0f, -5.458f, 0.0559f}}};
sBloomBlurDesc sBloomBlurKey6X = {8, 0, 0.0f, {{0.6637f, 0.0f, 0.1772f}, {2.4338f, 0.0f, 0.1805f}, {4.4248f, 0.0f, 0.1017f}, {6.5f, 0.0f, 0.0406f}, {-0.6637f, 0.0f, 0.1772f}, {-2.4338f, 0.0f, 0.1805f}, {-4.4248f, 0.0f, 0.1017f}, {-6.5f, 0.0f, 0.0406f}}};
sBloomBlurDesc sBloomBlurKey6Y = {8, 0, 0.0f, {{0.0f, 0.6637f, 0.1772f}, {0.0f, 2.4338f, 0.1805f}, {0.0f, 4.4248f, 0.1017f}, {0.0f, 6.5f, 0.0406f}, {0.0f, -0.6637f, 0.1772f}, {0.0f, -2.4338f, 0.1805f}, {0.0f, -4.4248f, 0.1017f}, {0.0f, -6.5f, 0.0406f}}};

// the descriptions for a render key, copied into items; how many
extern "C" u32 bloomCopyBlurFilterPasses(cBloomEffect* self, sBloomBlurDesc* items, u32 key) {
    switch (key) {
    case 0:
        items[0] = sBloomBlurKey0;
        return 1;
    case 1:
        items[0] = sBloomBlurKey1X;
        items[1] = sBloomBlurKey1Y;
        return 2;
    case 2:
        items[0] = sBloomBlurKey2X;
        items[1] = sBloomBlurKey2Y;
        return 2;
    case 3:
        items[0] = sBloomBlurKey3X;
        items[1] = sBloomBlurKey3Y;
        return 2;
    case 4:
        items[0] = sBloomBlurKey4X;
        items[1] = sBloomBlurKey4Y;
        return 2;
    case 5:
        items[0] = sBloomBlurKey5X;
        items[1] = sBloomBlurKey5Y;
        return 2;
    case 6:
        items[0] = sBloomBlurKey6X;
        items[1] = sBloomBlurKey6Y;
        return 2;
    }
    return 0;
}

extern "C" sTexture* frameCopySlotForWholeViewFull(cBloomEffect* self) {
    return frameCopySlotForWholeView(gGame.mpWorldRenderer, (u32)self, 0, 6, -1, 3, 0, 0);
}

extern "C" sTexture* frameCopySlotForWholeViewHalvedPalette(cBloomEffect* self) {
    return frameCopySlotForWholeView(gGame.mpWorldRenderer, (u32)self, 1, 9, 1, 0, gBloomRamp, 0x100);
}

extern "C" sTexture* frameCopySlotQuarterSizeAtViewOffset(cBloomEffect* self) {
    return frameCopySlotAtViewOffset(gGame.mpWorldRenderer, (u32)self, 10, 120, self->mWidth / 4, self->mHeight / 4, 1, 6, -1, 3, 0, 0);
}

// copies the frame, its bright parts through the ramp and a quarter-size copy, blurs that by the entries,
// and draws the result over the frame
extern "C" void bloomRender(cBloomEffect* self, cViewer* view) {
    sTexture* frame = frameCopySlotForWholeViewFull(self);
    if (frame) {
        self->mWidth = frame->mWidth;
        self->mHeight = frame->mHeight;
        sTexture* bright = frameCopySlotForWholeViewHalvedPalette(self);
        if (!bright) {
            gameReleaseTextureSlots(self, frame, 0, 0);
            return;
        }
        textureSetFilters(bright, 1, 1);
        textureSetFilters(frame, 1, 1);
        bloomDrawBrightQuarter(self, bright, frame);
        f32 modulate = gLevelSettings->mpCurrentRenderParams->mBloomModulateFactor;
        bool visible = modulate >= 0.003921569f;
        sTexture* blurred = frameCopySlotQuarterSizeAtViewOffset(self);
        if (!blurred) {
            gameReleaseTextureSlots(self, frame, bright, 0);
            return;
        }
        textureSetFilters(blurred, 1, 1);
        entriesRebuildIfRenderKeyChanged(self, blurred);
        for (u32 i = 0; i < self->mCount; i++) {
            blurred = bloomBlurPass(self, blurred, &self->mEntries[i]);
        }
        textureSetFilters(frame, 0, 0);
        if (!visible || !gBloomUseMask) {
            bloomComposite(self, frame, blurred, bright, modulate);
        } else {
            bloomCompositeThroughMask(self, frame, blurred, bright, modulate);
        }
        textureSetFilters(frame, 1, 1);
        gameReleaseTextureSlots(self, frame, blurred, bright);
    }
}

extern "C" void entriesRebuildIfRenderKeyChanged(cBloomEffect* self, const sTexture* source) {
    sBloomBlurDesc items[2];
    int key = gLevelSettings->mpCurrentRenderParams->mBloomBlurFilter;
    if (self->mBlurFilter != key) {
        self->mBlurFilter = key;
        self->mCount = bloomCopyBlurFilterPasses(self, items, key);
        for (u32 i = 0; i < self->mCount; i++) {
            entryBuildFromBlur(self, &self->mEntries[i], &items[i], source->mWidth, source->mHeight);
        }
    }
}

extern "C" void gameReleaseTextureSlots(cBloomEffect* self, sTexture* first, sTexture* third, sTexture* second) {
    if (first) {
        frameCopyReleaseSlot(gGame.mpWorldRenderer, first, (int)self);
    }
    if (second) {
        frameCopyReleaseSlot(gGame.mpWorldRenderer, second, (int)self);
    }
    if (third) {
        frameCopyReleaseSlot(gGame.mpWorldRenderer, third, (int)self);
    }
}

// the larger of two floats
static inline f32 maxOf(const f32& a, const f32& b) {
    return a >= b ? a : b;
}

// the smaller of two floats
static inline f32 minOf(const f32& a, const f32& b) {
    return a >= b ? b : a;
}

// the texture matrix's x offset
static inline void setTexOffsetX(const f32& offset) {
    gBloomCompositeTexMtx.mMtx[0][3] = offset;
}

// draws the frame darkened by the modulate factor over the blurred copy, with the bright copy as a mask
// when there is one and the frame is not fully lit, and the tint stages (bloomSetTintStages) when the tint is on
// the colour is an 8-byte stack object after the vectors (the u64 union)
extern "C" void bloomComposite(cBloomEffect* self, sTexture* frame, sTexture* blurred, sTexture* bright, f32 modulate) {
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(4);
    f32 scaled = 255.0f * (1.0f - modulate) + 0.5f;
    int width = self->mWidth;
    int height = self->mHeight;
    cRenderParams* params = gLevelSettings->getCurrentRenderParams();
    u32 level = (u8)minOf(maxOf(0.0f, scaled), 255.0f);             // u32: a named local
    union { sU8Color c; u64 pad; } colour;
    colour.c = sU8ColorInit(level, level, level, params->mBloomAlpha);
    sVec2 uvBottomRight;
    sVec2 uvTopLeft;
    sVec2 bottomRight;
    sVec2 topLeft;
    topLeft.x = videoScreenXToLayoutX(0.0f);
    topLeft.y = 0.0f;
    bottomRight.x = videoScreenXToLayoutX(width);
    bottomRight.y = height;
    uvTopLeft.x = uvTopLeft.y = 0.0f;
    uvBottomRight.x = frame->getWidth();
    uvBottomRight.y = frame->getHeight();
    setTexture(0, frame);
    setTexture(1, blurred);
    gBloomCompositeTexMtx.mMtx[0][0] = gBloomCompositeTexMtx.mMtx[1][1] = 1.0f;
    gBloomCompositeTexMtx.mMtx[0][1] = gBloomCompositeTexMtx.mMtx[1][0] = gBloomCompositeTexMtx.mMtx[0][2] = gBloomCompositeTexMtx.mMtx[1][2] =
        gBloomCompositeTexMtx.mMtx[1][3] = 0.0f;
    setTexOffsetX(-0.01f);
    gBloomCompositeTexMtx.mId = GX_TEXMTX9;
    gBloomCompositeTexMtx.mType = GX_MTX_2x4;
    GXLoadTexMtxImm(gBloomCompositeTexMtx.mMtx, GX_TEXMTX9, GX_MTX_2x4);
    bool masked = false;
    if (bright && level < 255) {
        masked = true;
    }
    bool tinted = params->mTintBlendFactor > 0.002f;
    if (!masked) {
        setNumTexGens(2);
        u8 stages = 2;
        int stage = 1;
        setTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        setTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        if (!tinted) {
            setTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_ZERO);
            setTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        } else {
            bloomSetTintStages(self, 0);
            stage = 3;
            stages = 4;
        }
        setNumTevStages(stages);
        setTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX9, GX_FALSE, GX_PTIDENTITY);
        setTevOrder(stage, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
        setTevColorIn(stage, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASA, GX_CC_CPREV);
        setTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        setTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    } else {
        setTexture(2, bright);
        int stage = 0;
        if (!tinted) {
            setTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            setTevOrder(GX_TEVSTAGE2, GX_TEXCOORD2, GX_TEXMAP0, GX_COLOR0A0);
        } else {
            bloomSetTintStages(self, 1);
            stage = 3;
        }
        setTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        setTevOrder(stage, GX_TEXCOORD0, GX_TEXMAP2, GX_COLOR0A0);
        setTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX9, GX_FALSE, GX_PTIDENTITY);
        setTevOrder(stage + 1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
        setNumTexGens(3);
        setNumTevStages(3);
        setTevAlphaIn(stage + 2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setTevAlphaOp(stage + 2, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        setTevColorIn(stage, GX_CC_TEXC, GX_CC_ZERO, GX_CC_RASC, GX_CC_ZERO);
        setTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        setTevColorIn(stage + 1, GX_CC_TEXC, GX_CC_ZERO, GX_CC_CPREV, GX_CC_ZERO);
        setTevColorOp(stage + 1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        u32 last = GX_CC_TEXC;
        if (tinted) {
            last = GX_CC_C0;
        }
        setTevColorIn(stage + 2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASA, last);
        setTevColorOp(stage + 2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    draw2dTexturedBoxFloats(&topLeft, &bottomRight, gDrawLayerCount - 1, &uvTopLeft, &uvBottomRight, &colour.c);
    if (tinted) {
        setTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        setTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
}

// the channel clamps: clampByNamedDifferences with the bounds as arguments
// the tint stages 0-2 in front of the composite: the frame grey through swap tables, scaled by the tint
// colour and the overbright factor, blended by the tint factor; stage 2 writes outReg
extern "C" void bloomSetTintStages(cBloomEffect* self, u16 outReg) {
    cRenderParams* params = gLevelSettings->mpCurrentRenderParams;
    f32 blend = params->mTintBlendFactor;
    f32 overbright = params->mTintOverbrightFactor;
    sU8Color* tint = &params->mTintColour;
    setTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    setTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    setTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    setTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    setTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevSwapTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_GREEN);
    setTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP2);
    f32 scale = 0.31f * blend * overbright;
    f32 strength = 255.0f * (blend * overbright);
    GXColor colour;
    colour.r = clampByNamedDifferences(scale * tint->r, 0.0f, 255.0f);
    colour.g = clampByNamedDifferences(scale * tint->g, 0.0f, 255.0f);
    colour.b = clampByNamedDifferences(scale * tint->b, 0.0f, 255.0f);
    colour.a = clampByNamedDifferences(0.59f * strength, 0.0f, 255.0f);
    setTevKColorRef(GX_KCOLOR2, colour);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K2);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K2_A);
    setTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    setTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    setTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevSwapTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_BLUE);
    setTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP3);
    GXColor fade;
    u8 grey = clampByNamedDifferences(255.0f * (1.0f - blend), 0.0f, 255.0f);   // the fade's grey level
    fade.r = grey;
    fade.g = grey;
    fade.b = grey;
    fade.a = clampByNamedDifferences(0.1f * strength, 0.0f, 255.0f);
    setTevKColorRef(GX_KCOLOR3, fade);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K3);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K3_A);
    setTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_APREV, GX_CC_KONST, GX_CC_CPREV);
    setTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, outReg);
    setTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, outReg);
    setTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    setTevKColor(GX_KCOLOR1, *(GXColor*)tint);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE2, GX_TEV_KASEL_K1_A);
}

// the composite without the tint: the frame through the bright mask over the blurred copy, faded by
// the bloom alpha and the modulate factor
extern "C" void bloomCompositeThroughMask(cBloomEffect* self, sTexture* frame, sTexture* blurred, sTexture* bright, f32 modulate) {
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(4);
    u16 width = self->mWidth;
    u16 height = self->mHeight;
    sVec2 topLeft;
    sVec2 bottomRight;
    sShort2 origin = {0, 0};
    u16 uvTopLeft[2];
    u16 uvBottomRight[2];
    sU8Color colour;
    topLeft.x = videoScreenXToLayoutX(origin.x);
    topLeft.y = origin.y;
    bottomRight.x = videoScreenXToLayoutX((s16)width);
    bottomRight.y = (s16)height;
    f32 scaled = 255.0f * (1.0f - modulate) + 0.5f;
    uvTopLeft[0] = 0;
    uvTopLeft[1] = 0;
    uvBottomRight[0] = bright->mWidth;
    uvBottomRight[1] = bright->mHeight;
    u8 alpha = gLevelSettings->mpCurrentRenderParams->mBloomAlpha;
    colour.r = alpha;
    colour.g = alpha;
    colour.b = alpha;
    colour.a = minOf(maxOf(0.0f, scaled), 255.0f);
    setTexture(2, frame);
    setTexture(1, blurred);
    setTexture(0, bright);
    setNumTexGens(3);
    setTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    setTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    setTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE2, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR0A0);
    setTevDirect(GX_TEVSTAGE0);
    setNumIndStages(0);
    setNumTevStages(3);
    setTevColorIn(GX_TEVSTAGE0, GX_CC_TEXC, GX_CC_ZERO, GX_CC_RASA, GX_CC_ZERO);
    setTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_ZERO, GX_CA_RASA, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevDirect(GX_TEVSTAGE1);
    setTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    setTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_ZERO, GX_CC_CPREV, GX_CC_ZERO);
    setTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    setTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_TEXC);
    setTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    draw2dTexturedBox(&topLeft, &bottomRight, gDrawLayerCount - 1, uvTopLeft, uvBottomRight, &colour);
}

// draws the bright copy over the frame at quarter size, at (10, 120), with the frame's alpha
// the colour is an 8-byte stack object after the vectors: a union with a u64, assigned from the constructed colour
extern "C" void bloomDrawBrightQuarter(cBloomEffect* self, sTexture* bright, sTexture* frame) {
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(4);
    u16 width = self->mWidth / 4;
    u16 height = self->mHeight / 4;
    union { sU8Color c; u64 pad; } colour;
    colour.c = sU8ColorInit(0xFF, 0xFF, 0xFF, 0xFF);
    sVec2 uvBottomRight;
    sVec2 uvTopLeft;
    sVec2 bottomRight;
    sVec2 topLeft;
    topLeft.x = videoScreenXToLayoutX(10.0f);
    topLeft.y = 120.0f;
    bottomRight.x = videoScreenXToLayoutX(width + 10);
    bottomRight.y = height + 120;
    uvTopLeft.x = uvTopLeft.y = 0.0f;
    uvBottomRight.x = bright->getWidth();
    uvBottomRight.y = bright->getHeight();
    setTexture(0, bright);
    setTexture(1, frame);
    setNumTexGens(2);
    setTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    setTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    setTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    setTevDirect(GX_TEVSTAGE0);
    setNumIndStages(0);
    setNumTevStages(2);
    setTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    setTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
    setTevDirect(GX_TEVSTAGE1);
    setTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    setTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
    setTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    draw2dTexturedBoxFloats(&topLeft, &bottomRight, gDrawLayerCount - 1, &uvTopLeft, &uvBottomRight, &colour.c);
}

// one pass of the blur: draws the source at (330, 120) through the entry's set-up and copies the result
// back in its place
// the colour is an 8-byte stack object after the vectors: a union with a u64, assigned from the constructed colour
extern "C" sTexture* bloomBlurPass(cBloomEffect* self, sTexture* source, sBloomPass* entry) {
    u16 height;
    u16 width = source->mWidth;
    height = source->mHeight;
    union { sU8Color c; u64 pad; } colour;
    colour.c = sU8ColorInit(0xFF, 0xFF, 0xFF, entry->mAlpha);
    sVec2 uvBottomRight;
    sVec2 uvTopLeft;
    sVec2 bottomRight;
    sVec2 topLeft;
    topLeft.x = videoScreenXToLayoutX(330.0f);
    topLeft.y = 120.0f;
    bottomRight.x = videoScreenXToLayoutX(width + 330);
    bottomRight.y = height + 120;
    uvTopLeft.x = uvTopLeft.y = 0.0f;
    uvBottomRight.x = source->getWidth();
    uvBottomRight.y = source->getHeight();
    setTexture(0, source);
    entryApplyGXState(entry);
    draw2dTexturedBoxFloats(&topLeft, &bottomRight, gDrawLayerCount - 1, &uvTopLeft, &uvBottomRight, &colour.c);
    frameCopyReleaseSlot(gGame.mpWorldRenderer, source, (int)self);
    return frameCopySlotAtViewOffset(gGame.mpWorldRenderer, (u32)self, 330, 120, width, height, 0, 6, -1, 3, 0, 0);
}

static inline void entryApplyTexGens(const sBloomPass* entry) {
    for (int i = 0; i < entry->mNumTexGens; i++) {
        setTexCoordGen(i, entry->mTexGens[i].mType, entry->mTexGens[i].mSource, entry->mTexGens[i].mMatrix, 0, 0x7D);
    }
}

static inline void entryApplyStages(const sBloomPass* entry) {
    for (int i = 0; i < entry->mNumTevStages; i++) {
        setTevOrder(i, entry->mStages[i].mTexCoord, entry->mStages[i].mTexMap, entry->mStages[i].mChannel);
        GXSetTevKColorSel((GXTevStageID)i, (GXTevKColorSel)entry->mStages[i].mKColorSel);
        setTevColorIn(i, entry->mStages[i].mColorIn[0], entry->mStages[i].mColorIn[1], entry->mStages[i].mColorIn[2],
                      entry->mStages[i].mColorIn[3]);
        setTevColorOp(i, entry->mStages[i].mColorOp, entry->mStages[i].mColorBias, entry->mStages[i].mColorScale,
                      entry->mStages[i].mColorClamp, entry->mStages[i].mColorReg);
        setTevAlphaIn(i, entry->mStages[i].mAlphaIn[0], entry->mStages[i].mAlphaIn[1], entry->mStages[i].mAlphaIn[2],
                      entry->mStages[i].mAlphaIn[3]);
        setTevAlphaOp(i, entry->mStages[i].mAlphaOp, entry->mStages[i].mAlphaBias, entry->mStages[i].mAlphaScale,
                      entry->mStages[i].mAlphaClamp, entry->mStages[i].mAlphaReg);
    }
}

static inline void entryApplyTexMatrices(const sBloomPass* entry) {
    for (int i = 0; i < entry->mNumTexMtx; i++) {
        GXLoadTexMtxImm(entry->mTexMtx[i].mMatrix, entry->mTexMtx[i].mId, (GXMtxType)entry->mTexMtx[i].mType);
    }
}

// applies an entry's set-up through the GX state cache: the stage and coordinate counts, the coordinate
// generations, per stage its order, constant colour selection, colour and alpha inputs and operations, the texture
// matrices, the three constant colours and the blend mode
void entryApplyGXState(const sBloomPass* entry) {
    setNumTevStages(entry->mNumTevStages);
    setNumTexGens(entry->mNumTexGens);
    entryApplyTexGens(entry);
    entryApplyStages(entry);
    entryApplyTexMatrices(entry);
    setTevKColor(0, entry->mKColor[0]);
    setTevKColor(1, entry->mKColor[1]);
    setTevKColor(2, entry->mKColor[2]);
    drawStateSetBlendMode(entry->mBlendMode);
}

#pragma push
#pragma explicit_zero_data on
f32 sBloomPassAlphaMin = 0.0f;                        // 0: the pass alpha's range
f32 sBloomPassAlphaMax = 255.0f;
f32 sBloomTapWeightMax = 255.0f;                      // 255: a tap's constant's range
f32 sBloomTapWeightMin = 0.0f;
u32 sBloomMinScaleShift = 0x1;                         // 1: the fewest halvings a tap's scale keeps
#pragma pop

// m set to the 2 x 4 translation by (x, y)
static inline void setTranslation2x4(f32 (*m)[4], f32 x, f32 y) {
    m[1][1] = 1.0f;
    m[0][0] = 1.0f;
    m[0][3] = x;
    m[1][3] = y;
    m[1][0] = 0.0f;
    m[0][1] = 0.0f;
    m[1][2] = 0.0f;
    m[0][2] = 0.0f;
}

// the konst colour channel a stage's weight goes in: four stages per colour, r g b a
static inline u8* konstChannel(sBloomPass* entry, int stage) {
    switch (stage & 3) {
    case 0:
        return &entry->mKColor[stage >> 2].r;
    case 1:
        return &entry->mKColor[stage >> 2].g;
    case 2:
        return &entry->mKColor[stage >> 2].b;
    case 3:
        return &entry->mKColor[stage >> 2].a;
    default:
        return &entry->mKColor[stage >> 2].a;
    }
}

// builds an entry from a blur description: the taps sorted by weight, one stage per tap (its texture at the
// tap's offset, times the tap's weight in a constant colour channel, scaled by a power of two the stage halves away when
// the weights ahead would overflow; the first stage replaces, the others add), the alpha from the description's level
// and, when the description keeps the frame, one stage more adding it; the last stage clamps
void entryBuildFromBlur(cBloomEffect* self, sBloomPass* entry, const sBloomBlurDesc* item, u16 width, u16 height) {
    u32 count = item->mCount;
    u8 keep = item->mbCentreTapStage;
    u32 stages = count + keep;
    entry->mAlpha = 0xFF;
    f32 level = 255.0f * item->mCentreWeight + 0.5f;
    level = (sBloomPassAlphaMin - level >= 0.0f) ? sBloomPassAlphaMin : level;
    level = (level - sBloomPassAlphaMax >= 0.0f) ? sBloomPassAlphaMax : level;
    u8 alpha = level;
    if (!item->mbCentreTapStage && alpha) {
        entry->mAlpha = 0xFF - alpha;
        entry->mBlendMode = 1;
    } else {
        entry->mAlpha = alpha;
        entry->mBlendMode = 4;
    }
    sBloomBlurDesc sorted = *item;
    qsort(sorted.mTaps, item->mCount, sizeof(sBloomBlurTap), (int (*)(const void*, const void*))qsortCompareRecordsByFloatAt8);
    f32 du = 1.0f / width;
    f32 dv = 1.0f / height;
    entry->mNumTexMtx = sorted.mCount;
    u32 shift = minByValue<u8>(sorted.mCount, 4);
    u32 scale = 1 << shift;
    u32 ahead = minByValue<u32>(shift - 1, sorted.mCount - 1);
    for (u32 j = 0; j <= ahead; j++) {
        while ((scale >> j) != 0 && sorted.mTaps[j].mWeight > 1.0f / (scale >> j)) {
            scale >>= 1;
            shift--;
        }
    }
    u32 i;
    u32 texMtx;
    for (i = 0, texMtx = GX_TEXMTX0; i < sorted.mCount; i++, texMtx += 3) {
        f32 x = du * sorted.mTaps[i].mOffsetX;
        f32 y = dv * sorted.mTaps[i].mOffsetY;
        f32 (*m)[4] = entry->mTexMtx[i].mMatrix;
        setTranslation2x4(m, x, y);
        entry->mTexMtx[i].mId = texMtx;
        entry->mTexMtx[i].mType = GX_MTX_2x4;
        entry->mTexGens[i].mType = GX_TG_MTX2x4;
        entry->mTexGens[i].mSource = GX_TG_TEX0;
        entry->mTexGens[i].mMatrix = texMtx;
        entry->mStages[i].mTexCoord = i;
        entry->mStages[i].mTexMap = 0;
        entry->mStages[i].mChannel = GX_COLOR0A0;
        entry->mStages[i].mKColorSel = GX_TEV_KCSEL_K0_R + (i >> 2) + (i & 3) * 4;
        entry->mStages[i].mColorIn[0] = GX_CC_ZERO;
        entry->mStages[i].mColorIn[1] = GX_CC_TEXC;
        entry->mStages[i].mColorIn[2] = GX_CC_KONST;
        entry->mStages[i].mColorIn[3] = i == 0 ? GX_CC_ZERO : GX_CC_CPREV;
        entry->mStages[i].mAlphaIn[0] = GX_CA_ZERO;
        entry->mStages[i].mAlphaIn[1] = GX_CA_ZERO;
        entry->mStages[i].mAlphaIn[2] = GX_CA_ZERO;
        entry->mStages[i].mAlphaIn[3] = GX_CA_ZERO;
        entry->mStages[i].mAlphaOp = 0;
        entry->mStages[i].mAlphaBias = 0;
        entry->mStages[i].mAlphaScale = 0;
        entry->mStages[i].mAlphaClamp = 0;
        entry->mStages[i].mAlphaReg = 0;
        u8* konst = konstChannel(entry, i);
        f32 weight = 255.0f * ((f32)scale * sorted.mTaps[i].mWeight);
        weight = (sBloomTapWeightMax - weight >= 0.0f) ? weight : sBloomTapWeightMax;
        weight = (weight - sBloomTapWeightMin >= 0.0f) ? weight : sBloomTapWeightMin;
        *konst = weight;
        u32 further = sorted.mCount - i - 1;
        u32 most = maxOf(shift, sBloomMinScaleShift) - 1;
        if (most < further) {
            further = most;
        }
        bool halved = false;
        for (u32 j = 1; j <= further; j++) {
            if (sorted.mTaps[i + j].mWeight > 1.0f / (scale >> (j - 1))) {
                scale >>= 1;
                halved = true;
                shift--;
            }
        }
        if (i >= sorted.mCount - shift) {
            scale >>= 1;
            halved = true;
            shift--;
        }
        u8 last = stages - 1 == i;
        if (halved) {
            entry->mStages[i].mColorOp = 0;
            entry->mStages[i].mColorBias = 0;
            entry->mStages[i].mColorScale = GX_CS_DIVIDE_2;
            entry->mStages[i].mColorClamp = last;
            entry->mStages[i].mColorReg = 0;
        } else {
            entry->mStages[i].mColorOp = 0;
            entry->mStages[i].mColorBias = 0;
            entry->mStages[i].mColorScale = 0;
            entry->mStages[i].mColorClamp = last;
            entry->mStages[i].mColorReg = 0;
        }
    }
    if (item->mbCentreTapStage) {
        sBloomPassTevStage& stage = entry->mStages[sorted.mCount];
        stage.mColorOp = 0;
        stage.mColorBias = 0;
        stage.mColorScale = 0;
        stage.mColorClamp = 1;
        stage.mColorReg = 0;
        u32 id = GX_TEXMTX0 + sorted.mCount * 3;
        f32 (*m)[4] = entry->mTexMtx[sorted.mCount].mMatrix;
        setTranslation2x4(m, 0.0f, 0.0f);
        entry->mTexMtx[sorted.mCount].mId = id;
        entry->mTexMtx[sorted.mCount].mType = GX_MTX_2x4;
        entry->mTexGens[sorted.mCount].mType = GX_TG_MTX2x4;
        entry->mTexGens[sorted.mCount].mSource = GX_TG_TEX0;
        entry->mTexGens[sorted.mCount].mMatrix = id;
        stage.mTexCoord = sorted.mCount;
        stage.mTexMap = 0;
        stage.mChannel = GX_COLOR0A0;
        stage.mColorIn[0] = GX_CC_ZERO;
        stage.mColorIn[1] = GX_CC_TEXC;
        stage.mColorIn[2] = GX_CC_RASA;
        stage.mColorIn[3] = GX_CC_CPREV;
    }
    entry->mStages[stages - 1].mAlphaIn[0] = GX_CA_ZERO;
    entry->mStages[stages - 1].mAlphaIn[1] = GX_CA_ZERO;
    entry->mStages[stages - 1].mAlphaIn[2] = GX_CA_ZERO;
    entry->mStages[stages - 1].mAlphaIn[3] = GX_CA_RASA;
    entry->mStages[stages - 1].mAlphaOp = 0;
    entry->mStages[stages - 1].mAlphaBias = 0;
    entry->mStages[stages - 1].mAlphaScale = 0;
    entry->mStages[stages - 1].mAlphaClamp = 1;
    entry->mStages[stages - 1].mAlphaReg = 0;
    entry->mNumTevStages = stages;
    entry->mNumTexGens = stages;
    entry->mNumTexMtx = stages;
}

// static initialiser: the overlay
cBloomEffect gBloomEffect;
u8 gBloomRampBlock[0x220];
sTexMtxRecord gBloomCompositeTexMtx;

f32 bloomScaleByFourThirds(f32 value) {
    return value * 1.3333334f;
}
