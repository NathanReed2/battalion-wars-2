// cRenderParams (layout in game/cRenderParams.h): reflection, construction, applying the settings to the renderer
// (fog, lights, water, skydome, views), the view-distance easing, and the unit's static initialiser with the
// property definitions.
#include "game/cRenderParams.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "game/cViewer.h"
#include "game/cSkydome.h"
#include "game/cWorld.h"
#include "game/sLight.h"
#include "game/sU8ColorInit.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/net/cGame.h"
#include "MSL/math.h"
#include "game/sSprite.h"
#include "game/cBatchArrayPool.h"
#include "game/terrainParticleCell.h"
#include "game/cWorldQuadtree.h"
#include "game/cRenderTarget.h"
#include "game/drawState.h"
#include "game/cAnimationStretchBlend.h"
#include "game/video.h"
#include "game/cNodeHierarchy.h"
#include "game/cExplosion.h"
#include "game/cAnimatedModel.h"
#include "game/cBloomEffect.h"

template <class V> static inline void negateInto(V* out, const V& in) { psNeg3(out, in); }

class cNodeHierarchy;

class cMatrix4x4;

extern sU8Color kColourByteGrey;               // default colours (engineConstants)
extern sU8Color kColourByteCyan;
extern sU8Color kColourByteYellow;
extern sU8Color kColourByteGreen;
extern sU8Color kColourByteDarkGrey;
extern sU8Color gCurrentFogColour;               // the fog colour in force
extern sU8Color gDestroyableBurntColour;               // the destroyed objects' burnt colour (cDestroyableObject)
extern u8 gObjectDistanceFadeEnabled;                     // draws the objects' fade distances
extern f32 gAlphaFadeBiasDestroyables;                    // added to the fade distance bias
extern u8 gTerrainParticlesEnabled;                     // the terrain particles are on
extern u8 gTerrainParticlesLit;                     // and lit
extern u8 gScreenEffectMode;                     // the screen effect's mode
extern f32 gVideoFrameSeconds;                    // seconds per frame
extern u32 gRetracesPerFrame;                    // frames per update
extern f32 gFrameTime;                    // one frame (1/60 s)
extern u32 gNumLocalViews;                    // number of local views (at most 2)
extern cViewer* gLocalViews[];        // the views of the local players
extern cViewer* gFullScreenView;          // the full-screen view
extern cViewer* gCurrentView;          // the view being drawn
extern cFrustum gFrusta[];              // one per local view
extern cWorld* gWorldInstance;

extern cRenderParams* volatile gRenderParams;

void cRenderParams::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cRenderParams::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cRenderParams::create(const cObjectCreateArgs* args) {
    cRenderParams* object = new (gReflectedTag, getPool()) cRenderParams;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cRenderParams::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

REFLECT_RESOLVE(cRenderParams, cEntity)

const cClassDescriptor* cRenderParams::getClass() const {
    return &sClass;
}

const cFxString* cRenderParams::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cRenderParams, cEntity)

// -v with w kept, returned by value
static inline sVector4 negated(const sVector4& v) {
    sVector4 result;
    negateInto(&result, v);
    result.w = v.w;
    result.w = v.w;
    result.w = v.w;
    return result;
}

// every member in field order
cRenderParams::cRenderParams() {
    mApplied = 0;
    mbSettingsChanged = 0;
    meScreenFilterMode = 1;
    fogColor = kColourByteGrey;
    mSkyColor = kColourByteCyan;
    alphaDistance = 450.0f;
    fogDistance = 400.0f;
    fogDistanceEnd = 0.0f;
    mMinViewDistance = 0.5f;
    FarClipPlane = 500.0f;
    mViewDistanceScale = 1.0f;
    mViewDistanceTarget = 1.0f;
    mViewDistanceRate = 0.02f;
    mfBumpSpecularFadeFactor = 0.35f;
    mbBumpSpecularFadeEnable = 1;
    mBumpTextureSize = 64;
    mObjectFadeFlags = -1;
    mfAlphaFadeBiasDestroyables = 0.0f;
    alphaDistanceFX = 200.0f;
    FarClipPlaneFX = 250.0f;
    mfVerticalDepthAlphaFogStartFX = -5.0f;
    mfVerticalDepthAlphaFogEndFX = -10.0f;
    mpWorldSkydome = 0;
    mfSkydomeSize = 100.0f;
    mbSkydomeHeightAdjust = 0;
    mfSkydomeHeightHorizonPos = 45.0f;
    mfSkydomeHeightFactorUp = 0.5f;
    mfSkydomeHeightFactorDown = 0.5f;
    mpSphericalSkyMap = 0;
    mbWaterEnabled = 1;
    mbWaterRefObjectUseSimpleShaders = 1;
    mWaterHeight = 42.5f;
    mWaterSwellFrequency = 1.0f;
    mWaterSwellAmplitude = 0.3f;
    mWaterOpacity = 0.7f;
    mWaterUVScaleV2 = 0.05f;
    mWaterBumpHeight = 128.0f;
    mWaterFresnelBiasV2 = 0.0f;
    mWaterFresnelScaleV2 = 1.0f;
    mWaterRefDistortionUVScale = 0.05f;
    mWaterRefSubDistortionScale = 0.05f;
    mWaterRefLODBias = 1.0f;
    mWaterRefTerrainDistanceScaler = 0.5f;
    mWaterRefObjectDistanceScaler = 0.5f;
    mWaterRefUnitDistanceScaler = 0.5f;
    mWaterRefEffectDistanceScaler = 0.5f;
    mWaterRefSkyDomeVisible = 1;
    mWaterRefTerrainVisible = 1;
    mWaterRefOtherObjectVisible = 1;
    mWaterRefEffectsVisible = 1;
    mShorelineNumPasses = 0;
    mShorelineDepthScale = 16.0f;
    mShorelineOpacity = 0.7f;
    mShorelineOscillationScale = 0.025f;
    mShorelineOscillationSpeed = 0.01f;
    mpShorelineTexture = 0;
    mShorelineUScaler = 0.125f;
    mShorelineUScrollSpeed = 0.0f;
    mShorelineViewDistanceScaler = 1.0f;
    mShorelineMinOscillationSizeFraction = 0.0f;
    mShorelineSlideUpLandAmount = 0.2f;
    mReticuleTexturePtr = 0;
    mpScorchTexture = 0;
    meGlobalLightingMode = 0;
    mSunAmbientColor = kColourByteYellow;
    mGouraudMapDiffuseScaleDark = 1.0f;
    mGouraudMapDiffuseScaleBright = 1.0f;
    mGouraudMapSaturationFactor = 0.0f;
    mSunDirectionalColor = kColourByteYellow;
    mAntiSunDirectionalColor = kColourByteGreen;
    mSunElevation = 1.5707964f;
    mSunRotation = 0.0f;
    mAntiSunElevation = 0.0f;
    mAntiSunRotation = 0.0f;
    mSunDirection = negated(gAxisY);
    mAntiSunDirection = negated(gOrigin);
    mSunSpecularShininess = 64.0f;
    mAntiSunSpecularShininess = 512.0f;
    mSunAntiSunSpecularStrength = 0.5f;
    mSunContrast = 0.0f;
    mTerrainLightScale = 0.5f;
    mExplosionDiffuseColor.r = 0xB5;
    mExplosionDiffuseColor.g = 0x76;
    mExplosionDiffuseColor.b = 0x35;
    mExplosionDiffuseColor.a = 0xFF;
    mDestroyableBurntDiffuseColor.r = 0x65;
    mDestroyableBurntDiffuseColor.g = 0x63;
    mDestroyableBurntDiffuseColor.b = 0x4B;
    mDestroyableBurntDiffuseColor.a = 0xFF;
    mShadowElevation = 1.5707964f;
    mShadowRotation = 0.0f;
    mShadowDirection = negated(gAxisY);
    mShadowColor = kColourByteDarkGrey;
    mShadowStrength = 0.1f;
    mShadowFadeValue = 0xFE;
    mShadowCutOffDistance = 150.0f;
    mfSceneryClusterShadowDecalViewDistance = 75.0f;
    mfSceneryClusterShadowDecalAlphaDistance = 50.0f;
    mEffectStrength = 0;
    mEffectDelay = 0;
    mEffectMode = 0;
    mbTerrainParticlesEnabled = 1;
    mfTerrainParticlesViewDistance = 30.0f;
    mfTerrainParticlesAlphaDistance = 22.0f;
    mbTerrainParticlesLit = 1;
    mfTroopLowLODDrawDistanceBias = 0.0f;
    mpTerrainParticleAnimationParams = 0;
    mBloomEnabled = 1;
    mBloomBrightnessThreshold = 0xCC;
    mBloomBrightnessSmoothness = 0x0A;
    mBloomAlpha = 0xC8;
    mBloomBlurFilter = 2;
    mBloomModulateFactor = 0.0f;
    mTintBlendFactor = 0.0f;
    mTintOverbrightFactor = 1.2f;
    mTintColour.r = 0xE0;
    mTintColour.g = 0x84;
    mTintColour.b = 0x28;
    mTintColour.a = 0xFF;
    gRenderParams = this;
}

cRenderParams::~cRenderParams() {
    gRenderParams = 0;
    if (mpWorldSkydome) {
        nodeHierarchyDelete(mpWorldSkydome, 1);
        mpWorldSkydome = 0;
    }
}

int cRenderParams::getPool() {
    return 0;
}

void cRenderParams::endCreate() {
}

static inline f32 sine(f32 angle) {
    return (f32)sin(angle);
}

static inline f32 cosine(f32 angle) {
    return (f32)cos(angle);
}

// A direction from an elevation and a rotation (radians): y up, the rotation about y from +z
static inline void directionFromAngles(sVector4* direction, const f32& elevation, const f32& rotation) {
    direction->x = sine(rotation) * cosine(-elevation);
    direction->y = sine(-elevation);
    direction->z = cosine(rotation) * cosine(-elevation);
}

// xyz scaled to length 1, zero when shorter than 1e-6
static inline void normaliseDirection(sVector4* v) {
    f32 length = psSqrtNewton(psLengthSq3(v));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
}

static inline void normaliseDirectionNewton(sVector4* v) {
    f32 length = vecLength(v);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
}

// The time of one game update: seconds per frame times frames per update
static inline f32 updateTime() {
    return gVideoFrameSeconds * (f32)gRetracesPerFrame;
}

// hands the settings to the renderer, the water, the skydome and the lights
void cRenderParams::onLevelLoaded() {
    tevExchangeColourScale(meGlobalLightingMode);
    batchArenaReset();
    cWorld* world = gWorldInstance;
    if (mpWorldSkydome) {
        world->updateModel(mpWorldSkydome);
    }
    gTerrainParticlesEnabled = mbTerrainParticlesEnabled != 0;
    particleSetViewRange(mfTerrainParticlesViewDistance);
    particleSetAlphaDistance(mfTerrainParticlesAlphaDistance);
    gTerrainParticlesLit = mbTerrainParticlesLit != 0;
    f32 viewDistance = mfTerrainParticlesViewDistance;
    if (mfTerrainParticlesAlphaDistance >= viewDistance) {
        mfTerrainParticlesAlphaDistance = viewDistance - 0.1f;
        particleSetViewRange(viewDistance);
        particleSetAlphaDistance(mfTerrainParticlesAlphaDistance);
    }
    worldSetWaterParams(world, mWaterHeight, updateTime() / mWaterSwellFrequency, mWaterSwellAmplitude,
                mWaterOpacity, mWaterUVScaleV2, mWaterBumpHeight, mWaterFresnelBiasV2, mWaterFresnelScaleV2,
                mWaterRefLODBias, mWaterRefTerrainDistanceScaler, mWaterRefObjectDistanceScaler, mWaterRefUnitDistanceScaler,
                mWaterRefEffectDistanceScaler, mWaterRefDistortionUVScale, mWaterRefSubDistortionScale,
                mShorelineDepthScale, mShorelineOpacity, mShorelineOscillationScale, mShorelineOscillationSpeed,
                mShorelineUScaler, mShorelineUScrollSpeed, mShorelineViewDistanceScaler,
                mShorelineMinOscillationSizeFraction, mShorelineSlideUpLandAmount, mWaterRefSkyDomeVisible != 0,
                mWaterRefTerrainVisible != 0, mWaterRefOtherObjectVisible != 0, mWaterRefEffectsVisible != 0,
                mShorelineNumPasses, mpShorelineTexture, mbWaterEnabled != 0);
    world->mSphericalSkyMap = (s32)mpSphericalSkyMap;

    directionFromAngles(&mShadowDirection, mShadowElevation, mShadowRotation);
    directionFromAngles(&mSunDirection, mSunElevation, mSunRotation);
    normaliseDirectionNewton(&mSunDirection);
    if (mAntiSunRotation == 0.0f && mAntiSunElevation == 0.0f) {
        sVector4 reversed = negated(mSunDirection);
        psCopyVec4(&mAntiSunDirection, &reversed);
    } else {
        directionFromAngles(&mAntiSunDirection, mAntiSunElevation, mAntiSunRotation);
        normaliseDirectionNewton(&mAntiSunDirection);
    }

    mExplosionDiffuseColor.a = 0xFF;
    explosionSetDiffuseColour(&mExplosionDiffuseColor);
    mDestroyableBurntDiffuseColor.a = 0xFF;
    gDestroyableBurntColour = mDestroyableBurntDiffuseColor;
    renderParamsApplyToViews(this);
    cSkydome* skydome = world->mpModel;
    if (skydome && skydome->mpResource) {
        objectSetSize(skydome, mfSkydomeSize);
        skydome->mbHeightAdjust = mbSkydomeHeightAdjust != 0;
        skydome->mHeightHorizonPos = mfSkydomeHeightHorizonPos;
        skydome->mHeightFactorUp = mfSkydomeHeightFactorUp;
        skydome->mHeightFactorDown = mfSkydomeHeightFactorDown;
    }
    mApplied = 1;
    gSceneLights[0].mShininess = mSunSpecularShininess;
    gSceneLights[1].mShininess = mAntiSunSpecularShininess;
    renderSetSunAntiSunSpecularStrength(mSunAntiSunSpecularStrength);
    renderSetBumpSpecularFadeEnable(mbBumpSpecularFadeEnable != 0);
    renderSetBumpSpecularFadeFactor(mfBumpSpecularFadeFactor);
    bloomBuildBrightnessRamp(mBloomBrightnessThreshold, mBloomBrightnessSmoothness);
    renderParamsApplyFadeSettings(this);
}

// A colour's red, green and blue as one word (alpha cleared), the way the light set-up compares them
static inline u32 colourRGB(const void* colour) {
    return *(const u32*)colour & 0xFFFFFF00;
}

// Whether a light's direction differs from a vector: x and y compared as one 64-bit word, then z
static inline bool directionDiffers(const f32* now, const sVector4& next) {
    if (*(const u64*)&next == *(const u64*)now && next.z == now[2]) {
        return false;
    }
    return true;
}

// A light's direction is replaced (and marked for reloading) only when it changed; through a local copy of the light, which
// keeps the light's address in one register for the compare and the copy
static inline void lightSetDirection(sLight* light, const sVector4& direction) {
    sLight* l = light;
    if (directionDiffers(l->mDirection, direction)) {
        copyVector(l->mDirection, &direction);
        l->mFlags |= 2;
    }
}

// The colour likewise, compared without its alpha
static inline void lightSetColour(sLight* light, const sU8Color& colour) {
    if (colourRGB(&colour) != colourRGB(&light->mColour)) {
        *(sU8Color*)&light->mColour = colour;
        light->mFlags |= 1;
    }
}

// The view distance factor (read before the distance it scales)
static inline f32 viewDistanceScale(const cRenderParams* params) {
    return params->mViewDistanceScale;
}

// One frame's time, likewise read first
static inline f32 frameTime() {
    return gFrameTime;
}

static inline f32 minFloat(f32 a, f32 b) {
    return a <= b ? a : b;
}

// max / min as fsel pairs on the difference
static inline f32 limitBelow(f32 value, f32 limit) {
    return (value - limit) >= 0.0f ? value : limit;
}

static inline f32 limitAbove(f32 value, f32 limit) {
    return (limit - value) >= 0.0f ? value : limit;
}

extern "C" {

// the objects' fade settings, once the parameters are applied
void renderParamsApplyFadeSettings(cRenderParams* params) {
    if (params->mApplied) {
        gObjectDistanceFadeEnabled = (params->mObjectFadeFlags & 9) != 0;
        gAlphaFadeBiasDestroyables = params->mfAlphaFadeBiasDestroyables;
    }
}

// the fog's end distance; the far clip distance when there is none or the fog starts beyond it
f32 renderParamsGetFogEnd(const cRenderParams* params) {
    f32 end = params->fogDistanceEnd * viewDistanceScale(params);
    if (end <= 0.0f || renderParamsScaledFogDistance(const_cast<cRenderParams*>(params)) >= end) {
        return renderParamsScaledFarClip(const_cast<cRenderParams*>(params));
    }
    return end;
}

f32 renderParamsGetMinViewDistance(cRenderParams* params) {
    return params->mMinViewDistance;
}

// the far clip distance
f32 renderParamsScaledFarClip(cRenderParams* params) {
    return params->FarClipPlane * viewDistanceScale(params);
}

// the fog's start distance
f32 renderParamsScaledFogDistance(cRenderParams* params) {
    return params->fogDistance * viewDistanceScale(params);
}

// the alpha fade distance
f32 renderParamsScaledAlphaDistance(cRenderParams* params) {
    return params->alphaDistance * viewDistanceScale(params);
}

static inline f32 minByDifference(f32 a, f32 b) { f32 d = b - a; return d >= 0.0f ? a : b; }
// the view distance scale to ease towards (0 .. 600 / the far clip plane) and the easing rate (0 .. 1)
void renderParamsSetViewDistanceTarget(cRenderParams* params, f32 target, f32 rate) {
    f32 maxTarget = 600.0f / params->FarClipPlane;
    params->mViewDistanceTarget = clampByOd(target, 0.0f, maxTarget);
    params->mViewDistanceRate = clampByOd(rate, 0.0f, 1.0f);
}

// the script's SetViewDistanceAdjustment; a distance up to the minimum restores the level's own
void renderParamsSetViewDistance(cRenderParams* params, f32 distance, f32 rate) {
    f32 target;
    if (distance <= params->mMinViewDistance) {
        target = 1.0f;
    } else {
        target = distance / params->FarClipPlane;
    }
    renderParamsSetViewDistanceTarget(params, target, rate);
}

// one frame of easing the view distance scale towards its target
void renderParamsUpdateViewDistance(cRenderParams* params) {
    f32 step = params->mViewDistanceTarget - params->mViewDistanceScale;
    step *= 60.0f * (params->mViewDistanceRate * frameTime());
    params->mViewDistanceScale += step;
}

// the view's fog and clip distances; while a view is being drawn, the fog colour, the lights and the
// lighting modes too
void renderParamsApplyToView(cRenderParams* params, cViewer* view) {
    view->mFogStart = renderParamsScaledFogDistance(params);
    view->mFogEnd = renderParamsGetFogEnd(params);
    view->mAlphaDistance = renderParamsScaledAlphaDistance(params);
    view->mNearClip = renderParamsGetMinViewDistance(params);
    view->mFarClip = renderParamsScaledFarClip(params);
    view->mGXFarClip = 1000.0f;
    if (*(u32*)&params->fogColor != *(u32*)&gCurrentFogColour) {
        gCurrentFogColour = params->fogColor;
        drawStateSetFogMode(-1);
    }
    if (gCurrentView) {
        lightSetColour(&gSceneLights[0], params->mSunDirectionalColor);
        lightSetDirection(&gSceneLights[0], params->mSunDirection);
        lightSetColour(&gSceneLights[1], params->mAntiSunDirectionalColor);
        lightSetDirection(&gSceneLights[1], params->mAntiSunDirection);
        u32 i;
        sLight* light = gSceneLights;
        for (i = 0; i < 2; i++) {
            if (light->mFlags) {
                lightLoadToGX(light, i);
                light->mFlags = 0;
            }
            light++;
        }
        videoSetScreenFilterMode(params->meScreenFilterMode);
        tevExchangeColourScale(params->meGlobalLightingMode);
    }
}

// The local view of a player, 0 past the views in use
static inline cViewer* localView(u32 index) {
    return index < gNumLocalViews ? gLocalViews[index] : 0;
}

// every local view (and the full-screen one) gets the settings; the local views' frusta are rebuilt
void renderParamsApplyToViews(cRenderParams* params) {
    u32 count = gNumLocalViews;
    for (u32 i = 0; i < count; i++) {
        cViewer* view = localView(i);
        if (view) {
            renderParamsApplyToView(params, view);
            f32 range[2];
            range[0] = view->mNearClip;
            range[1] = minByDifference(view->mFarClip, params->FarClipPlaneFX);
            f32 water = gWorldInstance->mWaterLevel;
            frustumBuildFromCamera(&gFrusta[i], (const cMatrix4x4*)&view->mAttach, range, view->mFovTangent, view->mbMirroredAtWater, water);
        }
    }
    if (gFullScreenView) {
        renderParamsApplyToView(params, gFullScreenView);
    }
}

// a view's fog and clip distances from the defaults
void viewSetDefaultRenderParams(cViewer* view) {
    view->mFogStart = 400.0f;
    view->mAlphaDistance = 450.0f;
    view->mNearClip = 2.0f;
    view->mFarClip = 500.0f;
    view->mFogEnd = 500.0f;
    view->mGXFarClip = 1000.0f;
    if (*(u32*)&kColourByteGrey != *(u32*)&gCurrentFogColour) {
        gCurrentFogColour = kColourByteGrey;
        drawStateSetFogMode(-1);
    }
}

void renderParamsSetEnabled(cRenderParams* params, u8 value) {
    params->mbEnabled = value;
    params->mEffectDelay = 0;
}

// two frames after a start, the screen effect is taken (not in a split-screen game)
void renderParamsUpdateScreenEffect(cRenderParams* params) {
    if (params->mEffectDelay > 2) {
        bool splitScreen = false;
        if (gGame.mNumPlayers > 1 && !gGame.mIsNetworkGame) {
            splitScreen = true;
        }
        if (!splitScreen) {
            u8 strength = params->mEffectStrength;
            u8 mode = params->mEffectMode;
            gScreenEffectMode = mode;
            if (strength) {
                renderParamsDrawFrameOverlay(strength, mode);
            }
        }
    } else {
        params->mEffectDelay++;
    }
}

void renderParamsClearScreenEffect(cRenderParams* params) {
    params->mEffectStrength = 0;
    params->mEffectDelay = 0;
}

}

// --- static initialiser: the enum types, the class's name, type list, descriptor and "Default" group, then the
// properties ---
static cEnumDescriptor sMaterialLightingMode("eMaterialLightingMode",
    cEnumValue("eMATERIAL_LIGHTMODE_MODULATE", 0) | cEnumValue("eMATERIAL_LIGHTMODE_MODULATE_2X", 1));

static cEnumDescriptor sScreenFilterMode("eScreenFilterMode",
    cEnumValue("eSCREENFILTER_NONE", 0) | cEnumValue("eSCREENFILTER_DEFLICKER", 1)
    | cEnumValue("eSCREENFILTER_DEFLICKER_MIX", 2));

static cEnumDescriptor sBloomBlurFilter("eBloomBlurFilter",
    cEnumValue("BBF_CHEAP", 0) | cEnumValue("BBF_GAUSSIAN_5", 1) | cEnumValue("BBF_GAUSSIAN_7", 2)
    | cEnumValue("BBF_GAUSSIAN_9", 3) | cEnumValue("BBF_GAUSSIAN_11", 4) | cEnumValue("BBF_GAUSSIAN_13", 5)
    | cEnumValue("BBF_GAUSSIAN_15", 6));

REFLECT_STATICS(cRenderParams, cEntity, cRenderParams::create, cTypeLink(0))

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_REGISTRAR(cRenderParamsRegistrar, sRenderParamsRegistrar)

inline cRenderParamsRegistrar::cRenderParamsRegistrar() {
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", fogColor, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eScreenFilterMode", meScreenFilterMode, 1, 4);
    static cSU8ColorPropertyDef s_skyColor("sU8Color", "skyColor",
        cRenderParams::registerProperty, offsetof(cRenderParams, mSkyColor), 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eMaterialLightingMode", meGlobalLightingMode, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mSunAmbientColor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mGouraudMapDiffuseScaleDark, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mGouraudMapDiffuseScaleBright, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mGouraudMapSaturationFactor, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mSunDirectionalColor, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mAntiSunDirectionalColor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mSunElevation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mSunRotation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mAntiSunElevation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mAntiSunRotation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mSunSpecularShininess, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mAntiSunSpecularShininess, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mSunAntiSunSpecularStrength, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mSunContrast, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mTerrainLightScale, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mExplosionDiffuseColor, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mDestroyableBurntDiffuseColor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShadowElevation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShadowRotation, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cRenderParams, "sUInt8", mShadowFadeValue, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShadowCutOffDistance, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mShadowColor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShadowStrength, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", alphaDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", fogDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", fogDistanceEnd, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", FarClipPlane, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfBumpSpecularFadeFactor, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbBumpSpecularFadeEnable, 1, 4);
    static cSUInt32PropertyDef s_miBumpGlobalIllumTextureSize("sUInt32", "miBumpGlobalIllumTextureSize",
        cRenderParams::registerProperty, offsetof(cRenderParams, mBumpTextureSize), 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfAlphaFadeBiasDestroyables, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSceneryClusterShadowDecalViewDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSceneryClusterShadowDecalAlphaDistance, 1, 4);
    static cPropertyGroup sTequilaParticleFXSettings(cFxString("TequilaParticleFXSettings"),
        cFxStringBuf("Tequila Particle FX Settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", alphaDistanceFX, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", FarClipPlaneFX, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfVerticalDepthAlphaFogStartFX, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfVerticalDepthAlphaFogEndFX, 1, 4);
    static cPropertyGroupEnd sTequilaParticleFXSettingsEnd;
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfTroopLowLODDrawDistanceBias, 1, 4);
    static cPropertyGroup sTerrainParticleSettings(cFxString("TerrainParticleSettings"),
        cFxStringBuf("Terrain Particle Settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbTerrainParticlesEnabled, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfTerrainParticlesViewDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfTerrainParticlesAlphaDistance, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbTerrainParticlesLit, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cRenderParams, "cTerrainParticleAnimationBase", mpTerrainParticleAnimationParams,
        1, 4);
    static cPropertyGroupEnd sTerrainParticleSettingsEnd;
    static cPropertyGroup sSkydomeSettings(cFxString("SkydomeSettings"),
        cFxStringBuf("Skydome Settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cNodeHierarchyResource, cRenderParams, "cNodeHierarchy", mpWorldSkydome, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSkydomeSize, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbSkydomeHeightAdjust, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSkydomeHeightHorizonPos, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSkydomeHeightFactorUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mfSkydomeHeightFactorDown, 1, 4);
    static cPropertyGroupEnd sSkydomeSettingsEnd;
    static cPropertyGroup sWaterSettings(cFxString("WaterSettings"),
        cFxStringBuf("Water Settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cTextureResource, cRenderParams, "cTexture", mpSphericalSkyMap, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbWaterEnabled, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mbWaterRefObjectUseSimpleShaders, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterHeight, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterSwellFrequency, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterSwellAmplitude, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterOpacity, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterUVScaleV2, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterBumpHeight, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterFresnelBiasV2, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterFresnelScaleV2, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefDistortionUVScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefSubDistortionScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefLODBias, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefTerrainDistanceScaler, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefObjectDistanceScaler, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mWaterRefEffectDistanceScaler, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mWaterRefSkyDomeVisible, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mWaterRefTerrainVisible, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mWaterRefOtherObjectVisible, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mWaterRefEffectsVisible, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cRenderParams, "sUInt32", mShorelineNumPasses, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineDepthScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineOpacity, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineOscillationScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineOscillationSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineMinOscillationSizeFraction, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineSlideUpLandAmount, 1, 4);
    REFLECT_PROPERTY(cTextureResource, cRenderParams, "cTexture", mpShorelineTexture, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineUScaler, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineUScrollSpeed, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mShorelineViewDistanceScaler, 1, 4);
    static cPropertyGroupEnd sWaterSettingsEnd;
    static cPropertyGroup sBloomSettings(cFxString("BloomSettings"),
        cFxStringBuf("Bloom Settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBoolean", mBloomEnabled, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cRenderParams, "sUInt8", mBloomBrightnessThreshold, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cRenderParams, "sUInt8", mBloomBrightnessSmoothness, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cRenderParams, "sUInt8", mBloomAlpha, 1, 1);
    REFLECT_PROPERTY(cEnumPropertyDef, cRenderParams, "eBloomBlurFilter", mBloomBlurFilter, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mBloomModulateFactor, 1, 4);
    static cPropertyGroupEnd sBloomSettingsEnd;
    static cPropertyGroup sPostProcessSettings(cFxString("PostProcessSettings"),
        cFxStringBuf("Post-processing filter settings"), &cRenderParams::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mTintBlendFactor, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cRenderParams, "sFloat", mTintOverbrightFactor, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cRenderParams, "sU8Color", mTintColour, 1, 4);
    static cPropertyGroupEnd sPostProcessSettingsEnd;
    REFLECT_PROPERTY(cTextureResource, cRenderParams, "cTexture", mReticuleTexturePtr, 1, 4);
    REFLECT_PROPERTY(cTextureResource, cRenderParams, "cTexture", mpScorchTexture, 1, 4);
}

cRenderParams* volatile gRenderParams;                // the render parameters in force
sU8ColorInit sUnreferencedColour(0x60, 0x60, 0xFF, 0xFF);   // only the static initialiser touches it

inline cNodeHierarchyResource::~cNodeHierarchyResource() {
}

inline cTextureResource::~cTextureResource() {
}

