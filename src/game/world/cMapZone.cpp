// cMapZone: the zones of a level (circle or oriented box), the zone list and the searches over it.
#include "game/cObject.h"
#include "game/cMapZone.h"
#include "game/cZonePoolEntry.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGrowPoolLists.h"
#include "game/cUnit.h"
#include "game/net/cObjectPoolList.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cMatrix4x4PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cEnumValue.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sVector3.h"
#include "game/vec_inlines.h"
#include "game/scalar_ops.h"
#include "game/cCubicCurve.h"

extern cMapZonePoolList gMapZonePoolList;           // the zone list (cPoolListRegistry)

REFLECT_SUPER_RESOLVE(cMapZone)

REFLECT_REGISTER_PROPERTY(cMapZone)

REFLECT_SUPER_PROPERTIES(cMapZone)

REFLECT_SAVE(cMapZone)

REFLECT_CREATE(cMapZone)

REFLECT_ISKINDOF(cMapZone, cObject)

REFLECT_RESOLVE(cMapZone, cObject)

REFLECT_GET_CLASS(cMapZone)

REFLECT_PROPERTIES(cMapZone, cObject)

cMapZone::cMapZone()
    : mZoneType(0), mRadius(0.0f), mSize(gOrigin), mFlags(0), mMatrix(gIdentityMatrix) {
}

cMapZone::~cMapZone() {
}

inline void* operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

// a mission-boundary zone is tested on the ground only
void cMapZone::onLevelLoaded() {
    new (gMapZonePoolList) cZonePoolEntry(this);
    if (mZoneType == 2) {
        if (mFlags & 1) {
            mFlags &= ~1;
        }
    }
}

int cMapZone::getPool() {
    return 0;
}

void cMapZone::endCreate() {
}

static inline sVector4& positionOf(cMapZone* zone) {
    return *reinterpret_cast<sVector4*>(zone->mMatrix.m[3]);
}

// a + b and a - b over xyz by value, w from a
static inline sVector4 sum(const sVector4& a, const sVector4& b) {
    return psAdd3(a, b);
}

static inline sVector4 difference(const sVector4& a, const sVector4& b) {
    return psSub3Pairs(a, b);
}

// -v over xyz by value, w kept
static inline sVector4 negated(const sVector4& v) {
    sVector4 result;
    psNeg3(&result, v);
    return result;
}

// whether the point is in the zone, margin added to its extents (the 3D flag tests the height too). The box
// is tested in its own frame through the rigid inverse (rows transposed, the translation turned back, w kept)
extern "C" bool zoneContainsPoint(cMapZone* zone, const sVector4* point, f32 margin) {
    if (zone->mRadius != 0.0f) {
        f32 reach = zone->mRadius + margin;
        if (!(zone->mFlags & 1)) {
            if (lengthSqXZ(psSub3(*point, positionOf(zone))) <= reach * reach) {
                return true;
            }
        } else {
            if (psLengthSq3(&psSub3Pairs(*point, positionOf(zone))) <= reach * reach) {
                return true;
            }
        }
    } else {
        sVector4 half = psScale4XyFirst(zone->mSize, 0.5f);
        sVector4 local;
        sVector4 inverse[4];
        const sVector4* rows = reinterpret_cast<const sVector4*>(&zone->mMatrix);
        invertRigidCut(inverse, rows);
        psXformPointXyLowOrder2(&local, point, inverse);
        if (absf(local.x) <= half.x + margin && __fabsf(local.z) <= half.z + margin) {
            if (!(zone->mFlags & 1) || __fabsf(local.y) <= half.y + margin) {
                return true;
            }
        }
    }
    return false;
}

void cMapZone::updateZone() {
}

// What zoneCountObjects hands to every listed object: counts the ones of the wanted kinds that are in the zone.
class cZoneCountVisitor : public cPoolVisitor {
public:
    cZoneCountVisitor(u32 kinds, bool all, cMapZone* zone) : mKinds(kinds), mCount(0), mAll(all), mpZone(zone) {}
    virtual void visit(void* object);

  u32 mKinds;
  u32 mCount;
  bool mAll;                           // 1: the object has every kind of the mask, 0: any of them
  cMapZone* mpZone;
};

extern "C" u32 zoneCountObjects(cMapZone* zone, u32 kinds, bool all) {
    cZoneCountVisitor counter(kinds, all, zone);
    visitListedObjects(&counter);
    return counter.mCount;
}

// Scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept.
static inline void normalize(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// normalize with a Newton square root, for zoneNearestEdgePoint
static inline void normalizeNewton(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// difference-form selects
static inline f32 minOf(f32 a, f32 b) {
    f32 d = a - b;
    return d >= 0.0f ? b : a;
}

// x raised to lo, by value (clampMinInPlace one level up: its difference is made after the caller's later inlines)
static inline f32 atLeast(f32 x, f32 lo) {
    clampMinInPlace(x, lo);
    return x;
}

// |v|^2 of a temporary (zoneSegmentNearestPoint's gap)
static inline f32 lengthSqOf(const sVector4& v) {
    return psLengthSq3(&v);
}

// out->w = the heading to the zone's centre; returns whether the zone is wider than the inset (circle: radius, box: x, z)
extern "C" bool zoneNearestEdgePoint(cMapZone* zone, sVector4* point, sVector4* out, f32 inset) {
    sVector4& position = positionOf(zone);
    if (zone->mRadius > 0.0f) {
        sVector4 direction = psSub3Pairs(*point, position);
        normalizeNewton(direction);
        f32 scale = atLeast(1.0f, zone->mRadius - inset);
        assignVec4(out, psAdd3(position, psScale4XyFirst(direction, scale)));
    } else {
        sVector4 extent = psScale4XyFirst(zone->mSize, 0.5f);
        extent.x = maxByDifference(1.0f, extent.x - inset);
        extent.z = atLeast(1.0f, extent.z - inset);
        sVector4 corners[4];
        psCopyVec4Pairs(corners[0], &negated(extent));
        assignVec4(&corners[1], negated(extent));
        psCopyVec4(&corners[2], &extent);
        psCopyVec4(&corners[3], &extent);
        corners[1].z += 2.0f * extent.z;
        corners[3].z -= 2.0f * extent.z;
        for (int i = 0; i < 4; i++) {
            psXformDirInPlace(&corners[i], &corners[i], &zone->mMatrix);
            assignVec4(&corners[i], sum(corners[i], position));
            corners[i].y = 0.0f;
        }
        f32 nearest = 3.402823466e+38f;
        for (int i = 0; i < 4; i++) {
            int next = i + 1;
            if (next == 4) {
                next = 0;
            }
            sVector4 flat = *point;
            flat.y = 0.0f;
            sVector4 candidate;
            f32 distance = zoneSegmentNearestPoint(zone, &corners[i], &corners[next], &flat, &candidate);
            if (distance < nearest) {
                nearest = distance;
                psCopyVec4(out, &candidate);
            }
        }
    }
    sVector4 toCentre = difference(position, *out);
    normalizeNewton(toCentre);
    f32 z = toCentre.z;
    out->w = (f32)atan2(toCentre.x, z);
    if (zone->mRadius > 0.0f) {
        return inset < zone->mRadius;
    }
    return 0.5f * (f32)(u8)(inset < zone->mSize.x) && inset < zone->mSize.z;
}

// returns the distance to the point; the zone is unused
extern "C" f32 zoneSegmentNearestPoint(cMapZone* zone, const sVector4* a, const sVector4* b, sVector4* p, sVector4* out) {
    sVector4 ap = psSub3(*p, *a);
    sVector4 ab = psSub3(*b, *a);
    f32 lengthSq = psLengthSq3(&ab);
    f32 along = psDot3(&ap, &ab) / lengthSq;
    sVector4 sum = psAdd3(*a, psScale4XyFirst(ab, unitClamp(along)));
    psCopyVec4(out, &sum);
    return fastSqrtAssigned(lengthSqOf(psSub3(*out, *p)));
}

extern "C" cMapZone* zoneFindMissionBoundaryAround(const sVector4* point, f32 margin) {
    f32 nearest = 3.402823466e+38f;
    cMapZonePoolItem* item = (cMapZonePoolItem*)gMapZonePoolList.mRing.mpBegin;
    cMapZone* result = 0;
    for (; item != (cMapZonePoolItem*)gMapZonePoolList.mRing.mpEnd;
         item = (cMapZonePoolItem*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cMapZone* zone = ((cZonePoolEntry*)item)->mpObject;
        if (zone->mZoneType == 2) {
            if (zoneContainsPoint(zone, point, margin)) {
                sVector4 offset = psSub3(positionOf(zone), *point);
                f32 distanceSq = psLengthSq3(&offset);
                if (distanceSq < nearest) {
                    nearest = distanceSq;
                    result = zone;
                }
            }
        }
    }
    return result;
}

// the type is unused: unitFindPlaceAtZoneEdge passes 2, the zone type this tests
extern "C" cMapZone* zoneFindNearestMissionBoundary(const sVector4* point, int) {
    f32 nearest = 3.402823466e+38f;
    cMapZonePoolItem* item = (cMapZonePoolItem*)gMapZonePoolList.mRing.mpBegin;
    cMapZonePoolItem* end = (cMapZonePoolItem*)gMapZonePoolList.mRing.mpEnd;
    cMapZone* result = 0;
    for (; item != end;
         item = (cMapZonePoolItem*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cMapZone* zone = ((cZonePoolEntry*)item)->mpObject;
        if (zone->mZoneType == 2) {
            sVector4 offset = psSub3(positionOf(zone), *point);
            f32 distanceSq = psLengthSq3(&offset);
            if (distanceSq < nearest) {
                nearest = distanceSq;
                result = zone;
            }
        }
    }
    return result;
}

static inline f32 higherOf(f32 value, f32 highest) {
    return maxByDifference(value, highest);
}

// The half extent is multiplied in each arm of the select. A NaN z keeps min.
extern "C" void zoneGetGroundExtent(cMapZone* zone, f32* min, f32* max) {
    if (zone->mRadius > 0.0f) {
        min[0] = zone->mMatrix.m[3][0] - zone->mRadius;
        min[1] = zone->mMatrix.m[3][2] - zone->mRadius;
        max[0] = zone->mMatrix.m[3][0] + zone->mRadius;
        max[1] = zone->mMatrix.m[3][2] + zone->mRadius;
        return;
    }
    min[0] = 10000.0f;
    min[1] = 10000.0f;
    f32 lowest = -10000.0f;
    max[0] = lowest;
    max[1] = -10000.0f;
    for (int corner = 0; corner < 8; corner++) {
        sVector4 local;
        local.x = (corner & 1) ? 0.5f * zone->mSize.x : 0.5f * -zone->mSize.x;
        local.y = (corner & 2) ? 0.5f * zone->mSize.y : 0.5f * -zone->mSize.y;
        local.z = (corner & 4) ? 0.5f * zone->mSize.z : 0.5f * -zone->mSize.z;
        f32 one = 1.0f;
        local.w = one;
        sVector4 world;
        psXformPoint(&world, &local, &zone->mMatrix);
        min[0] = minOf(min[0], world.x);
        min[1] = minOf(min[1], world.z);
        max[0] = higherOf(world.x, max[0]);
        max[1] = higherOf(world.z, max[1]);
    }
}

// the box case also writes the w word
extern "C" void zoneRandomPoint(cMapZone* zone, sVector3* point) {
    sVector4* out = reinterpret_cast<sVector4*>(point);
    if (zone->mRadius > 0.0f) {
        f32 x = randomFloatBelow(2.0f * zone->mRadius) - zone->mRadius;
        out->y = 0.0f;
        out->x = x;
        out->z = randomFloatBelow(2.0f * zone->mRadius) - zone->mRadius;
        setLength(*out, zone->mRadius);
        psAddVec3To(out, &positionOf(zone));
    } else {
        sVector4 local;
        local.x = randomFloatBelow(zone->mSize.x) - 0.5f * zone->mSize.x;
        local.y = 0.0f;
        local.z = randomFloatBelow(zone->mSize.z) - 0.5f * zone->mSize.z;
        local.w = 1.0f;
        psXformPointXyFirstChain(out, &local, &zone->mMatrix);
    }
}

// counts the unit when it is of the wanted kinds, usable, not carried and in the zone
void cZoneCountVisitor::visit(void* object) {
    cUnit* unit = static_cast<cUnit*>(object);
    if ((mAll == 1 && mKinds == (mKinds & unitGetKindMask(unit))) || (mAll == 0 && (mKinds & unitGetKindMask(unit)) != 0)) {
        if (objectIsLive(unit)) {
            if ((unit->mFlags2E8 & 3) != 1) {
                if (zoneContainsPoint(mpZone, &unit->mPosition, 0.0f)) {
                    mCount++;
                }
            }
        }
    }
}

// ---- static initialiser: name, descriptor, group, the two enums, the property definitions ----

REFLECT_STATICS(cMapZone, cObject, cMapZone::create, cTypeLink(0))

#define ENUM_VALUE(name, value) cEnumValue(name, value)
#define FLAG(name, value) cFlagValue(name, value)

static cEnumDescriptor sZoneType("eZoneType",
    ENUM_VALUE("ZONETYPE_DEFAULT", 0) | ENUM_VALUE("ZONETYPE_WORLDBOUNDARY", 1)
    | ENUM_VALUE("ZONETYPE_MISSIONBOUNDARY", 2) | ENUM_VALUE("ZONETYPE_NOGOAREA", 3)
    | ENUM_VALUE("ZONETYPE_FORD", 4));

static cFlagsDescriptor sZoneFlags("eZoneFlags", FLAG("ZONEFLAG_3D", 1));

REFLECT_REGISTRAR(cMapZoneRegistrar, sMapZoneRegistrar)

inline cMapZoneRegistrar::cMapZoneRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cMapZone, "eZoneType", mZoneType, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cMapZone, "sFloat32", mRadius, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, cMapZone, "sVector4", mSize, 1, 16);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cMapZone, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(cMatrix4x4PropertyDef, cMapZone, "cMatrix4x4", mMatrix, 1, 64);
}
