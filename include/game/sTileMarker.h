// The last place a unit asked the tile grid about: tileMarkerMoveTo re-applies the marker
// only when the position or the radius changed.
#ifndef GAME_STILEMARKER_H
#define GAME_STILEMARKER_H

#include "game/gtypes.h"
#include "game/sVector4.h"

// The last place an agent was asked about: its position and the circle radius in mRadius, mState 1 when applied
struct sTileMarker {
    sTileMarker() : mState(0), mPosition(gOrigin), mRadius(0.0f) {}

  int mState;
  u8 pad_04[4];
  sVector4 mPosition;
  f32 mRadius;
};

extern "C" {
void tileMarkerMoveTo(sTileMarker* cache, const sVector4* position, f32 radius);
void tileMarkerClearApplied(sTileMarker* cache);                                              // tileMarkerSetApplied(cache, 0)
void tileMarkerSetApplied(sTileMarker* cache, int state);
}

#endif
