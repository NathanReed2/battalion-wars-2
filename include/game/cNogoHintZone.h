// A map zone (type 7) that tells which way to leave a no-go area: nogoZoneProjectPosition projects a position out of it.
#ifndef GAME_CNOGOHINTZONE_H
#define GAME_CNOGOHINTZONE_H

#include "game/cMapZone.h"

class cPathWorldQuery;

class cNogoHintZone : public cMapZone {
public:
    REFLECT_DECLARE(cNogoHintZone)
    cNogoHintZone();
    virtual ~cNogoHintZone();
    virtual void onLevelLoaded();                      // files the zone in the nogo list, fills mDirection
    virtual void updateZone();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  f32 mCompassBearingToExit;       // degrees
  u8 pad_7C[4];
  sVector4 mDirection;             // (sin, 0, cos, 1) of the bearing, set by onLevelLoaded
  f32 mMaxProjectionDist;
  u8 pad_94[4];
};

extern "C" bool nogoZoneProjectPosition(sVector4*, cPathWorldQuery*);      // moves a position out of the no-go zones around it

#endif
