// A zone on the map: a circle (mRadius) or an oriented box (mSize, in the matrix's frame), tested on the ground or in 3D.
#ifndef GAME_CMAPZONE_H
#define GAME_CMAPZONE_H

#include "game/cObject.h"
#include "game/cObjectCreateArgs.h"
#include "game/cMatrix4x4.h"
#include "game/sVector4.h"

class cTypeList;
struct sVector3;

class cMapZone : public cObject {
public:
    REFLECT_DECLARE(cMapZone)
    REFLECT_DECLARE_SUPER(cMapZone)

    cMapZone();
    virtual ~cMapZone();
    virtual void onLevelLoaded();                      // files the zone in the zone list
    virtual void updateZone();                      // empty; cCoastZone and cNogoHintZone override it

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  s32 mZoneType;                   // eZoneType: 2 = MISSIONBOUNDARY is the type the nearest-zone searches use
  f32 mRadius;                     // not 0: a circle of this radius around the position
  sVector4 mSize;                  // the box's extents (half of each is used), x, y and z
  u32 mFlags;                      // eZoneFlags; bit 0 ZONEFLAG_3D: test the height too
  u8 pad_34[4];
  cMatrix4x4 mMatrix;              // rows 0..2 the box axes (row 2 is the facing), row 3 the position
};

// Zone tests and searches (used by the lua bindings and the spawn code)
extern "C" {
bool zoneContainsPoint(cMapZone*, const sVector4*, f32);                      // the point is in the zone, margin added to its extents (IsInArea)
u32 zoneCountObjects(cMapZone*, u32, bool);                                  // how many objects of the kinds are in the zone (NumItemsInArea)
bool zoneNearestEdgePoint(cMapZone*, sVector4*, sVector4*, f32);           // the zone's edge point nearest to the point (shrunk by the inset) goes to the vector, its w the heading to the centre; whether the zone is wider than the inset
f32 zoneSegmentNearestPoint(cMapZone*, const sVector4*, const sVector4*, sVector4*, sVector4*);   // the point of the segment a-b nearest to p goes to the last vector; returns its distance; the zone argument is unused
cMapZone* zoneFindMissionBoundaryAround(const sVector4*, f32);                            // the mission-boundary zone around the point whose centre is nearest, or 0
cMapZone* zoneFindNearestMissionBoundary(const sVector4*, int);                              // the mission-boundary zone whose centre is nearest to the point, or 0
void zoneGetGroundExtent(cMapZone*, f32* min, f32* max);                        // the zone's extent on the ground
void zoneRandomPoint(cMapZone*, sVector3*);                                 // a random place on the rim (circle) or in the zone (box)
}

#endif
