// Reflected class.
// A map zone (type 5) that hurts what stands in it.
#ifndef GAME_CDAMAGEZONE_H
#define GAME_CDAMAGEZONE_H

#include "game/cMapZone.h"

class cDamageZone : public cMapZone {
public:
    REFLECT_DECLARE(cDamageZone)

    cDamageZone();
    virtual ~cDamageZone();
    virtual void onLevelLoaded();                      // (cEntity's): files the zone in the damage list, then cMapZone's, sets mZoneType 5

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  f32 mDamagePerSecond;            // SetDamageZoneDamage
  u32 mUnitsDamagedFlags;
};

#endif
