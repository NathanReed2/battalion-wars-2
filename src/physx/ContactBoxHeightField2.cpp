// ContactBoxHeightField2.cpp: a box against a height field (the overlap test, the segment trace against the surface,
// the box's contacts).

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

// SDK inlines called out of line: defined after their callers, or in other units
extern "C" inline const NxMat34* getAbsPoseInline__5ShapeCFv(const Shape* shape); // the shape's global pose
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v);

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
extern "C" inline f32* __vc__6NxVec3Fi(NxVec3* v, int i);
// The box's corners as signs, three per corner, and its edges as corner pairs
extern const f32 sBoxCornerSigns[8 * 3] = {
    -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f,
    1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f, 1.0f,  1.0f, -1.0f, 1.0f,  1.0f, 1.0f,
};
extern const s8 sBoxEdgeCornerPairs[12 * 2] = {
    0, 1, 1, 3, 3, 2, 2, 0, 4, 5, 5, 7, 7, 6, 6, 4, 0, 4, 1, 5, 2, 6, 3, 7,
};

extern "C" double floor(double);
extern "C" double ceil(double);

// the height field shape's field and pose
extern "C" inline const HeightField* getNvHeightFieldInline__16HeightFieldShapeCFv(const HeightFieldShape* shape)
{
    return shape->mpHeightField;
}

extern "C" inline const NxMat34* PxBoxGetExtents(const HeightFieldShape* shape)
{
    return &shape->mAbsPose;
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

// NxMath::max / min (fsel)
extern "C" inline f32 max__6NxMathFff(f32 a, f32 b)
{
    return a >= b ? a : b;
}

extern "C" inline f32 min__6NxMathFff(f32 a, f32 b)
{
    return a >= b ? b : a;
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

// What the segment test fills: the segment's direction and whether it meets the field
struct TriggerTraceLineCallback {
    TriggerTraceLineCallback(const NxVec3& d)
    {
        dir = d;
        hit = false;
    }

  NxVec3 dir;
  bool hit;
};

extern "C" inline void heightFieldShapeTraceSegmentTrigger(const HeightFieldShape* shape, const NxVec3* a, const NxVec3* b, TriggerTraceLineCallback* result);

extern const f32 gSqrt2; // sqrt(2)

// HeightFieldShape::surfaceHeight (HeightFieldShape.cpp's inline): the height at a along an edge, in shape space
static inline f32 segmentSurfaceHeight(const HeightFieldShape* shape, f32 h0, f32 h1, f32 a)
{
    return shape->mHeightScale * (a * (h1 - h0) + h0);
}

// The segment test's edge check: the walk's point at height y against the surface between
// h0 and h1 at a; below it (above it for a field of positive thickness) on a solid boundary or convex edge is a hit
static inline bool segmentCrossEdge(const HeightFieldShape* shape, TriggerTraceLineCallback* result, f32 h0, f32 h1, f32 a, f32 y,
                                    NxU32 edge)
{
    f32 thickness = shape->mpHeightField->getVerticalExtent();
    f32 height = segmentSurfaceHeight(shape, h0, h1, a);
    f32 dist = y - height;
    if ((thickness <= 0.0f && dist < 0.0f) || (shape->mpHeightField->getVerticalExtent() > 0.0f && dist > 0.0f)) {
        if (((HeightFieldShape*)shape)->getEdgeSolidTriangle(edge) != 0xFFFFFFFF && shape->isBoundaryOrConvexEdge(edge)) {
            result->hit = true;
            return false;
        }
    }
    return true;
}

// The four crossings of the walk (false: a hit, stop)
static inline bool segmentCrossDiagonal2(const HeightFieldShape* shape, int row, int col, TriggerTraceLineCallback* result, f32 a,
                                         f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shape->mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (!shape->mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns + 1).height;
    return segmentCrossEdge(shape, result, h0, h1, a, y, vertex * 3 + 1);
}

static inline bool segmentCrossDiagonal1(const HeightFieldShape* shape, int row, int col, TriggerTraceLineCallback* result, f32 a,
                                         f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shape->mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (shape->mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex + 1).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    return segmentCrossEdge(shape, result, h0, h1, a, y, vertex * 3 + 1);
}

static inline bool segmentCrossColumnLine(const HeightFieldShape* shape, int row, int col, TriggerTraceLineCallback* result,
                                          f32 a, f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shape->mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 1) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    return segmentCrossEdge(shape, result, h0, h1, a, y, vertex * 3 + 2);
}

static inline bool segmentCrossRowLine(const HeightFieldShape* shape, int row, int col, TriggerTraceLineCallback* result, f32 a,
                                       f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shape->mpHeightField;
    if (row > field->mNbRows - 1) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + 1).height;
    return segmentCrossEdge(shape, result, h0, h1, a, y, vertex * 3);
}

// a box shape's extents
extern "C" inline const NxVec3* getDimensionsRef__8BoxShapeCFv(const BoxShape* box)
{
    return &box->mDimensions;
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

// a vector's component
extern "C" inline f32* __vc__6NxVec3Fi(NxVec3* v, int i)
{
    return &(&v->x)[i];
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

void face(int i0, int i1, int i2, NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, const NxVec3& pmE, f32* lineParam, f32& sqrDistance);

// a box (in the field's shape space) against a height field: false when all its corners are beyond the field's
// surface plane; true when a corner over the field is under the surface on a solid triangle, an edge meets the field
// or a boundary or convex vertex of the cells under the box is inside it
extern "C" bool heightFieldShapeOverlapsBox(HeightFieldShape* shape, const NxBox* box)
{
    NxU32 i;
    const HeightField* field = getNvHeightFieldInline__16HeightFieldShapeCFv(shape);
    NxVec3 local[8];
    for (i = 0; i < 8; i++) {
        local[i] = NxVec3(sBoxCornerSigns[i * 3] * ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->x,
                          sBoxCornerSigns[i * 3 + 1] * ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->y,
                          sBoxCornerSigns[i * 3 + 2] * ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->z);
    }
    NxVec3 world[8];
    for (i = 0; i < 8; i++) {
        world[i] = box->rotation * local[i] + box->center;
    }
    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
        f32 top = world[0].y;
        for (i = 1; i < 8; i++) {
            top = max__6NxMathFff(top, world[i].y);
        }
        if (top < getVerticalExtent__11HeightFieldCFv(field)) {
            return false;
        }
    } else {
        f32 bottom = world[0].y;
        for (i = 1; i < 8; i++) {
            bottom = min__6NxMathFff(bottom, world[i].y);
        }
        if (bottom > getVerticalExtent__11HeightFieldCFv(field)) {
            return false;
        }
    }
    for (i = 0; i < 8; i++) {
        if (isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, world[i].x, world[i].z)) {
            f32 d = world[i].y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, world[i].x, world[i].z);
            if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && d < 0.0f) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && d > 0.0f)) {
                if (((HeightFieldShape*)shape)->getSolidTriangleAt(world[i].x, world[i].z) != 0xFFFFFFFF) {
                    return true;
                }
            }
        }
    }
    for (i = 0; i < 12; i++) {
        NxVec3 a(world[sBoxEdgeCornerPairs[i * 2]]);
        NxVec3 b(world[sBoxEdgeCornerPairs[i * 2 + 1]]);
        TriggerTraceLineCallback result(b - a);
        heightFieldShapeTraceSegmentTrigger(shape, &a, &b, &result);
        if (result.hit) {
            return true;
        }
    }
    NxMat34 inverse(true);
    NxMat34 pose(box->rotation, box->center);
    pose.getInverseRT(inverse);
    f32 minX, minZ, maxX, maxZ;
    minX = 3.402823466e+38f;
    minZ = 3.402823466e+38f;
    maxX = NX_MIN_REAL;
    maxZ = NX_MIN_REAL;
    for (i = 0; i < 8; i++) {
        if (world[i].x < minX) {
            minX = world[i].x;
        }
        if (world[i].z < minZ) {
            minZ = world[i].z;
        }
        if (world[i].x > maxX) {
            maxX = world[i].x;
        }
        if (world[i].z > maxZ) {
            maxZ = world[i].z;
        }
    }
    f32 invRow = 1.0f / getRowScaleInline__16HeightFieldShapeCFv(shape);
    f32 invColumn = 1.0f / getColumnScaleInline__16HeightFieldShapeCFv(shape);
    u32 row0 = getMinRow__11HeightFieldCFf(field, minX * invRow);
    u32 row1 = getMaxRow__11HeightFieldCFf(field, maxX * invRow);
    u32 column0 = getMinColumn__11HeightFieldCFf(field, minZ * invColumn);
    u32 column1 = getMaxColumn__11HeightFieldCFf(field, maxZ * invColumn);
    for (u32 row = row0; row <= row1; row++) {
        for (u32 column = column0; column <= column1; column++) {
            NxU32 vertex = column + row * field->getColumnCount();
            if (shape->isBoundaryOrConvexVertex(vertex)) {
                NxVec3 p((f32)row * getRowScaleInline__16HeightFieldShapeCFv(shape), getHeightScaleInline__16HeightFieldShapeCFv(shape) * field->getHeight(vertex),
                         (f32)column * getColumnScaleInline__16HeightFieldShapeCFv(shape));
                NxVec3 q = inverse * p;
                if (absInline__6NxMathFf(q.x) - ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->x < 0.0f) {
                    if (absInline__6NxMathFf(q.y) - ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->y < 0.0f) {
                        if (absInline__6NxMathFf(q.z) - ((const NxVec3*)PxBoxGetExtents((const HeightFieldShape*)box))->z < 0.0f) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// whether the segment a-b (shape space) meets the field's surface on a solid boundary or convex edge:
// HeightFieldShape::traceSegment's walk over the cells it crosses (row lines, column lines, both diagonals) with the
// crossing tests inlined; result->hit set on the first
extern "C" inline void heightFieldShapeTraceSegmentTrigger(const HeightFieldShape* shape, const NxVec3* start, const NxVec3* end,
                            TriggerTraceLineCallback* result)
{
    f32 x = start->x * shape->mInvRowScale;
    f32 z = start->z * shape->mInvColumnScale;
    f32 sy = start->y;
    f32 ex = end->x * shape->mInvRowScale;
    f32 ez = end->z * shape->mInvColumnScale;
    f32 ey = end->y;
    f32 dx = ex - x;
    f32 dz = ez - z;
    f32 dy = ey - sy;
    int row = (int)(f32)floor(x);
    int col = (int)(f32)floor(z);

    f32 invDx = fabsf(dx) > 1.1920929e-7f ? 1.0f / fabsf(dx) : 3.402823466e+38f;
    f32 invDz = fabsf(dz) > 1.1920929e-7f ? 1.0f / fabsf(dz) : 3.402823466e+38f;
    f32 fx, fz;
    f32 d1 = (dx + dz) / gSqrt2;
    fx = x - (f32)row;
    fz = z - (f32)col;
    f32 invD1 = fabsf(d1) > 1.1920929e-7f ? 1.0f / fabsf(d1) : 3.402823466e+38f;
    f32 t1 = fabsf(dx + dz) > 1.1920929e-7f ? (1.0f - fx - fz) * fabsf(d1) / (dz + dx) : 3.402823466e+38f;
    f32 d2 = (dz - dx) / gSqrt2;
    f32 invD2 = fabsf(d2) > 1.1920929e-7f ? 1.0f / fabsf(d2) : 3.402823466e+38f;
    f32 t2 = fabsf(dz - dx) > 1.1920929e-7f ? (fx - fz) * fabsf(d2) / (dz - dx) : 3.402823466e+38f;

    if (dx > 0.0f) {
        fx = 1.0f - fx;
    }
    if (dz > 0.0f) {
        fz = 1.0f - fz;
    }
    if (t1 < 0.0f) {
        t1 += 0.70710677f;
    }
    if (t2 < 0.0f) {
        t2 += 0.70710677f;
    }

    f32 t = 0.0f;
    f32 y = sy;
    if (3.402823466e+38f == invD2 || 3.402823466e+38f == invD1 || 3.402823466e+38f == invDz || 3.402823466e+38f == invDx) {
        return;
    }
    while (t - 1.0f < 1.1920929e-7f) {
        f32 sx = fx * invDx;
        f32 sz = fz * invDz;
        f32 s1 = t1 * invD1;
        f32 s2 = t2 * invD2;
        if (sx <= sz && sx <= s1 && sx <= s2) {
            t += sx;
            if (t > 1.0f) {
                return;
            }
            y = dy * sx + y;
            fz -= sx * fabsf(dz);
            t1 -= sx * fabsf(d1);
            t2 -= sx * fabsf(d2);
            fx = 0.0f;
            if (dx > 0.0f) {
                row++;
                if (!segmentCrossRowLine(shape, row, col, result, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            } else {
                if (!segmentCrossRowLine(shape, row--, col, result, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            }
        } else if (sz <= sx && sz <= s1 && sz <= s2) {
            t += sz;
            if (t > 1.0f) {
                return;
            }
            y = dy * sz + y;
            fx -= sz * fabsf(dx);
            t1 -= sz * fabsf(d1);
            t2 -= sz * fabsf(d2);
            fz = 0.0f;
            if (dz > 0.0f) {
                col++;
                if (!segmentCrossColumnLine(shape, row, col, result, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            } else {
                if (!segmentCrossColumnLine(shape, row, col--, result, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            }
        } else if (s1 <= s2) {
            t += s1;
            if (t > 1.0f) {
                return;
            }
            y = dy * s1 + y;
            fx -= s1 * fabsf(dx);
            fz -= s1 * fabsf(dz);
            t2 -= s1 * fabsf(d2);
            t1 = 0.0f;
            if (!segmentCrossDiagonal1(shape, row, col, result, dx > 0.0f ? 1.0f - fx : fx, y)) {
                return;
            }
        } else {
            t += s2;
            if (t > 1.0f) {
                return;
            }
            y = dy * s2 + y;
            fx -= s2 * fabsf(dx);
            fz -= s2 * fabsf(dz);
            t1 -= s2 * fabsf(d1);
            t2 = 0.0f;
            if (!segmentCrossDiagonal2(shape, row, col, result, dx > 0.0f ? 1.0f - fx : fx, y)) {
                return;
            }
        }
        fx = fx > 0.0f ? fx : 1.0f;
        fz = fz > 0.0f ? fz : 1.0f;
        t1 = t1 > 0.0f ? t1 : 0.70710677f;
        t2 = t2 > 0.0f ? t2 : 0.70710677f;
    }
}

// a box shape against a height field shape: the box in the field's shape space
extern "C" bool triggerBoxHeightField(Shape* shapeA, HeightFieldShape* shape)
{
    BoxShape* boxShape = static_cast<BoxShape*>(shapeA);
    NxMat34 inverse(true);
    const NxMat34& shapePose = *getAbsPoseInline__5ShapeCFv(shape);
    inverseRTThisFirst(shapePose, inverse);
    NxMat34 pose = PxMultiplyMat34(inverse, *boxShape->getAbsPose());
    NxBox box;
    box.center = pose.translation;
    box.extents = *getDimensionsRef__8BoxShapeCFv(boxShape);
    box.rotation = pose.rotation;
    return heightFieldShapeOverlapsBox(shape, &box);
}

// a point (in a box's frame, half extents) moving along dir against the box's six faces: false when it is
// outside one of them; else the normal and depth of the face it is deepest behind when that is also the face it entered
// last, else the direction itself and the entry depth along it
extern "C" bool PxMovingPointInBox(const NxVec3* point, const NxVec3* dir, const NxVec3* extents, NxVec3* normal, f32* depth)
{
    f32 best = NX_MIN_REAL;
    f32 bestT = NX_MIN_REAL;
    NxVec3 bestNormal;
    int bestFace = -1;
    int entryFace = -2;
    for (u32 i = 0; i < 6; i++) {
        u32 axis = i % 3;
        f32 sign = i > 2 ? -1.0f : 1.0f;
        NxVec3 face(0.0f, 0.0f, 0.0f);
        NxVec3 unused(0.0f, 0.0f, 0.0f); // unused
        *__vc__6NxVec3Fi(&face, axis) = sign;
        f32 dn = face[axis] * (*dir)[axis];
        f32 d = face[axis] * ((*point)[axis] - sign * (*extents)[axis]);
        if (d >= 0.0f) {
            return false;
        }
        if (dn > 0.0f) {
            if (d > best) {
                best = d;
                bestFace = i;
                bestNormal = face;
            }
            f32 t = d / dn;
            if (t > bestT) {
                bestT = t;
                entryFace = i;
            }
        }
    }
    if (bestFace == entryFace) {
        *normal = bestNormal;
        *depth = -best;
    } else {
        *normal = *dir;
        *depth = -bestT;
    }
    return true;
}

// a box shape's contacts with a height field shape: the box's corners in the
// field's shape space; none when the box is wholly off the surface's side (its bounds, then the extreme height of the
// samples under it); each corner under the surface on a solid triangle (the face normal, the depth along it); each edge
// that reaches the extreme height walked over the cells (HeightFieldShape::traceSegment's contact walk); each boundary or
// convex vertex under the box inside it
// The counters are function-level variables: later loops reuse them, and the last walk steps row0 itself
extern "C" void contactBoxHeightField(BoxShape* box, HeightFieldShape* shape, NearPhasePairCache* cache)
{
    NxU32 i;
    const HeightField* field = getNvHeightFieldInline__16HeightFieldShapeCFv(shape);
    NxMat34 inverse(true);
    (getAbsPoseInline__5ShapeCFv(shape))->getInverseRT(inverse);
    NxMat34 local = PxMultiplyMat34(inverse, *box->getAbsPose());
    NxVec3 corners[8];
    for (i = 0; i < 8; i++) {
        corners[i] = NxVec3(sBoxCornerSigns[i * 3] * box->getDimensions().x,
                                                               sBoxCornerSigns[i * 3 + 1] * box->getDimensions().y,
                                                               sBoxCornerSigns[i * 3 + 2] * box->getDimensions().z);
    }
    NxVec3 world[8];
    for (i = 0; i < 8; i++) {
        world[i] = local * corners[i];
    }
    NxVec3 minimum(world[0]);
    NxVec3 maximum(world[0]);
    for (i = 1; i < 8; i++) {
        for (u32 j = 0; j < 3; j++) {
            *__vc__6NxVec3Fi(&minimum, j) = min__6NxMathFff(*__vc__6NxVec3Fi(&minimum, j), *__vc__6NxVec3Fi(&world[i], j));
            *__vc__6NxVec3Fi(&maximum, j) = max__6NxMathFff(*__vc__6NxVec3Fi(&maximum, j), *__vc__6NxVec3Fi(&world[i], j));
        }
    }
    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
        if (maximum.y < getVerticalExtent__11HeightFieldCFv(field)) {
            return;
        }
    } else {
        if (minimum.y > getVerticalExtent__11HeightFieldCFv(field)) {
            return;
        }
    }

    f32 extreme = getVerticalExtent__11HeightFieldCFv(field) <= 0.0f ? NX_MIN_REAL : 3.402823466e+38f;
    f32 invRow = 1.0f / getRowScaleInline__16HeightFieldShapeCFv(shape);
    f32 invColumn = 1.0f / getColumnScaleInline__16HeightFieldShapeCFv(shape);
    u32 row0;
    u32 row1;
    if (getRowScaleInline__16HeightFieldShapeCFv(shape) < 0.0f) {
        row0 = getMinRow__11HeightFieldCFf(field, maximum.x * invRow);
        row1 = getMaxRow__11HeightFieldCFf(field, minimum.x * invRow);
    } else {
        row0 = getMinRow__11HeightFieldCFf(field, minimum.x * invRow);
        row1 = getMaxRow__11HeightFieldCFf(field, maximum.x * invRow);
    }
    u32 column0;
    u32 column1;
    if (getColumnScaleInline__16HeightFieldShapeCFv(shape) < 0.0f) {
        column0 = getMinColumn__11HeightFieldCFf(field, maximum.z * invColumn);
        column1 = getMaxColumn__11HeightFieldCFf(field, minimum.z * invColumn);
    } else {
        column0 = getMinColumn__11HeightFieldCFf(field, minimum.z * invColumn);
        column1 = getMaxColumn__11HeightFieldCFf(field, maximum.z * invColumn);
    }
    u32 row;
    u32 column;
    for (row = row0; row <= row1; row++) {
        for (column = column0; column <= column1; column++) {
            f32 height = field->getHeight(column + row * field->getColumnCount());
            if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
                extreme = max__6NxMathFff(extreme, height);
            } else {
                extreme = min__6NxMathFff(extreme, height);
            }
        }
    }
    extreme *= getHeightScaleInline__16HeightFieldShapeCFv(shape);
    if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
        if (minimum.y > extreme) {
            return;
        }
    } else if (maximum.y < extreme) {
        return;
    }

    for (i = 0; i < 8; i++) {
        bool beyond;
        if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
            beyond = world[i].y < extreme;
        } else {
            beyond = world[i].y > extreme;
        }
        if (beyond && isShapePointOnHeightFieldInline__16HeightFieldShapeCFff(shape, world[i].x, world[i].z)) {
            f32 dist = world[i].y - getHeightAtShapePointInline__16HeightFieldShapeCFff(shape, world[i].x, world[i].z);
            if ((getVerticalExtent__11HeightFieldCFv(field) <= 0.0f && dist < 0.0f) || (getVerticalExtent__11HeightFieldCFv(field) > 0.0f && dist > 0.0f)) {
                NxU32 triangle = ((HeightFieldShape*)shape)->getSolidTriangleAt(world[i].x, world[i].z);
                if (triangle != 0xFFFFFFFF) {
                    u16 material = field->getTriangleMaterial(triangle);
                    NxVec3 normal;
                    normal = getNormalAtShapePointInline__16HeightFieldShapeCFff(shape, world[i].x, world[i].z);
                    normal.normalize();
                    cache->addContact(box, shape, normal.y * dist, *box->getAbsPose() * corners[i],
                                      getAbsPoseInline__5ShapeCFv(shape)->rotation * normal, box->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                      triangle);
                }
            }
        }
    }

    for (i = 0; i < 12; i++) {
        const NxVec3& p0 = world[sBoxEdgeCornerPairs[i * 2]];
        const NxVec3& p1 = world[sBoxEdgeCornerPairs[i * 2 + 1]];
        if (getVerticalExtent__11HeightFieldCFv(field) <= 0.0f) {
            if (p0.y > extreme && p1.y > extreme) {
                continue;
            }
        } else if (p0.y < extreme && p1.y < extreme) {
            continue;
        }
        ContactTraceLineCallback trace(p1 - p0, box, cache);
        shape->traceSegment(p0, p1, &trace);
    }

    NxMat34 inverseLocal(true);
    local.getInverseRT(inverseLocal);
    for (; row0 <= row1; row0++) {
        for (column = column0; column <= column1; column++) {
            NxU32 vertex = column + row0 * field->getColumnCount();
            if (shape->isBoundaryOrConvexVertex(vertex)) {
                NxVec3 v((f32)row0 * getRowScaleInline__16HeightFieldShapeCFv(shape), getHeightScaleInline__16HeightFieldShapeCFv(shape) * field->getHeight(vertex),
                        (f32)column * getColumnScaleInline__16HeightFieldShapeCFv(shape));
                NxVec3 q = inverseLocal * v;
                if (absInline__6NxMathFf(q.x) - getDimensionsRef__8BoxShapeCFv(box)->x < 0.0f && absInline__6NxMathFf(q.y) - getDimensionsRef__8BoxShapeCFv(box)->y < 0.0f &&
                    absInline__6NxMathFf(q.z) - getDimensionsRef__8BoxShapeCFv(box)->z < 0.0f) {
                    NxVec3 normal(getVerticalExtent__11HeightFieldCFv(field) <= 0.0f ? shape->getVertexNormal(vertex)
                                                 : __mi__6NxVec3CFv(&shape->getVertexNormal(vertex)));
                    normal.normalize();
                    NxVec3 boxNormal = inverseLocal.rotation * normal;
                    NxVec3 hitNormal;
                    f32 depth;
                    if (PxMovingPointInBox(&q, &__mi__6NxVec3CFv(&boxNormal), getDimensionsRef__8BoxShapeCFv(box), &hitNormal, &depth)) {
                        NxVec3 dir = local.rotation * __mi__6NxVec3CFv(&hitNormal);
                        shape->clipDirectionAtVertex(dir, vertex);
                        if (!(dir.dot(normal) < 1.1920929e-7f)) {
                            dir.normalize();
                            NxU32 triangle = ((HeightFieldShape*)shape)->getVertexSolidTriangle(vertex);
                            u16 material = field->getTriangleMaterial(triangle);
                            cache->addContact(box, shape, -depth, *getAbsPoseInline__5ShapeCFv(shape) * v,
                                              getAbsPoseInline__5ShapeCFv(shape)->rotation * dir, box->getMaterial(), material | getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(shape), 0xFFFFFFFF,
                                              triangle);
                        }
                    }
                }
            }
        }
    }
}
