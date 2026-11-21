// ContactCapsuleHeightField.cpp: a capsule against a height field (the overlap test and the contacts).

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" f32 segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(const NxSegment* a, const NxSegment* b, f32* s, f32* t); // segment-segment squared distance
extern "C" bool intersectHeightFieldCapsule__FRC16HeightFieldShapeRC9NxCapsule(HeightFieldShape* shape, const NxCapsule* capsule); // shape-space capsule test

// the height field's material index high bits
extern "C" inline u16 getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mMaterialIndexHighBits;
}

// The segment with the end negated z, y, x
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

// SDK inlines called out of line: defined after their callers, or in other units
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape); // the shape's global pose
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v);
extern "C" inline f32 getHalfHeight__12CapsuleShapeCFv(const CapsuleShapeCore* shape);
extern "C" inline u32 getCapsuleFlags(const CapsuleShapeCore* shape);
extern "C" inline void computeDirection__9NxSegmentCFR6NxVec3(const NxSegment* segment, NxVec3* dir);
extern "C" inline const NxVec3* getOrigin__9NxSegmentCFv(const NxSegment* segment);
extern "C" inline NxVec3 __ml__FfRC6NxVec3(const NxVec3& v, f32 s);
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

// the point at t along a segment, start + t * (end - start) (NxSegment::computePoint)
extern "C" inline void computePoint__9NxSegmentCFR6NxVec3f(const NxSegment* segment, f32 t, NxVec3* point)
{
    *point = nxVecPlus(segment->start, nxScaledBy(t, nxVecMinus(segment->end, segment->start)));
}

// SDK inlines expanded or called out of line
extern "C" inline const HeightField* getNvHeightFieldInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);       // the height field
extern "C" inline f32 getVerticalExtent__11HeightFieldCFv(const HeightField* field);                          // the thickness
extern "C" inline int isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z);       // isOverField
extern "C" inline f32 getHeightAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z);       // the height under a shape-space point
extern "C" inline f32 getRowScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);                     // the row scale
extern "C" inline f32 getColumnScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);                     // the column scale
extern "C" inline u32 getMinRow__11HeightFieldCFf(const HeightField* field, f32 x);                   // the first row a sample-space x covers
extern "C" inline u32 getMaxRow__11HeightFieldCFf(const HeightField* field, f32 x);                   // the last row
extern "C" inline u32 getMinColumn__11HeightFieldCFf(const HeightField* field, f32 z);                   // the first column
extern "C" inline u32 getMaxColumn__11HeightFieldCFf(const HeightField* field, f32 z);                   // the last column
extern "C" inline f32 getHeightScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);                     // the height scale
extern "C" inline f32 absInline__6NxMathFf(f32 a);                                             // NxMath::abs
extern "C" inline NxVec3 getNormalAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z);          // the face normal
extern "C" inline f32 getRowScaleInverse__16HeightFieldShapeCFv(HeightFieldShape* shape);                           // 1 / the row scale
extern "C" inline f32 getColumnScaleInverse__16HeightFieldShapeCFv(HeightFieldShape* shape);                           // 1 / the column scale
extern "C" inline NxVec3 shape2hfp__16HeightFieldShapeCFRC6NxVec3(HeightFieldShape* shape, const NxVec3& v);      // a vector into sample units

// 1 / the row scale
extern "C" inline f32 getRowScaleInverse__16HeightFieldShapeCFv(HeightFieldShape* shape)
{
    return shape->mInvRowScale;
}

// 1 / the column scale
extern "C" inline f32 getColumnScaleInverse__16HeightFieldShapeCFv(HeightFieldShape* shape)
{
    return shape->mInvColumnScale;
}

// a vector into the height field's sample units
extern "C" inline NxVec3 shape2hfp__16HeightFieldShapeCFRC6NxVec3(HeightFieldShape* shape, const NxVec3& v)
{
    return NxVec3(v.x * shape->mInvRowScale, v.y * shape->mInvHeightScale, v.z * shape->mInvColumnScale);
}

// setTransposed
static inline void transposedThisFirst(NxMat33& self, const NxMat33& other)
{
    if (&self != &other) {
        self.m[0][0] = other.m[0][0];
        self.m[0][1] = other.m[1][0];
        self.m[0][2] = other.m[2][0];
        self.m[1][0] = other.m[0][1];
        self.m[1][1] = other.m[1][1];
        self.m[1][2] = other.m[2][1];
        self.m[2][0] = other.m[0][2];
        self.m[2][1] = other.m[1][2];
        self.m[2][2] = other.m[2][2];
    } else {
        f32 t = self.m[1][0];
        self.m[1][0] = other.m[0][1];
        self.m[0][1] = t;
        t = self.m[2][0];
        self.m[2][0] = other.m[0][2];
        self.m[0][2] = t;
        t = self.m[2][1];
        self.m[2][1] = other.m[1][2];
        self.m[1][2] = t;
    }
}

static inline bool inverseRTThisFirst(const NxMat34& m, NxMat34& dest)
{
    transposedThisFirst(dest.rotation, m.rotation);
    dest.rotation.multiply(nxVecScaled(m.translation, -1.0f), dest.translation);
    return true;
}

static inline void capTransformInto(const NxMat34& m, const NxVec3& v, NxVec3& dst)
{
    dst = nxVecPlus(nxMatTimes(m.rotation, v), m.translation);
}

static inline NxVec3 capTransform(const NxMat34& m, const NxVec3& v)
{
    NxVec3 dest;
    capTransformInto(m, v, dest);
    return dest;
}

// The capsule's inline accessors: the half height is read again for the second end
static inline f32 capHalfHeight(const CapsuleShapeCore* shape)
{
    return shape->mHalfHeight;
}

static inline f32 capRadius(const CapsuleShapeCore* shape)
{
    return shape->mRadius;
}

// A contact normal at a shape-space field point: the smooth normal for a smooth-normal mesh, else the direction to the
// capsule when it is far enough from the surface, else the face normal; in world space, normalised
#define HF_CONTACT_NORMAL(shape, n, at, d, dist, skin)                                                              \
    if ((shape)->getMeshFlags() & 1) {                                                                                    \
        (n) = getAbsPoseInline__5ShapeCFv(shape)->rotation * (shape)->getSmoothNormal((at).x, (at).z);                              \
        (n).normalize();                                                                                                  \
    } else if ((dist) > (skin)) {                                                                                   \
        (n) = (getAbsPoseInline__5ShapeCFv(shape)->rotation * (d)) / (dist);                                                        \
    } else {                                                                                                        \
        (n) = getAbsPoseInline__5ShapeCFv(shape)->rotation * getNormalAtShapePointInline__16HeightFieldShapeCFff(shape, (at).x, (at).z);                                    \
        (n).normalize();                                                                                                  \
    }

extern "C" double floor(double);
extern "C" double ceil(double);

// the height field shape's field and pose
extern "C" inline const HeightField* getNvHeightFieldInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mpHeightField;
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

// the field's thickness
extern "C" inline f32 getVerticalExtent__11HeightFieldCFv(const HeightField* field)
{
    return field->mVerticalExtent;
}

// a shape-space point over the field (its sample coordinates within the first rows - 1 and columns - 1)
extern "C" inline int isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z)
{
    f32 column, row;
    row = x * shape->mInvRowScale;
    column = z * shape->mInvColumnScale;
    return !(row < 0.0f) && !(column < 0.0f) && row < (f32)(u32)(shape->mpHeightField->mNbRows - 1) &&
           column < (f32)(shape->mpHeightField->getColumnCount() - 1);
}

// the height under a shape-space point (HeightFieldShape::getHeightAtShapePoint without the over-field test):
// the field's height at the point in sample units, times the height scale
extern "C" inline f32 getHeightAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z)
{
    f32 fx = x * shape->mInvRowScale;
    f32 fz = z * shape->mInvColumnScale;
    return shape->mpHeightField->getHeightInternal(fx, fz) * shape->mHeightScale;
}

inline u32 HeightField::getColumnCount() const
{
    return mNbColumns;
}

inline f32 HeightField::getHeight(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).height;
}

// the row and column scales
extern "C" inline f32 getRowScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mRowScale;
}

extern "C" inline f32 getColumnScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mColumnScale;
}

// v clamped to [low, high]
static inline s32 clampCell(s32 v, s32 low, s32 high)
{
    if (v > high) {
        return high;
    }
    if (v < low) {
        return low;
    }
    return v;
}

// a sample coordinate's first / last row and column cell, clamped to the field
extern "C" inline u32 getMinRow__11HeightFieldCFf(const HeightField* field, f32 x)
{
    return clampCell((s32)(f32)floor(x), 0, field->mNbRows - 2);
}

extern "C" inline u32 getMaxRow__11HeightFieldCFf(const HeightField* field, f32 x)
{
    return clampCell((s32)(f32)ceil(x), 0, field->mNbRows - 1);
}

extern "C" inline u32 getMinColumn__11HeightFieldCFf(const HeightField* field, f32 z)
{
    return clampCell((s32)(f32)floor(z), 0, field->mNbColumns - 2);
}

extern "C" inline u32 getMaxColumn__11HeightFieldCFf(const HeightField* field, f32 z)
{
    return clampCell((s32)(f32)ceil(z), 0, field->mNbColumns - 1);
}

// the height scale
extern "C" inline f32 getHeightScaleInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mHeightScale;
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

// NxMath::abs
extern "C" inline f32 absInline__6NxMathFf(f32 a)
{
    return fabsf(a);
}

// the shape's global pose
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape)
{
    return &shape->mAbsPose;
}

// a triangle's material (the cell's first or second index by the triangle's parity)
inline u16 HeightField::getTriangleMaterial(NxU32 triangleIndex) const
{
    if ((triangleIndex & 1) == 0) {
        return getSample(triangleIndex >> 1).materialIndex0;
    }
    return getSample(triangleIndex >> 1).materialIndex1;
}

// -v by value
// The face normal of the field's triangle under a shape-space point (x, z) in sample space: the triangle's height steps
// with y = 1, flipped for a field of positive thickness
static inline NxVec3 hfSampleNormalAt(const HeightFieldShape* shape, f32 x, f32 z)
{
    x *= shape->mInvRowScale;
    z *= shape->mInvColumnScale;
    const HeightField* field = shape->mpHeightField;
    f32 u = x >= 0.0f ? x : 0.0f; // NxMath::max
    f32 sz = 0.0f;
    if (z >= 0.0f) {
        sz = z;
    }
    NxU32 row = (NxU32)u;
    u -= (f32)row;
    if (row > field->mNbRows - 2) {
        row = field->mNbRows - 2;
        u = 1.0f;
    }
    NxU32 column = (NxU32)sz;
    f32 v = sz - (f32)column;
    if (column > field->mNbColumns - 2) {
        column = field->mNbColumns - 2;
        v = 1.0f;
    }
    NxU32 cell = column + row * field->mNbColumns;
    NxVec3 normal;
    if (field->getSample(cell).tessFlag) {
        if (v >= u) {
            f32 h00 = field->getSample(cell).height;
            f32 h01 = field->getSample(cell + 1).height;
            f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
            normal.x = -(h11 - h01);
            normal.y = 1.0f;
            normal.z = -(h01 - h00);
        } else {
            f32 h00 = field->getSample(cell).height;
            f32 h10 = field->getSample(cell + field->mNbColumns).height;
            f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
            normal.x = -(h10 - h00);
            normal.y = 1.0f;
            normal.z = -(h11 - h10);
        }
    } else if (u + v <= 1.0f) {
        f32 h00 = field->getSample(cell).height;
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + field->mNbColumns).height;
        normal.x = -(h10 - h00);
        normal.y = 1.0f;
        normal.z = -(h01 - h00);
    } else {
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + field->mNbColumns).height;
        f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
        normal.x = -(h11 - h01);
        normal.y = 1.0f;
        normal.z = -(h11 - h10);
    }
    return field->mVerticalExtent <= 0.0f ? normal : __mi__6NxVec3CFv(&normal);
}

// the face normal under a shape-space point (x, z), scaled back into shape space
extern "C" inline NxVec3 getNormalAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z)
{
    NxVec3 n = hfSampleNormalAt(shape, x, z);
    return NxVec3(n.x * shape->mInvRowScale, n.y * shape->mInvHeightScale, n.z * shape->mInvColumnScale);
}

extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v)
{
    return NxVec3(-v->x, -v->y, -v->z);
}

// a shape-space capsule against the height field: an end under the surface (above it for a field of
// positive thickness) over a solid triangle, a feature of a cell around an end within the radius on the solid side,
// or a solid edge of the cells the capsule spans closer than the radius
extern "C" bool intersectHeightFieldCapsule__FRC16HeightFieldShapeRC9NxCapsule(HeightFieldShape* shape, const NxCapsule* capsule)
{
    const HeightField* field = getNvHeightFieldInline__16HeightFieldShapeCFv(shape);
    f32 rowScale = absInline__6NxMathFf(getRowScaleInverse__16HeightFieldShapeCFv(shape));
    f32 columnScale = absInline__6NxMathFf(getColumnScaleInverse__16HeightFieldShapeCFv(shape));
    NxVec3 points[2];
    points[0] = capsule->start;
    points[1] = capsule->end;
    f32 radius = capsule->radius;
    f32 rowRadius = radius * rowScale;
    f32 columnRadius = radius * columnScale;
    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
        if (points[0].y + radius < getVerticalExtent__11HeightFieldCFv(field) && points[1].y + radius < getVerticalExtent__11HeightFieldCFv(field)) {
            return false;
        }
    } else {
        if (points[0].y - radius > getVerticalExtent__11HeightFieldCFv(field) && points[1].y - radius > getVerticalExtent__11HeightFieldCFv(field)) {
            return false;
        }
    }

    f32 radiusSq = radius * radius;
    u32 minRow = 0xFFFFFFFF;
    u32 maxRow = 0;
    u32 minColumn = 0xFFFFFFFF;
    u32 maxColumn = 0;
    for (u32 i = 0; i < 2; i++) {
        const NxVec3& p = points[i];
        NxVec3 sample = shape2hfp__16HeightFieldShapeCFRC6NxVec3(shape, p);
        u32 row0 = getMinRow__11HeightFieldCFf(field, sample.x - rowRadius);
        u32 row1 = getMaxRow__11HeightFieldCFf(field, sample.x + rowRadius);
        u32 column0 = getMinColumn__11HeightFieldCFf(field, sample.z - columnRadius);
        u32 column1 = getMaxColumn__11HeightFieldCFf(field, sample.z + columnRadius);
        if (row0 < minRow) {
            minRow = row0;
        }
        if (column0 < minColumn) {
            minColumn = column0;
        }
        if (row1 > maxRow) {
            maxRow = row1;
        }
        if (column1 > maxColumn) {
            maxColumn = column1;
        }
        if (isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, p.x, p.z)) {
            f32 dist = p.y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, p.x, p.z);
            if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && dist < 0.0f) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && dist > 0.0f)) {
                if (shape->getSolidTriangleAt(p.x, p.z) != 0xFFFFFFFF) {
                    return true;
                }
                continue;
            }
        }
        for (u32 row = row0; row < row1; row++) {
            for (u32 column = column0; column < column1; column++) {
                NxU32 features[11];
                NxVec3 closest[11];
                NxU32 count = shape->findClosestPointsOnCell(row, column, NxVec3(p), closest, features, false);
                for (NxU32 k = 0; k < count; k++) {
                    if (features[k] != 0xFFFFFFFF) {
                        NxVec3 d(p.x - closest[k].x, p.y - closest[k].y, p.z - closest[k].z);
                        if ((d.y > 0.0f && getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) || (d.y < 0.0f && getVerticalExtent__11HeightFieldCFv(field) > 0.0f)) {
                            if (!(d.x * d.x + d.y * d.y + d.z * d.z > radiusSq)) {
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }

    for (u32 row = minRow; row <= maxRow; row++) {
        for (u32 column = minColumn; column <= maxColumn; column++) {
            NxU32 vertex = column + row * field->mNbColumns;
            NxU32 base = vertex * 3;
            NxU32 first = column == maxColumn ? 2 : 0;
            NxU32 last = 3;
            if (row == maxRow) {
                last = 1;
            }
            for (NxU32 k = first; k < last; k++) {
                NxU32 edge = base + k;
                if (shape->getEdgeSolidTriangle(edge) != 0xFFFFFFFF) {
                    NxVec3 origin;
                    NxVec3 extent;
                    shape->getEdge(edge, origin, extent);
                    NxSegment segment(origin, nxVecPlus(origin, extent));
                    f32 s;
                    f32 t;
                    if (segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf((const NxSegment*)capsule, &segment, &s, &t) < radiusSq) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// a capsule shape against a height field: the capsule's segment in the field's space, then the shape-space test
extern "C" bool triggerCapsuleHeightField(CapsuleShapeCore* capsule, HeightFieldShape* field)
{
    NxMat34 inverse(true);
    const NxMat34& pose = field->mAbsPose;
    inverseRTThisFirst(pose, inverse);
    NxMat34 local = PxMultiplyMat34(inverse, capsule->mAbsPose);
    NxCapsule shapeCapsule;
    shapeCapsule.start = capTransform(local, NxVec3(0.0f, -capHalfHeight(capsule), 0.0f));
    shapeCapsule.end = capTransform(local, NxVec3(0.0f, capHalfHeight(capsule), 0.0f));
    shapeCapsule.radius = capRadius(capsule);
    return intersectHeightFieldCapsule__FRC16HeightFieldShapeRC9NxCapsule(field, &shapeCapsule);
}

// a capsule shape's contacts with a height field. A capsule flagged as a ray is ray cast against it; else each
// end under the surface (within a tenth of the radius) gives a contact on its solid triangle, or the cells around it their
// closest features within the radius; then the cells the capsule spans give their solid edges' and convex vertices'
// contacts with the capsule's segment.
extern "C" void contactCapsuleHeightField(CapsuleShapeCore* capsule, HeightFieldShape* shape, NearPhasePairCache* cache)
{
    u32 maxColumn;
    NxU32 last;
    const HeightField* field = getNvHeightFieldInline__16HeightFieldShapeCFv(shape);
    if (getCapsuleFlags(capsule) & 1) {
        NxSegment seg;
        getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(capsule, &seg);
        NxRaycastHit hit;
        NxVec3 dir;
        computeDirection__9NxSegmentCFR6NxVec3(&seg, &dir);
        f32 length = dir.normalize();
        NxRay ray(*getOrigin__9NxSegmentCFv(&seg), dir);
        if (shape->raycast(&ray, length, (shape->getMeshFlags() & 1) ? 4 : 0x40, &hit, 0)) {
            cache->addContact(shape, capsule, 0.0f, hit.worldImpact, __mi__6NxVec3CFv(&hit.worldNormal), 0xFFFF, 0xFFFF);
        }
        return;
    }

    f32 radius = getRadiusInline__12CapsuleShapeCFv(capsule);
    f32 radiusSq = radius * radius;
    f32 halfHeight = getHalfHeight__12CapsuleShapeCFv(capsule);
    f32 skin = 0.1f * radius;
    f32 rowRadius = radius * absInline__6NxMathFf(getRowScaleInverse__16HeightFieldShapeCFv(shape));
    f32 columnRadius = radius * absInline__6NxMathFf(getColumnScaleInverse__16HeightFieldShapeCFv(shape));
    NxVec3 localEnds[2];
    localEnds[0] = NxVec3(0.0f, -halfHeight, 0.0f);
    localEnds[1] = NxVec3(0.0f, halfHeight, 0.0f);
    NxMat34 inverse(true);
    (getAbsPoseInline__5ShapeCFv(shape))->getInverseRT(inverse);
    NxMat34 local = PxMultiplyMat34(inverse, *getAbsPoseInline__5ShapeCFv(capsule));
    NxVec3 ends[2];
    ends[0] = local * localEnds[0];
    ends[1] = local * localEnds[1];
    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
        if (ends[0].y + radius < getVerticalExtent__11HeightFieldCFv(field) && ends[1].y + radius < getVerticalExtent__11HeightFieldCFv(field)) {
            return;
        }
    } else {
        if (ends[0].y - radius > getVerticalExtent__11HeightFieldCFv(field) && ends[1].y - radius > getVerticalExtent__11HeightFieldCFv(field)) {
            return;
        }
    }

    u32 minRow = 0xFFFFFFFF;
    u32 maxRow = 0;
    u32 minColumn = 0xFFFFFFFF;
    maxColumn = 0;
    for (u32 i = 0; i < 2; i++) {
        NxVec3 sample = shape2hfp__16HeightFieldShapeCFRC6NxVec3(shape, ends[i]);
        u32 row0 = getMinRow__11HeightFieldCFf(field, sample.x - rowRadius);
        u32 row1 = getMaxRow__11HeightFieldCFf(field, sample.x + rowRadius);
        u32 column0 = getMinColumn__11HeightFieldCFf(field, sample.z - columnRadius);
        u32 column1 = getMaxColumn__11HeightFieldCFf(field, sample.z + columnRadius);
        if (row0 < minRow) {
            minRow = row0;
        }
        if (column0 < minColumn) {
            minColumn = column0;
        }
        if (row1 > maxRow) {
            maxRow = row1;
        }
        if (column1 > maxColumn) {
            maxColumn = column1;
        }
        if (isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, ends[i].x, ends[i].z)) {
            f32 dist = ends[i].y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, ends[i].x, ends[i].z);
            if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && dist < skin) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && dist > -skin)) {
                NxU32 triangle = ((HeightFieldShape*)shape)->getSolidTriangleAt(ends[i].x, ends[i].z);
                if (triangle != 0xFFFFFFFF) {
                    u16 material = field->getTriangleMaterial(triangle);
                    NxVec3 normal;
                    getAbsPoseInline__5ShapeCFv(shape)->rotation.getColumn(1, normal);
                    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
                        cache->addContact(capsule, shape, dist - radius, *getAbsPoseInline__5ShapeCFv(capsule) * localEnds[i], normal,
                                          capsule->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF, triangle);
                    } else {
                        cache->addContact(capsule, shape, -dist - radius, *getAbsPoseInline__5ShapeCFv(capsule) * localEnds[i],
                                          __mi__6NxVec3CFv(&normal), capsule->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                          triangle);
                    }
                }
                continue;
            }
        }
        for (u32 row = row0; row < row1; row++) {
            for (u32 column = column0; column < column1; column++) {
                NxVec3 closest[11];
                NxU32 features[11];
                NxU32 count = shape->findClosestPointsOnCell(row, column, NxVec3(ends[i]), closest, features,
                                                             false);
                for (NxU32 k = 0; k < count; k++) {
                    if (features[k] != 0xFFFFFFFF) {
                        NxVec3 d = ends[i] - closest[k];
                        if ((d.y > 0.0f && getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) || (d.y < 0.0f && getVerticalExtent__11HeightFieldCFv(field) > 0.0f)) {
                            f32 distSq = ((const IceMaths::Point&)d).SquareMagnitude();
                            if (!(distSq > radiusSq)) {
                                f32 dist = NxMath::sqrt(distSq);
                                NxVec3 n;
                                HF_CONTACT_NORMAL(shape, n, closest[k], d, dist, skin);
                                u16 triangleMaterial = field->getTriangleMaterial(features[k]);
                                cache->addContact(capsule, shape, dist - radius, *getAbsPoseInline__5ShapeCFv(capsule) * localEnds[i] - n * radius,
                                                  n, capsule->getMaterial(),
                                                  triangleMaterial | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                                  features[k]);
                            }
                        }
                    }
                }
            }
        }
    }

    NxSegment worldSegment;
    getWorldSegmentFast__12CapsuleShapeCFR9NxSegment(capsule, &worldSegment);
    NxSegment segment(ends[0], ends[1]);
    for (u32 row = minRow; row <= maxRow; row++) {
        for (u32 column = minColumn; column <= maxColumn; column++) {
            NxU32 vertex = column + row * field->getColumnCount();
            NxU32 base = vertex * 3;
            NxU32 first = column == maxColumn ? 2 : 0;
            last = 3;
            if (row == maxRow) {
                last = 1;
            }
            for (NxU32 k = first; k < last; k++) {
                NxU32 edge = base + k;
                NxU32 triangle = ((HeightFieldShape*)shape)->getEdgeSolidTriangle(edge);
                if (triangle != 0xFFFFFFFF) {
                    NxVec3 origin;
                    NxVec3 extent;
                    shape->getEdge(edge, origin, extent);
                    f32 s;
                    f32 t;
                    f32 distSq;
                    {
                        NxSegment edgeSegment(origin, origin + extent);
                        distSq = segmentSegmentSqrDist__FRC9NxSegmentRC9NxSegmentPfPf(&segment, &edgeSegment, &s, &t);
                    }
                    if (distSq < radiusSq && t >= 0.0f && t <= 1.0f && (k == 0 || (t != 0.0f && t != 1.0f))) {
                        NxVec3 p;
                        computePoint__9NxSegmentCFR6NxVec3f(&segment, s, &p);
                        NxVec3 q = origin + __ml__FfRC6NxVec3(extent, t);
                        NxVec3 d = p - q;
                        if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && d.y > 0.0f) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && d.y < 0.0f)) {
                            f32 dist = NxMath::sqrt(distSq);
                            NxVec3 n;
                            HF_CONTACT_NORMAL(shape, n, q, d, dist, skin);
                            NxVec3 worldPoint;
                            computePoint__9NxSegmentCFR6NxVec3f(&worldSegment, s, &worldPoint);
                            u16 triangleMaterial = field->getTriangleMaterial(triangle);
                            cache->addContact(capsule, shape, dist - radius, worldPoint - n * radius, n, capsule->getMaterial(),
                                              triangleMaterial | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                              triangle);
                        }
                    }
                }
            }
            if (shape->isBoundaryOrConvexVertex(vertex)) {
                NxVec3 v((f32)row * getRowScaleInline__16HeightFieldShapeCFv(shape), getHeightScaleInline__16HeightFieldShapeCFv(shape) * field->getHeight(vertex),
                        (f32)column * getColumnScaleInline__16HeightFieldShapeCFv(shape));
                f32 t;
                f32 distSq = PxSegmentPointDistanceSq(&segment, &v, &t);
                if (distSq < radiusSq) {
                    NxVec3 p;
                    computePoint__9NxSegmentCFR6NxVec3f(&segment, t, &p);
                    NxVec3 d = p - v;
                    if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && d.y > 0.0f) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && d.y < 0.0f)) {
                        f32 dist = NxMath::sqrt(distSq);
                        NxVec3 n;
                        HF_CONTACT_NORMAL(shape, n, v, d, dist, skin);
                        NxVec3 worldPoint;
                        computePoint__9NxSegmentCFR6NxVec3f(&worldSegment, t, &worldPoint);
                        NxU32 triangle = ((HeightFieldShape*)shape)->getVertexSolidTriangle(vertex);
                        u16 triangleMaterial = field->getTriangleMaterial(triangle);
                        cache->addContact(capsule, shape, dist - radius, worldPoint - n * radius, n, capsule->getMaterial(),
                                          triangleMaterial | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF, triangle);
                    }
                }
            }
        }
    }
}

