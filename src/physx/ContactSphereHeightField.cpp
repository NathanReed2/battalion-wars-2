// ContactSphereHeightField.cpp: a sphere against a height field.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// the height field's material index high bits
extern "C" inline u16 getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mMaterialIndexHighBits;
}

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}

// The SDK inlines this file calls out of line
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape); // the shape's global pose
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v);

// The SDK inlines this file expands or calls out of line
extern "C" inline const HeightField* getNvHeightFieldInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);       // the height field
extern "C" inline f32 getVerticalExtent__11HeightFieldCFv(const HeightField* field);                          // the thickness
extern "C" inline int isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z);       // isOverField
extern "C" inline f32 getHeightAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z);       // the height under a shape-space point
extern "C" inline u32 getMinRow__11HeightFieldCFf(const HeightField* field, f32 x);                   // the first row a sample-space x covers
extern "C" inline u32 getMaxRow__11HeightFieldCFf(const HeightField* field, f32 x);                   // the last row
extern "C" inline u32 getMinColumn__11HeightFieldCFf(const HeightField* field, f32 z);                   // the first column
extern "C" inline u32 getMaxColumn__11HeightFieldCFf(const HeightField* field, f32 z);                   // the last column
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

// setTransposed with the alias test written this first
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

// a sphere shape's radius
extern "C" inline f32 getRadiusInline__11SphereShapeCFv(const SphereShape* sphere)
{
    return sphere->mRadius;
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
// the field's height at the point in sample units, times the height scale.
extern "C" inline f32 getHeightAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z)
{
    f32 fx = x * shape->mInvRowScale;
    f32 fz = z * shape->mInvColumnScale;
    return shape->mpHeightField->getHeightInternal(fx, fz) * shape->mHeightScale;
}

extern "C" bool intersectHeightFieldSphere__FRC16HeightFieldShapeRC8NxSphere(HeightFieldShape* shape, const NxSphere* sphere); // shape-space sphere test

inline u32 HeightField::getColumnCount() const
{
    return mNbColumns;
}

inline f32 HeightField::getHeight(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).height;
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

// a shape-space sphere against the height field: a centre over the field and under the surface (above it
// for a field of positive thickness) over a solid triangle; else a feature of the cells the sphere spans within its
// radius
extern "C" bool intersectHeightFieldSphere__FRC16HeightFieldShapeRC8NxSphere(HeightFieldShape* shape, const NxSphere* sphere)
{
    const HeightField* field = shape->mpHeightField;
    if (isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, sphere->center.x, sphere->center.z)) {
        f32 dist = sphere->center.y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, sphere->center.x, sphere->center.z);
        if ((field->getVerticalExtent() <= 0.0f && dist < 0.0f) || (field->getVerticalExtent() > 0.0f && dist > 0.0f)) {
            if (shape->getSolidTriangleAt(sphere->center.x, sphere->center.z) != 0xFFFFFFFF) {
                return true;
            }
            return false;
        }
    }
    f32 radiusSq = sphere->radius * sphere->radius;
    NxVec3 sample = shape2hfp__16HeightFieldShapeCFRC6NxVec3(shape, sphere->center);
    f32 rowRadius = sphere->radius * absInline__6NxMathFf(getRowScaleInverse__16HeightFieldShapeCFv(shape));
    f32 columnRadius = sphere->radius * absInline__6NxMathFf(getColumnScaleInverse__16HeightFieldShapeCFv(shape));
    u32 row0 = getMinRow__11HeightFieldCFf(field, sample.x - rowRadius);
    u32 row1 = getMaxRow__11HeightFieldCFf(field, sample.x + rowRadius);
    u32 column0 = getMinColumn__11HeightFieldCFf(field, sample.z - columnRadius);
    u32 column1 = getMaxColumn__11HeightFieldCFf(field, sample.z + columnRadius);
    for (u32 row = row0; row < row1; row++) {
        for (u32 column = column0; column < column1; column++) {
            NxU32 features[11];
            NxVec3 closest[11];
            NxU32 count =
                shape->findClosestPointsOnCell(row, column, NxVec3(sphere->center), closest, features, true);
            for (NxU32 k = 0; k < count; k++) {
                if (features[k] != 0xFFFFFFFF) {
                    NxVec3 d = nxVecMinus(sphere->center, closest[k]);
                    if (!(d.x * d.x + d.y * d.y + d.z * d.z > radiusSq)) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

u32 HeightField::getRowCount() const
{
    return mNbRows;
}

// a sphere shape against a height field shape: the sphere in the field's shape space
extern "C" bool triggerSphereHeightField(SphereShape* sphereShape, HeightFieldShape* shape)
{
    NxMat34 inverse(true);
    const NxMat34& shapePose = shape->mAbsPose;
    inverseRTThisFirst(shapePose, inverse);
    NxSphere sphere;
    sphere.center = capTransform(inverse, sphereShape->mAbsPose.translation);
    f32 radius = getRadiusInline__11SphereShapeCFv(sphereShape);
    sphere.radius = radius;
    return intersectHeightFieldSphere__FRC16HeightFieldShapeRC8NxSphere(shape, &sphere);
}

// a sphere shape's contacts with a height field: a centre over the field and under the surface (within a
// tenth of the radius) gives one contact on its solid triangle; else the cells around it give their closest features
// within the radius
extern "C" void contactSphereHeightField_Default(SphereShape* sphere, HeightFieldShape* shape, NearPhasePairCache* cache)
{
    const HeightField* field = getNvHeightFieldInline__16HeightFieldShapeCFv(shape);
    f32 radius = getRadiusInline__11SphereShapeCFv(sphere);
    f32 skin = 0.1f * radius;
    NxMat34 inverse(true);
    (getAbsPoseInline__5ShapeCFv(shape))->getInverseRT(inverse);
    NxVec3 center = inverse * getAbsPoseInline__5ShapeCFv(sphere)->translation;
    if (isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, center.x, center.z)) {
        f32 dist = center.y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, center.x, center.z);
        if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && dist < skin) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && dist > -skin)) {
            NxU32 triangle = ((HeightFieldShape*)shape)->getSolidTriangleAt(center.x, center.z);
            if (triangle != 0xFFFFFFFF) {
                u16 material = field->getTriangleMaterial(triangle);
                NxVec3 normal;
                getAbsPoseInline__5ShapeCFv(shape)->rotation.getColumn(1, normal);
                if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
                    cache->addContact(sphere, shape, dist - radius, getAbsPoseInline__5ShapeCFv(sphere)->translation, normal,
                                      sphere->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF, triangle);
                } else {
                    cache->addContact(sphere, shape, -dist - radius, getAbsPoseInline__5ShapeCFv(sphere)->translation,
                                      __mi__6NxVec3CFv(&normal), sphere->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                      triangle);
                }
            }
            return;
        }
    }

    f32 radiusSq = radius * radius;
    NxVec3 sample = shape2hfp__16HeightFieldShapeCFRC6NxVec3(shape, center);
    f32 rowRadius = radius * absInline__6NxMathFf(getRowScaleInverse__16HeightFieldShapeCFv(shape));
    f32 columnRadius = radius * absInline__6NxMathFf(getColumnScaleInverse__16HeightFieldShapeCFv(shape));
    u32 row0 = getMinRow__11HeightFieldCFf(field, sample.x - rowRadius);
    u32 row1 = getMaxRow__11HeightFieldCFf(field, sample.x + rowRadius);
    u32 column0 = getMinColumn__11HeightFieldCFf(field, sample.z - columnRadius);
    u32 column1 = getMaxColumn__11HeightFieldCFf(field, sample.z + columnRadius);
    for (u32 row = row0; row < row1; row++) {
        for (u32 column = column0; column < column1; column++) {
            NxVec3 closest[11];
            NxU32 features[11];
            NxU32 count = shape->findClosestPointsOnCell(row, column, NxVec3(center), closest,
                                                         features, true);
            for (NxU32 k = 0; k < count; k++) {
                if (features[k] != 0xFFFFFFFF) {
                    NxVec3 d = center - closest[k];
                    if ((d.y > 0.0f && getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) || (d.y < 0.0f && getVerticalExtent__11HeightFieldCFv(field) > 0.0f)) {
                        f32 distSq = ((const IceMaths::Point&)d).SquareMagnitude();
                        if (!(distSq > radiusSq)) {
                            f32 dist = NxMath::sqrt(distSq);
                            NxVec3 n;
                            HF_CONTACT_NORMAL(shape, n, closest[k], d, dist, skin);
                            u16 material = field->getTriangleMaterial(features[k]);
                            cache->addContact(sphere, shape, dist - radius, getAbsPoseInline__5ShapeCFv(sphere)->translation - n * radius,
                                              n, sphere->getMaterial(),
                                              material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                              features[k]);
                        }
                    }
                }
            }
        }
    }
}

// a triangle's three edges (three per cell: the cell's two sides and its diagonal, in the cell's tessellation)
extern "C" void getTriangleEdgeIndices__11HeightFieldCFUiRUiRUiRUi(const HeightField* field, u32 triangle, u32* e0, u32* e1, u32* e2)
{
    u32 cell = triangle >> 1;
    u32 edge = cell * 3;
    if (field->getSample(cell).tessFlag) {
        if (!(triangle & 1)) {
            *e0 = edge + 2;
            *e1 = edge + 1;
            *e2 = edge + field->mNbColumns * 3;
        } else {
            *e0 = edge + 5;
            *e1 = edge + 1;
            *e2 = edge;
        }
    } else {
        if (!(triangle & 1)) {
            *e0 = edge;
            *e1 = edge + 1;
            *e2 = edge + 2;
        } else {
            *e0 = edge + field->mNbColumns * 3;
            *e1 = edge + 1;
            *e2 = edge + 5;
        }
    }
}

// a triangle's three vertices (the cell's corners in its tessellation)
extern "C" void getTriangleVertexIndices__11HeightFieldCFUiRUiRUiRUi(const HeightField* field, u32 triangle, u32* v0, u32* v1, u32* v2)
{
    u32 cell = triangle >> 1;
    if (field->getSample(cell).tessFlag) {
        if (!(triangle & 1)) {
            *v0 = cell + field->mNbColumns;
            *v1 = cell;
            *v2 = cell + field->mNbColumns + 1;
        } else {
            *v0 = cell + 1;
            *v1 = cell + field->mNbColumns + 1;
            *v2 = cell;
        }
    } else {
        if (!(triangle & 1)) {
            *v0 = cell;
            *v1 = cell + 1;
            *v2 = cell + field->mNbColumns;
        } else {
            *v0 = cell + field->mNbColumns + 1;
            *v1 = cell + field->mNbColumns;
            *v2 = cell + 1;
        }
    }
}

// the near phase entry for the sphere / height field pair
extern "C" void contactSphereHeightField(SphereShape* sphere, HeightFieldShape* shape, NearPhasePairCache* cache)
{
    contactSphereHeightField_Default(sphere, shape, cache);
}
