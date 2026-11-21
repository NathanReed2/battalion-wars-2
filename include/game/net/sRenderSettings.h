// The renderer's settings object (net/game_globals.h includes it).
#ifndef GAME_SRENDERSETTINGS_H
#define GAME_SRENDERSETTINGS_H

#include "game/gtypes.h"
#include "game/sU8Color.h"
#include "game/sVector4.h"

class cTexture;

struct sRenderSettings {
  u8 pad_000[0x1C];
  sU8Color fogColor;                         // SetFogColour
  u8 pad_020[0x108 - 0x20];
  cTexture* mpScorchTexture;                  // the scorch texture of a shape that has none
  int meGlobalLightingMode;                                // passed on by cGame
  sU8Color mSunAmbient;                       // Get/SetSunAmbientColour
  f32 mGouraudMapDiffuseScaleDark;                                // the factor of a shade below the mean (the sun's colour response)
  f32 mGouraudMapDiffuseScaleBright;                                // and above it
  f32 mGouraudMapSaturationFactor;                                // the blend the colour is given when none is passed
  sU8Color mSunDirectional;                   // Get/SetSunDirectionalColour
  sU8Color mAntiSunDirectional;               // Get/SetAntiSunDirectionalColour
  u8 pad_128[0x138 - 0x128];
  sVector4 mSunDirection;                     // Get/SetSunDirection
  sVector4 mAntiSunDirection;                 // Get/SetAntiSunDirection
  u8 pad_158[0x180 - 0x158];
  f32 mDriftRateX;                                // cBloomEffect positionAdvanceByRendererRate moves a position by it (x) and mDriftRateZ (z)
  u8 pad_184[4];
  f32 mDriftRateZ;
  u8 pad_18C[4];
  sU8Color mShadowColour;                   // unitUpdateShadow colours the unit's shadow decal with it
  f32 mShadowAlpha;                           // and scales its colour by this times the fade
  u8 pad_198[0x1C4 - 0x198];
  f32 mfTroopLowLODDrawDistanceBias;                                // cCharacter::draw / drawCarried add it to the type data's mfDrawDistLowestLODModel
  u8 pad_1C8[0x1DC - 0x1C8];
    f32 mTintBlendFactor;                       // SetRenderParamTintBlendFactor
};
extern sRenderSettings* gRenderParams;

#endif
