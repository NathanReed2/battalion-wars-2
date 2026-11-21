// One of the four cover slots of a cDestroyableObject (cDestroyableObject::mCoverSlots).
#ifndef GAME_SCOVERSLOT_H
#define GAME_SCOVERSLOT_H

#include "game/sVector4.h"

class cKeptDecal;

struct sCoverSlot {
    sCoverSlot();

  void* mpReservedBy;          // the unit that reserved it, 0 when free
  void* mpOccupiedBy;          // the unit that took it (the network is told)
  sVector4 mPosition;          // the cover point's position (or its offset when it has one)
  sVector4 mDirection;
  f32 mDistance;               // length of the offset
  cKeptDecal* mpMarker;               // object with a back pointer to the destroyable object; deleted with the slot
};

#endif
