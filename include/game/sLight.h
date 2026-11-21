// A light of the scene renderer: the SDK's light object and what is set up for it.
// cAnimationStretchBlend and cScreenCopyTarget include this header.
#ifndef GAME_SLIGHT_H
#define GAME_SLIGHT_H

#include "game/gtypes.h"
#include "revolution/GX.h"

struct sLight {
  GXLightObj mObject;
  f32 mDirection[4];                   // the light's direction (4 floats)
  GXColor mColour;
  GXColor mLoadedColour;                       // set to the light colour, as mColour
  u32 mFlags;                          // bit 0: colour changed, bit 1: position changed; the GX light is set up again and the bit cleared; the light is loaded while it is non-zero
  f32 mShininess;                          // scales the attenuation of the light's copy

    sLight();
    ~sLight();
};

extern sLight gSceneLights[2];                      // the two scene lights

#endif
