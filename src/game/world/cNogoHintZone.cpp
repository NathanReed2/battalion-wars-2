// cNogoHintZone: a map zone that points out of a no-go area; nogoZoneProjectPosition moves a position out of it with the zones around it.
#include "game/cNogoHintZone.h"
#include "game/cNogoHintZonePoolEntry.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGrowPoolLists.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cPathWorldQuery.h"
#include "game/kuju_ps.h"
#include "game/pathTileGrid.h"
#include "game/zoneProjection.h"
#include "game/sTileGridCell.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"            // zoneContainsPoint, mathSine / mathCosine
#include "game/scalar_ops.h"
#include "game/fxMath.h"

extern cNogoHintZonePoolList gNogoHintZonePoolList;            // the nogo hint zone list (cPoolListRegistry)

REFLECT_REGISTER_PROPERTY(cNogoHintZone)

REFLECT_SAVE(cNogoHintZone)

REFLECT_CREATE(cNogoHintZone)

REFLECT_ISKINDOF(cNogoHintZone, cMapZone)

REFLECT_RESOLVE(cNogoHintZone, cMapZone)

REFLECT_GET_CLASS(cNogoHintZone)

REFLECT_PROPERTIES(cNogoHintZone, cMapZone)

cNogoHintZone::cNogoHintZone()
    : mCompassBearingToExit(0.0f), mDirection(0.0f, 0.0f, 1.0f, 1.0f), mMaxProjectionDist(500.0f) {
}

cNogoHintZone::~cNogoHintZone() {
}

inline void* operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

// files the zone in the nogo hint list too, and turns the bearing into the direction
void cNogoHintZone::onLevelLoaded() {
    new (gNogoHintZonePoolList) cNogoHintZonePoolEntry(this);
    cMapZone::onLevelLoaded();
    mDirection.x = mathSine(0.017453292f * mCompassBearingToExit);
    mDirection.y = 0.0f;
    mDirection.z = mathCosine(0.017453292f * mCompassBearingToExit);
    mDirection.w = 1.0f;
    if (mZoneType != 7) {
        mZoneType = 7;
    }
    if (mFlags & 1) {
        mFlags &= ~1;
    }
}

int cNogoHintZone::getPool() {
    return 0;
}

void cNogoHintZone::endCreate() {
}

// difference-form select
static inline f32 maxOf(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

// moves the position out of the no-go area over the hint zones that hold it, as far as their reach; false
// when the position's tile does not allow it, no zone holds it, or the line out hits nothing
extern "C" bool nogoZoneProjectPosition(sVector4* position, cPathWorldQuery* query) {
    sTileRef tile;
    sTileRef hit;
    sTileRef found = pathGridGetTileAtPosition(gTileGrid, position);
    tile = found;
    if (!tile.mpTile || !(static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags & kTileNogoZoneMasks[tile.mSubTile])) {
        return false;
    }
    sVector4 direction(0.0f, 0.0f, 0.0f, 1.0f);
    f32 reach = 0.0f;
    cNogoHintZonePoolItem* item = (cNogoHintZonePoolItem*)gNogoHintZonePoolList.mRing.mpBegin;
    int count = 0;
    for (; item != (cNogoHintZonePoolItem*)gNogoHintZonePoolList.mRing.mpEnd; item = (cNogoHintZonePoolItem*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cNogoHintZone* zone = ((cNogoHintZonePoolEntry*)item)->mpObject;
        if (zoneContainsPoint(zone, position, 0.0f)) {
            count++;
            psAddVec3(&direction, &direction, &zone->mDirection);
            reach = maxByDifference(reach, zone->mMaxProjectionDist);
        }
    }
    if (count == 0) {
        return false;
    }
    f32 n = (f32)count;
    divideXyz(direction, n);
    sVector4 target = psAdd3(*position, psScale4XyFirst(direction, reach));
    sTileRef result = tileGridSearchLineForTile(gTileGrid, query, position, &target, 0.0f);
    hit = result;
    if (!hit.mpTile) {
        return false;
    }
    sTileRef key = hit;
    tileGridGetTileMiddle(gTileGrid, position, &key, 1);
    return true;
}

void cNogoHintZone::updateZone() {
}

// ---- static initialiser: name, descriptor, group, the two property definitions ----

REFLECT_STATICS(cNogoHintZone, cMapZone, cNogoHintZone::create, cTypeLink(0))

REFLECT_REGISTRAR(cNogoHintZoneRegistrar, sNogoHintZoneRegistrar)

inline cNogoHintZoneRegistrar::cNogoHintZoneRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cNogoHintZone, "sFloat32", mCompassBearingToExit, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cNogoHintZone, "sFloat32", mMaxProjectionDist, 1, 4);
}
