// ContactCapsuleCapsule.cpp: two capsules (the overlap test and their contacts).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" f32 segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(const NxSegment* a, const NxSegment* b, f32* s, f32* t); // segment-segment squared distance

// The capsule's world segment, its end negated z, y, x
static inline void capsuleWorldSegmentOrdered(CapsuleShapeCore* shape, NxSegment* segment)
{
    shape->mAbsPose.rotation.getColumn(1, segment->end);
    capScaleIn(segment->end, shape->mHalfHeight);
    segment->start = capNegZyx(segment->end);
    capAddIn(segment->start, shape->mAbsPose.translation);
    capAddIn(segment->end, shape->mAbsPose.translation);
}

extern "C" inline void getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(CapsuleShapeCore* shape, NxSegment* segment)
{
    capsuleWorldSegmentOrdered(shape, segment);
}

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}

// the capsule's radius
extern "C" inline f32 getRadiusInline__12CapsuleShapeCFv(const CapsuleShapeCore* shape)
{
    return shape->mRadius;
}

// The SDK inlines this file calls out of line
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape); // the shape's global pose
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v);
extern "C" inline f32 getHalfHeight__12CapsuleShapeCFv(const CapsuleShapeCore* shape);
extern "C" inline u32 getCapsuleFlags(const CapsuleShapeCore* shape);
extern "C" inline void computeDirection__9NxSegmentCFR6NxVec3(const NxSegment* segment, NxVec3* dir);
extern "C" inline const NxVec3* getOrigin__9NxSegmentCFv(const NxSegment* segment);
extern "C" inline NxVec3 __ml__FfRC6NxVec3(const NxVec3& v, f32 s);
extern "C" inline f32 distance__6NxVec3CFRC6NxVec3(const NxVec3* a, const NxVec3* b);
extern "C" inline void computePoint__9NxSegmentCFR6NxVec3f(const NxSegment* segment, f32 t, NxVec3* point);

// the capsule's half height
extern "C" inline f32 getHalfHeight__12CapsuleShapeCFv(const CapsuleShapeCore* shape)
{
    return shape->mHalfHeight;
}

// the capsule's flags
extern "C" inline u32 getCapsuleFlags(const CapsuleShapeCore* shape)
{
    return shape->mFlags;
}

// a segment's direction (end - start, through a temporary)
extern "C" inline void computeDirection__9NxSegmentCFR6NxVec3(const NxSegment* segment, NxVec3* dir)
{
    NxVec3 d(segment->end.x - segment->start.x, segment->end.y - segment->start.y, segment->end.z - segment->start.z);
    *dir = d;
}

// a segment's start (by reference)
extern "C" inline const NxVec3* getOrigin__9NxSegmentCFv(const NxSegment* segment)
{
    return &segment->start;
}

// a vector scaled (the SDK's operator*(NxReal, const NxVec3&))
extern "C" inline NxVec3 __ml__FfRC6NxVec3(const NxVec3& v, f32 s)
{
    return NxVec3(s * v.x, s * v.y, s * v.z);
}

// the distance between two points
extern "C" inline f32 distance__6NxVec3CFRC6NxVec3(const NxVec3* a, const NxVec3* b)
{
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return PxFastSqrt(dx * dx + dy * dy + dz * dz);
}

// the point at t along a segment, start + t * (end - start) (the SDK's computePoint: one expression of
// by-value inlines)
extern "C" inline void computePoint__9NxSegmentCFR6NxVec3f(const NxSegment* segment, f32 t, NxVec3* point)
{
    *point = nxVecPlus(segment->start, nxScaledBy(t, nxVecMinus(segment->end, segment->start)));
}

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

// NxMat34 * v (the rotation's product through NxMat33::multiply, then the sum with the translation)
inline NxVec3 NxMat34::operator*(const NxVec3& v) const
{
    NxVec3 rotated;
    rotation.multiply(v, rotated);
    NxVec3 result;
    result = NxVec3(rotated.x + translation.x, rotated.y + translation.y, rotated.z + translation.z);
    return result;
}

// the shape's global pose
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape)
{
    return &shape->mAbsPose;
}

extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v)
{
    return NxVec3(-v->x, -v->y, -v->z);
}

// two capsules overlap when their segments come closer than the sum of the radii
bool intersectCapsuleCapsule(const NxCapsule& a, const NxCapsule& b)
{
    f32 s;
    f32 t;
    f32 distSq = segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf((const NxSegment*)&a, (const NxSegment*)&b, &s, &t);
    f32 sum = a.radius + b.radius;
    return distSq < sum * sum;
}

// two capsule shapes overlap when their world segments come closer than the sum of the radii
extern "C" bool triggerCapsuleCapsule(CapsuleShapeCore* a, CapsuleShapeCore* b)
{
    NxSegment segmentA;
    getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(a, &segmentA);
    NxSegment segmentB;
    getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(b, &segmentB);
    f32 s;
    f32 t;
    f32 distSq = segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(&segmentA, &segmentB, &s, &t);
    // The radii, b's first
    f32 radiusB = getRadiusInline__12CapsuleShapeCFv(b);
    f32 radiusA = getRadiusInline__12CapsuleShapeCFv(a);
    f32 sum = radiusA + radiusB;
    return distSq < sum * sum;
}

// the capsule pair's contacts. A capsule flagged as a ray (flags bit 0) is ray cast against the other shape;
// near-parallel segments give a contact at each end the other segment covers; otherwise one at the closest points.
extern "C" void contactCapsuleCapsule(CapsuleShapeCore* a, CapsuleShapeCore* b, NearPhasePairCache* cache)
{
    NxSegment segs[2];

    getAbsPoseInline__5ShapeCFv(a)->rotation.getColumn(1, segs[0].end);
    segs[0].end *= getHalfHeight__12CapsuleShapeCFv(a);
    segs[0].start = __mi__6NxVec3CFv(&segs[0].end);

    getAbsPoseInline__5ShapeCFv(b)->rotation.getColumn(1, segs[1].end);
    segs[1].end *= getHalfHeight__12CapsuleShapeCFv(b);
    segs[1].start = __mi__6NxVec3CFv(&segs[1].end);

    NxVec3 offset = getAbsPoseInline__5ShapeCFv(b)->translation - getAbsPoseInline__5ShapeCFv(a)->translation;
    segs[1].end += offset;
    segs[1].start += offset;

    if ((getCapsuleFlags(a) | getCapsuleFlags(b)) & 1) {
        getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(a, &segs[0]);
        getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(b, &segs[1]);
        u32 which = getCapsuleFlags(b) & 1;
        CapsuleShapeCore* shapes[2];
        shapes[0] = a;
        shapes[1] = b;
        NxRaycastHit hit;
        NxVec3 dir;
        NxSegment* seg = &segs[which];
        computeDirection__9NxSegmentCFR6NxVec3(seg, &dir);
        f32 length = dir.normalize();
        NxRay ray(*getOrigin__9NxSegmentCFv(seg), dir);
        CapsuleShapeCore* other = shapes[1 - which];
        if (other->raycast(&ray, length, 4, &hit, 0)) {
            cache->addContact(shapes[which], other, 0.0f, hit.worldImpact, hit.worldNormal, 0xFFFF, 0xFFFF);
        }
        return;
    }

    f32 s;
    f32 t;
    f32 distSq = segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(&segs[0], &segs[1], &s, &t);
    f32 radii = getRadiusInline__12CapsuleShapeCFv(a) + getRadiusInline__12CapsuleShapeCFv(b);
    if (distSq < radii * radii) {
        NxVec3 dirs[2];
        computeDirection__9NxSegmentCFR6NxVec3(&segs[0], &dirs[0]);
        computeDirection__9NxSegmentCFR6NxVec3(&segs[1], &dirs[1]);
        f32 lengths[2];
        lengths[0] = dirs[0].normalize();
        lengths[1] = dirs[1].normalize();
        if (dirs[0].dot(dirs[1]) > 0.9998f) {
            f32 eps[2];
            eps[0] = 0.001f * lengths[0];
            eps[1] = 0.001f * lengths[1];
            int count = 0;
            for (u32 i = 0; i < 2; i++) {
                u32 k = 0;
                do {
                    u32 j = 1 - i;
                    NxVec3 pts[2];
                    pts[i] = k ? segs[j].end : segs[j].start;
                    f32 proj = dirs[i].dot(pts[i] - segs[i].start);
                    if (proj >= -eps[i] && proj <= lengths[i] + eps[i]) {
                        pts[j] = __ml__FfRC6NxVec3(dirs[i], proj) + segs[i].start;
                        NxVec3 normal = pts[1] - pts[0];
                        f32 separation = distance__6NxVec3CFRC6NxVec3(&pts[0], &pts[1]) - radii;
                        if (normal.normalize() && separation < 0.0f) {
                            NxVec3 point = pts[1] - normal * getRadiusInline__12CapsuleShapeCFv(j ? b : a);
                            point += getAbsPoseInline__5ShapeCFv(a)->translation;
                            cache->addContact(a, b, separation, point, normal, 0xFFFF, 0xFFFF);
                            count++;
                        }
                    }
                    k++;
                } while (k < 2);
            }
            if (count) {
                return;
            }
        }
        NxVec3 p0;
        NxVec3 p1;
        computePoint__9NxSegmentCFR6NxVec3f(&segs[0], s, &p0);
        computePoint__9NxSegmentCFR6NxVec3f(&segs[1], t, &p1);
        NxVec3 normal = p0 - p1;
        if (!normal.normalize()) {
            return;
        }
        p0 += getAbsPoseInline__5ShapeCFv(a)->translation;
        cache->addContact(a, b, NxMath::sqrt(distSq) - radii, p0 - normal * getRadiusInline__12CapsuleShapeCFv(a), normal, 0xFFFF, 0xFFFF);
    }
}
