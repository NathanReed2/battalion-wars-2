// cCoastZone: a map zone that points to the water; coastZoneProjectPosition moves a position onto the coast with the zones around it.
#include "game/cCoastZone.h"
#include "game/cZonePoolEntry.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGrowPoolLists.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cPathWorldQuery.h"
#include "game/kuju_ps.h"
#include "game/pathTileGrid.h"
#include "game/zoneProjection.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"            // zoneContainsPoint, mathSine / mathCosine
#include "game/scalar_ops.h"
#include "game/fxMath.h"

extern cCoastZonePoolList gCoastZonePoolList;            // the coast zone list (cPoolListRegistry)

REFLECT_REGISTER_PROPERTY(cCoastZone)

REFLECT_SAVE(cCoastZone)

REFLECT_CREATE(cCoastZone)

REFLECT_ISKINDOF(cCoastZone, cMapZone)

REFLECT_RESOLVE(cCoastZone, cMapZone)

REFLECT_GET_CLASS(cCoastZone)

REFLECT_PROPERTIES(cCoastZone, cMapZone)

cCoastZone::cCoastZone()
    : mCompassBearingToWater(0.0f), mDirection(0.0f, 0.0f, 1.0f, 1.0f), mMaxProjectionDist(500.0f),
      mExtraProjectionDistanceOntoLand(16.0f), mExtraProjectionDistanceOntoWater(16.0f) {
}

cCoastZone::~cCoastZone() {
}

inline void* operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

// files the zone in the coast list too, and turns the bearing into the direction
void cCoastZone::onLevelLoaded() {
    new (gCoastZonePoolList) cZonePoolEntry(this);
    cMapZone::onLevelLoaded();
    mDirection.x = mathSine(0.017453292f * mCompassBearingToWater);
    mDirection.y = 0.0f;
    mDirection.z = mathCosine(0.017453292f * mCompassBearingToWater);
    mDirection.w = 1.0f;
    if (mZoneType != 6) {
        mZoneType = 6;
    }
    if (mFlags & 1) {
        mFlags &= ~1;
    }
}

int cCoastZone::getPool() {
    return 0;
}

void cCoastZone::endCreate() {
}

// The layer of the tile's first flag word (0 when the position is not in it)
static inline int landLayer(const sTileRef& tile) {
    if (*static_cast<u16*>(tile.mpTile) & kTileWaterMasks[tile.mSubTile]) {
        return (*static_cast<u16*>(tile.mpTile) >> kTileLayerShifts[tile.mSubTile]) & 3;
    }
    return 0;
}

// difference-form select
static inline f32 maxOf(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

// moves the position to the coast over the coast zones that hold it, as far as their reach (toWater: towards
// the water, else away from it); with no zone the way to 'from' is the direction (16 and 500 as a new zone has)
extern "C" bool coastZoneProjectPosition(sVector4* position, const sVector4* from, cPathWorldQuery* query, bool toWater) {
    sTileRef tile;
    sTileRef hit;
    sTileRef found = pathGridGetTileAtPosition(gTileGrid, position);
    tile = found;
    if (!tile.mpTile || (toWater && landLayer(tile) == 0) || (!toWater && landLayer(tile) > 0)) {
        return false;
    }
    sVector4 direction(0.0f, 0.0f, 0.0f, 1.0f);
    f32 extra = 0.0f;
    f32 reach = 0.0f;
    cCoastZonePoolItem* item = (cCoastZonePoolItem*)gCoastZonePoolList.mRing.mpBegin;
    int count = 0;
    for (; item != (cCoastZonePoolItem*)gCoastZonePoolList.mRing.mpEnd; item = (cCoastZonePoolItem*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cCoastZone* zone = (cCoastZone*)((cZonePoolEntry*)item)->mpObject;
        if (zoneContainsPoint(zone, position, 0.0f)) {
            psAddVec3To(&direction, &zone->mDirection);
            count++;
            extra += toWater ? zone->mExtraProjectionDistanceOntoLand : zone->mExtraProjectionDistanceOntoWater;
            reach = maxByDifference(reach, zone->mMaxProjectionDist);
        }
    }
    if (count > 0) {
        f32 n = (f32)count;
        divideXyz(direction, n);
        extra /= (f32)count;
        if (toWater) {
            psScaleVec4(&direction, &direction, -1.0f);
        }
    } else {
        psCopyVec4(&direction, &psSub3(*from, *position));
        divideXyz(direction, psSqrtNewton(psLengthSq3(&direction)));
        extra = 16.0f;
        reach = 500.0f;
    }
    sVector4 target = psAdd3(*position, psScale4XyFirst(direction, reach));
    sTileRef result = tileGridSearchLineForTile(gTileGrid, query, position, &target, extra);
    hit = result;
    if (hit.mpTile) {
        sTileRef key = hit;
        tileGridGetTileMiddle(gTileGrid, position, &key, 1);
    } else {
        psCopyVec4(position, from);
    }
    return true;
}

void cCoastZone::updateZone() {
}

// ---- static initialiser: name, descriptor, group, the four property definitions ----

REFLECT_STATICS(cCoastZone, cMapZone, cCoastZone::create, cTypeLink(0))

REFLECT_REGISTRAR(cCoastZoneRegistrar, sCoastZoneRegistrar)

inline cCoastZoneRegistrar::cCoastZoneRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoastZone, "sFloat32", mCompassBearingToWater, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoastZone, "sFloat32", mExtraProjectionDistanceOntoLand, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoastZone, "sFloat32", mExtraProjectionDistanceOntoWater, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cCoastZone, "sFloat32", mMaxProjectionDist, 1, 4);
}
