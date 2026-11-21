// cProjectileDodgeMessage as its handlers read it (a projectile aimed at the unit, not only missiles): cOrder
// rolls an air vehicle on kind 0; cPadControlOrder tracks the projectile on kind 0 and drops it on kind 1.
#ifndef GAME_CPROJECTILEDODGEEVENT_H
#define GAME_CPROJECTILEDODGEEVENT_H

#include "game/gtypes.h"
#include "game/cObjectId.h"

class cProjectileDodgeEvent {
public:
  u8 pad_00[4];
  int mKind;                                  // 0 incoming, 1 lock lost
  cObjectId mProjectileId;                            // passed to controllerTrackNearestMissile / controllerOnMissileGone
  f32 mDistanceSq;                                  // the squared distance (0 for kind 1)
};

#endif
