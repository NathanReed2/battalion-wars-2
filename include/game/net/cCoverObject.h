// An element of the 2047-entry table gDestroyableObjectsById (indexed by a 16-bit id in the messages);
// each has slots of seats and its member functions in cDestroyableObject.
#ifndef GAME_CCOVEROBJECT_H
#define GAME_CCOVEROBJECT_H

#include "game/gtypes.h"
#include "game/cDestroyableMaterial.h"

class cNetObject;

class cCoverObject {
public:
    cDestroyableMaterial& part88() { return *reinterpret_cast<cDestroyableMaterial*>(reinterpret_cast<u8*>(this) + 0x88); }   // the cDestroyableMaterial base (abstract: no member)
    struct sNetSlot {
  cNetObject* mpObject;
  u8 pad_04[0x2C];
    };

  u8 pad_000[0x88];
  void* pad_088;                 // the cDestroyableMaterial base (part88())
  u8 pad_08C[0xB0];
  u16 mId;                        // the group's own id
  u8 pad_13E[0xE];
  sNetSlot mSlots[1];
};

extern cCoverObject* gDestroyableObjectsById[2047];

extern "C" {
void destroyableObjectOccupyCoverSlot(cCoverObject* group, int slot, cNetObject* object);
void destroyableObjectVacateCoverSlot(cCoverObject* group, int slot, cNetObject* object);
}

#endif
