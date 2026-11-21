// A point light (the muzzle light of cWeapon): position, colour, reach and the SDK's light object.
#ifndef GAME_SPOINTLIGHT_H
#define GAME_SPOINTLIGHT_H

#include "game/sVector4.h"
#include "revolution/GX.h"

struct sPointLight;
extern "C" void pointLightSetUp(sPointLight* light, const sVector4* position, const u8* colour, f32 range, f32 falloff);

struct sPointLight {
    // the weapon's member initialiser: the set-up runs between the members before and after it
    sPointLight(const sVector4* position, const u8* colour, f32 range, f32 falloff) {
        pointLightSetUp(this, position, colour, range, falloff);
    }
    ~sPointLight();

  sVector4 mPosition;
  GXColor mColour;
  f32 mRange;
  f32 mFalloff;
  u8 mOn;
  u8 pad_1D[3];
  GXLightObj mObject;
};

#endif
