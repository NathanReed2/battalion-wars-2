// Reflected class.
// A map zone (type 6) that tells which way the water lies: coastZoneProjectPosition projects a position onto the coast.
#ifndef GAME_CCOASTZONE_H
#define GAME_CCOASTZONE_H

#include "game/cMapZone.h"

class cPathWorldQuery;

class cCoastZone : public cMapZone {
public:
    REFLECT_DECLARE(cCoastZone)
    cCoastZone();
    virtual ~cCoastZone();
    virtual void onLevelLoaded();                      // files the zone in the coast list, fills mDirection
    virtual void updateZone();                      // (empty)

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    // member names are the registrations of (levelref: all 42 level objects save the four first)
  f32 mCompassBearingToWater;      // degrees
  u8 pad_7C[4];
  sVector4 mDirection;             // (sin, 0, cos, 1) of the bearing, set by onLevelLoaded
  f32 mMaxProjectionDist;
  f32 mExtraProjectionDistanceOntoLand;
  f32 mExtraProjectionDistanceOntoWater;
  u8 pad_9C[4];
};

extern "C" bool coastZoneProjectPosition(sVector4*, const sVector4*, cPathWorldQuery*, bool);     // moves a position onto the coast with the coast zones around it
// pathSearchMakeKeyOfQueryDestination (cPathSearch) calls it through this declaration: bool result tested by cmpwi, the flag built as 0/1

#endif
