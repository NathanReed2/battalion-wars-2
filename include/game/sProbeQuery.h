// Argument block of the world query for a ray down onto a body (cGroundProbe::castRay builds it,
// cWorldObject::getRayHitHeight / sProbeBody::rayDistance reads it).
#ifndef GAME_SPROBEQUERY_H
#define GAME_SPROBEQUERY_H

#include "game/gtypes.h"

struct sProbeResult;
class cWorldObject;

struct sProbeQuery {
  sProbeResult* mpResult;
  cWorldObject* mpSkip;
  f32 mRadius;
  f32 mDistance;               // nearest hit so far, -1 for none
};

#endif
