// The level's renderer settings: fog, sun / anti-sun lights, shadows, water, skydome, bloom, tint.
// A name in quotes is the property name of a member registered under another name.
#ifndef GAME_CRENDERPARAMS_H
#define GAME_CRENDERPARAMS_H

#include "game/cEntity.h"
#include "game/gtypes.h"
#include "game/sU8Color.h"
#include "game/sVector4.h"

class cViewer;

struct cObjectCreateArgs;
class cTypeList;
class cNodeHierarchy;
class cTexture;
class cTerrainParticleAnimationBase;

class cRenderParams : public cEntity {
public:
    REFLECT_DECLARE(cRenderParams)
    static cTypeList sBaseTypes;

    cRenderParams();
    virtual ~cRenderParams();
    virtual void onLevelLoaded();                              // applies the settings

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  u8 mbEnabled;                              // renderParamsSetEnabled's argument
  u8 mApplied;                            // set by onLevelLoaded; renderParamsApplyFadeSettings does nothing before
  u8 mbSettingsChanged;
  u8 pad_017;
  int meScreenFilterMode;
  sU8Color fogColor;
  sU8Color mSkyColor;                     // "skyColor"
  f32 alphaDistance;
  f32 fogDistance;
  f32 fogDistanceEnd;
  f32 mMinViewDistance;
  f32 FarClipPlane;
  f32 mViewDistanceScale;                 // the clip and fog distances' factor, eased towards mViewDistanceTarget
  f32 mViewDistanceTarget;
  f32 mViewDistanceRate;
  f32 mfBumpSpecularFadeFactor;
  int mbBumpSpecularFadeEnable;
  u32 mBumpTextureSize;                   // "miBumpGlobalIllumTextureSize"
  u32 mObjectFadeFlags;                             // -1; bits 0 and 3 switch the objects' fade distances on
  f32 mfAlphaFadeBiasDestroyables;
  f32 alphaDistanceFX;
  f32 FarClipPlaneFX;
  f32 mfVerticalDepthAlphaFogStartFX;
  f32 mfVerticalDepthAlphaFogEndFX;
  cNodeHierarchy* mpWorldSkydome;
  f32 mfSkydomeSize;
  int mbSkydomeHeightAdjust;
  f32 mfSkydomeHeightHorizonPos;
  f32 mfSkydomeHeightFactorUp;
  f32 mfSkydomeHeightFactorDown;
  cTexture* mpSphericalSkyMap;
  int mbWaterEnabled;
  int mbWaterRefObjectUseSimpleShaders;
  f32 mWaterHeight;
  f32 mWaterSwellFrequency;
  f32 mWaterSwellAmplitude;
  f32 mWaterOpacity;
  f32 mWaterUVScaleV2;
  f32 mWaterBumpHeight;
  f32 mWaterFresnelBiasV2;
  f32 mWaterFresnelScaleV2;
    f32 mWaterRefDistortionUVScale;
  f32 mWaterRefSubDistortionScale;
  f32 mWaterRefLODBias;
  f32 mWaterRefTerrainDistanceScaler;
    f32 mWaterRefObjectDistanceScaler;
  f32 mWaterRefUnitDistanceScaler;                     // passed to the water set-up beside the other scalers
  f32 mWaterRefEffectDistanceScaler;
  int mWaterRefSkyDomeVisible;
    int mWaterRefTerrainVisible;
  int mWaterRefOtherObjectVisible;
  int mWaterRefEffectsVisible;
  u32 mShorelineNumPasses;
    f32 mShorelineDepthScale;
  f32 mShorelineOpacity;
  f32 mShorelineOscillationScale;
  f32 mShorelineOscillationSpeed;
    cTexture* mpShorelineTexture;
  f32 mShorelineUScaler;
  f32 mShorelineUScrollSpeed;
  f32 mShorelineViewDistanceScaler;
    f32 mShorelineMinOscillationSizeFraction;
  f32 mShorelineSlideUpLandAmount;
  cTexture* mReticuleTexturePtr;
  cTexture* mpScorchTexture;
  int meGlobalLightingMode;
  sU8Color mSunAmbientColor;
  f32 mGouraudMapDiffuseScaleDark;
  f32 mGouraudMapDiffuseScaleBright;
  f32 mGouraudMapSaturationFactor;
  sU8Color mSunDirectionalColor;
  sU8Color mAntiSunDirectionalColor;
  f32 mSunElevation;
  f32 mSunRotation;
  f32 mAntiSunElevation;
  f32 mAntiSunRotation;
  sVector4 mSunDirection;                 // from the elevation and rotation
  sVector4 mAntiSunDirection;             // the sun's reversed while the anti-sun's angles are both 0
  f32 mSunSpecularShininess;
  f32 mAntiSunSpecularShininess;
  f32 mSunAntiSunSpecularStrength;
  f32 mSunContrast;
  f32 mTerrainLightScale;
  sU8Color mExplosionDiffuseColor;
  sU8Color mDestroyableBurntDiffuseColor;
  f32 mShadowElevation;
  f32 mShadowRotation;
  u8 pad_17C[4];
  sVector4 mShadowDirection;              // from the shadow's elevation and rotation
  sU8Color mShadowColor;
  f32 mShadowStrength;
  u8 mShadowFadeValue;
  u8 pad_199[3];
  f32 mShadowCutOffDistance;
  f32 mfSceneryClusterShadowDecalViewDistance;
  f32 mfSceneryClusterShadowDecalAlphaDistance;
  u8 mEffectStrength;
  u8 pad_1A9[3];
    u32 mEffectDelay;                       // counts frames up to 2
  bool mEffectMode;
  u8 pad_1B1[3];
  int mbTerrainParticlesEnabled;
  f32 mfTerrainParticlesViewDistance;
    f32 mfTerrainParticlesAlphaDistance;
  int mbTerrainParticlesLit;
  f32 mfTroopLowLODDrawDistanceBias;
  cTerrainParticleAnimationBase* mpTerrainParticleAnimationParams;
    int mBloomEnabled;                            // bloomDraw draws its overlay only when it is set
  u8 mBloomBrightnessThreshold;                             // plus 0x10 it is the first argument of bloomBuildBrightnessRamp
  u8 mBloomBrightnessSmoothness;                             // the second
  u8 mBloomAlpha;
  u8 pad_1D3;
  int mBloomBlurFilter;                            // the entries are rebuilt when it changes
  f32 mBloomModulateFactor;
    f32 mTintBlendFactor;
  f32 mTintOverbrightFactor;
  sU8Color mTintColour;
};

extern "C" {
void renderParamsSetEnabled(cRenderParams*, u8);
f32 renderParamsScaledAlphaDistance(cRenderParams* params);
f32 renderParamsScaledFarClip(cRenderParams* params);
f32 renderParamsScaledFogDistance(cRenderParams* params);
void renderParamsApplyFadeSettings(cRenderParams* params);
void renderParamsApplyToViews(cRenderParams* params);
void renderParamsClearScreenEffect(cRenderParams* params);
void renderParamsApplyToView(cRenderParams* params, cViewer* view);
void renderParamsUpdateScreenEffect(cRenderParams* params);  // steps the screen effect (counts to 2, then renderParamsDrawFrameOverlay)
void viewSetDefaultRenderParams(cViewer* view);  // the same with the default parameters
void renderParamsSetViewDistance(cRenderParams* params, f32 distance, f32 rate);  // SetViewDistanceAdjustment
void renderParamsUpdateViewDistance(cRenderParams* params);
}

#endif
