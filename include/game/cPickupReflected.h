// The level-file object of a pickup: it makes the cPickup when the level starts and spawns / despawns it.
#ifndef GAME_CPICKUPREFLECTED_H
#define GAME_CPICKUPREFLECTED_H

#include "game/cWorldObject.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class sPickupBase;
class cPickup;

class cPickupReflected : public cWorldObject {
public:
    REFLECT_DECLARE(cPickupReflected)
    cPickupReflected();
    virtual ~cPickupReflected();
    virtual void onLevelLoaded();                              // makes the cPickup at mPosition and links it back (cPickup::mpReflected)

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  sPickupBase* mBase;
  int mState;                              // ePickupState
  cPickup* mpPickup;                       // made by onLevelLoaded; null until then
};

extern "C" {
void pickupReflectedSpawn(cPickupReflected*);
void pickupReflectedDespawn(cPickupReflected*);
}

#endif
