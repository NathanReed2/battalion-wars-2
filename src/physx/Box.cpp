// Geometry helpers (box tables, tests and conversions), the foundation object and the default allocator.
#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat34.h"
#include "physx/NxMatInline.h"
#include "physx/NxPlane.h"
#include "physx/NxUserAllocatorDefault.h"
#include "physx/NxUserOutputStream.h"
#include "physx/FoundationSDK.h"
#include "physx/px_libc.h"
#include "physx/DebugRenderable.h"

// one component of a vector, read through an inline
static inline f32 zOf(const NxVec3& v) { return v.z; }

extern "C" double __fabs(double); // the fabs instruction
extern "C" int getNumObservers(void*);                      // Observable: the number of observers
extern "C" void PxTlsInit();                          // FPU
extern "C" void PxTlsShutdown();                          // FPU

// Point inside the box (strict)
extern "C" bool boxContainsPoint(NxBox box, NxVec3 point)
{
    NxVec3 d;
    d.x = point.x - box.center.x;
    d.y = point.y - box.center.y;
    d.z = point.z - box.center.z;

    f32 p = d.x * box.rotation.m[0][0] + d.y * box.rotation.m[1][0] + d.z * box.rotation.m[2][0];
    if (p >= box.extents.x || p <= -box.extents.x) {
        return false;
    }
    p = d.x * box.rotation.m[0][1] + d.y * box.rotation.m[1][1] + d.z * box.rotation.m[2][1];
    if (p >= box.extents.y || p <= -box.extents.y) {
        return false;
    }
    p = d.x * box.rotation.m[0][2] + d.y * box.rotation.m[1][2] + d.z * box.rotation.m[2][2];
    if (p >= box.extents.z || p <= -box.extents.z) {
        return false;
    }
    return true;
}

// NxBounds3::getCenter / getExtents (in place: the sum, then *= 0.5) and NxMat34::multiply(src, dst) with
// its operator* (a temporary vector)
static inline void boundsCenter(const NxBounds3& b, NxVec3& center)
{
    center.x = b.min.x + b.max.x;
    center.y = b.min.y + b.max.y;
    center.z = b.min.z + b.max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
}

static inline void boundsExtents(const NxBounds3& b, NxVec3& extents)
{
    extents.x = b.max.x - b.min.x;
    extents.y = b.max.y - b.min.y;
    extents.z = b.max.z - b.min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
}

static inline void poseMul(const NxMat34& m, const NxVec3& src, NxVec3& dst)
{
    dst.x = m.rotation.m[0][0] * src.x + m.rotation.m[1][0] * src.y + m.rotation.m[2][0] * src.z;
    dst.y = m.rotation.m[0][1] * src.x + m.rotation.m[1][1] * src.y + m.rotation.m[2][1] * src.z;
    dst.z = m.rotation.m[0][2] * src.x + m.rotation.m[1][2] * src.y + m.rotation.m[2][2] * src.z;
    dst.x += m.translation.x;
    dst.y += m.translation.y;
    dst.z += m.translation.z;
}

static inline NxVec3 poseTimes(const NxMat34& m, const NxVec3& src)
{
    NxVec3 tmp;
    poseMul(m, src, tmp);
    return tmp;
}

// Box from a bounds pair and a pose: the bounds' centre and extents written into the box in place, then the centre
// moved by the pose through a temporary, then the rotation
// bounds and pose are const pointers: the only caller is the PxBoxFromBoundsPose forwarder, which passes its own on
extern "C" void PxBoxFromBoundsPose(NxBox* box, const NxBounds3* bounds, const NxMat34* pose)
{
    boundsCenter(*bounds, box->center);
    boundsExtents(*bounds, box->extents);
    box->center = poseTimes(*pose, box->center);
    box->rotation = pose->rotation;
}

// The six face planes of a box (normal out of the face, distance = -(normal . point on the face)),
// as ICE's OBB::ComputePlanes: the axes by getColumn, the normals (axis / -axis), the axes scaled in place by the
// extents, the face points as sums, then the distances
static inline void vScaleIn(NxVec3& a, f32 s) { a.x *= s; a.y *= s; a.z *= s; }
extern "C" bool PxBoxFacePlanes(const NxBox* box, NxPlane* planes)
{
    if (planes == 0) {
        return false;
    }
    NxVec3 axis0, axis1, axis2;
    axis0.x = box->rotation.m[0][0];
    axis0.y = box->rotation.m[1][0];
    axis0.z = box->rotation.m[2][0];
    axis1.x = box->rotation.m[0][1];
    axis1.y = box->rotation.m[1][1];
    axis1.z = box->rotation.m[2][1];
    axis2.x = box->rotation.m[0][2];
    axis2.y = box->rotation.m[1][2];
    axis2.z = box->rotation.m[2][2];
    planes[0].normal = axis0;
    planes[1].normal = nxVecNeg(axis0);
    planes[2].normal = axis1;
    planes[3].normal = nxVecNeg(axis1);
    planes[4].normal = axis2;
    planes[5].normal = nxVecNeg(axis2);
    vScaleIn(axis0, box->extents.x);
    vScaleIn(axis1, box->extents.y);
    vScaleIn(axis2, box->extents.z);
    NxVec3 p0 = nxVecPlus(box->center, axis0);
    NxVec3 p1 = nxVecMinus(box->center, axis0);
    NxVec3 p2 = nxVecPlus(box->center, axis1);
    NxVec3 p3 = nxVecMinus(box->center, axis1);
    NxVec3 p4 = nxVecPlus(box->center, axis2);
    NxVec3 p5 = nxVecMinus(box->center, axis2);
    planes[0].distance = -nxDot(planes[0].normal, p0);
    planes[1].distance = -nxDot(planes[1].normal, p1);
    planes[2].distance = -nxDot(planes[2].normal, p2);
    planes[3].distance = -nxDot(planes[3].normal, p3);
    planes[4].distance = -nxDot(planes[4].normal, p4);
    planes[5].distance = -nxDot(planes[5].normal, p5);
    return true;
}

// The 8 corners of a box, as ICE's OBB::ComputePoints: the scaled axes; centre -/+ axis 0 into four corners
// each, then -/+ (axis 1 + axis 2) and -/+ (axis 1 - axis 2) in place
static inline void vSubIn(NxVec3& a, const NxVec3& b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; }
static inline void vAddIn(NxVec3& a, const NxVec3& b) { a.x += b.x; a.y += b.y; a.z += b.z; }

extern "C" bool PxBoxCorners(const NxBox* box, NxVec3* out)
{
    if (out == 0) {
        return false;
    }
    const NxVec3& center = box->center;
    NxVec3 axis0;
    axis0.x = box->rotation.m[0][0];
    axis0.y = box->rotation.m[1][0];
    axis0.z = box->rotation.m[2][0];
    NxVec3 axis1;
    axis1.x = box->rotation.m[0][1];
    axis1.y = box->rotation.m[1][1];
    axis1.z = box->rotation.m[2][1];
    NxVec3 axis2;
    axis2.x = box->rotation.m[0][2];
    axis2.y = box->rotation.m[1][2];
    axis2.z = box->rotation.m[2][2];
    vScaleIn(axis0, box->extents.x);
    vScaleIn(axis1, box->extents.y);
    vScaleIn(axis2, box->extents.z);
    out[0] = out[3] = out[4] = out[7] = nxVecMinus(center, axis0);
    out[1] = out[2] = out[5] = out[6] = nxVecPlus(center, axis0);

    NxVec3 tmp = nxVecPlus(axis1, axis2);
    vSubIn(out[0], tmp);
    vSubIn(out[1], tmp);
    vAddIn(out[6], tmp);
    vAddIn(out[7], tmp);

    tmp = nxVecMinus(axis1, axis2);
    vAddIn(out[2], tmp);
    vAddIn(out[3], tmp);
    vSubIn(out[4], tmp);
    vSubIn(out[5], tmp);
    return true;
}

// The 8 corner directions rotated by the box (ICE's OBB::ComputeVertexNormals)
extern "C" bool computeBoxVertexNormals(const NxBox* box, NxVec3* pts)
{
    static f32 VertexNormals[8][3] = { // each of length 1
        { -0.57735026f, -0.57735026f, -0.57735026f }, { 0.57735026f, -0.57735026f, -0.57735026f },
        { 0.57735026f, 0.57735026f, -0.57735026f },   { -0.57735026f, 0.57735026f, -0.57735026f },
        { -0.57735026f, -0.57735026f, 0.57735026f },  { 0.57735026f, -0.57735026f, 0.57735026f },
        { 0.57735026f, 0.57735026f, 0.57735026f },    { -0.57735026f, 0.57735026f, 0.57735026f }
    };
    if (pts == 0) {
        return false;
    }
    const NxVec3* normals = (const NxVec3*)VertexNormals;
    for (NxU32 i = 0; i < 8; i++) {
        box->rotation.multiply(normals[i], pts[i]);
    }
    return true;
}

// Unit-cube edges, faces and related tables
u32 gBoxEdges[24] = { 0, 1, 1, 2, 2, 3, 3, 0, 7, 6, 6, 5, 5, 4, 4, 7, 1, 5, 6, 2, 3, 7, 4, 0 }; // 12 edges as corner pairs
int gBoxEdgesAxes[12] = { 1, 2, -1, -2, 1, -2, -1, 2, 3, -3, 3, -3 };
u32 gBoxTriangles[36] = { 0, 2, 1, 0, 3, 2, 1, 6, 5, 1, 2, 6, 5, 7, 4, 5, 6, 7, 4, 3, 0, 4, 7, 3, 3, 6, 2, 3, 7, 6, 5, 0, 1, 5, 4, 0 };
f32 gBoxLocalEdgeNormals[12][3] = { // the 12 edge midpoint directions, each of length 1
    { 0.0f, -0.70710677f, -0.70710677f }, { 0.70710677f, 0.0f, -0.70710677f }, { 0.0f, 0.70710677f, -0.70710677f },
    { -0.70710677f, 0.0f, -0.70710677f }, { 0.0f, 0.70710677f, 0.70710677f },  { 0.70710677f, 0.0f, 0.70710677f },
    { 0.0f, -0.70710677f, 0.70710677f },  { -0.70710677f, 0.0f, 0.70710677f }, { 0.70710677f, -0.70710677f, 0.0f },
    { 0.70710677f, 0.70710677f, 0.0f },   { -0.70710677f, 0.70710677f, 0.0f }, { -0.70710677f, -0.70710677f, 0.0f }
};
u32 gBoxQuads[24] = { 1, 2, 6, 5, 2, 3, 7, 6, 4, 5, 6, 7, 0, 4, 7, 3, 0, 1, 5, 4, 0, 3, 2, 1 }; // 6 faces
u32 gBoxVertexToQuads[24] = { 3, 4, 5, 0, 4, 5, 0, 1, 5, 1, 3, 5, 2, 3, 4, 0, 2, 4, 0, 1, 2, 1, 2, 3 };

extern "C" u32* getBoxEdges() { return gBoxEdges; }
extern "C" int* getBoxEdgesAxes() { return gBoxEdgesAxes; }
extern "C" u32* getBoxTriangles() { return gBoxTriangles; }
extern "C" NxVec3* getBoxLocalEdgeNormals() { return (NxVec3*)gBoxLocalEdgeNormals; }

// Edge direction n of the table turned by the box rotation
extern "C" void computeBoxWorldEdgeNormal(NxBox* box, int n, NxVec3* out)
{
    NxVec3* t = getBoxLocalEdgeNormals() + n;
    f32 x = box->rotation.m[0][0] * t->x + box->rotation.m[1][0] * t->y + box->rotation.m[2][0] * t->z;
    f32 y = box->rotation.m[0][1] * t->x + box->rotation.m[1][1] * t->y + box->rotation.m[2][1] * t->z;
    f32 z = box->rotation.m[0][2] * t->x + box->rotation.m[1][2] * t->y + box->rotation.m[2][2] * t->z;
    out->x = x;
    out->y = y;
    out->z = z;
}

// The capsule around a box (ICE's ComputeLSS): the largest half size picks the axis; radius the mean of the other
// two; the end points the centre -/+ the axis times (half size - radius)
static inline int largestAxis(const NxVec3& v)
{
    const f32* vals = &v.x;
    int m = 0;
    if (vals[1] > vals[m]) {
        m = 1;
    }
    if (vals[2] > vals[m]) {
        m = 2;
    }
    return m;
}

extern "C" void PxCapsuleAroundBox(const NxBox* box, NxCapsule* capsule)
{
    NxVec3 axis0;
    axis0.x = box->rotation.m[0][0];
    axis0.y = box->rotation.m[1][0];
    axis0.z = box->rotation.m[2][0];
    NxVec3 axis1;
    axis1.x = box->rotation.m[0][1];
    axis1.y = box->rotation.m[1][1];
    axis1.z = box->rotation.m[2][1];
    NxVec3 axis2;
    axis2.x = box->rotation.m[0][2];
    axis2.y = box->rotation.m[1][2];
    axis2.z = box->rotation.m[2][2];

    switch (largestAxis(box->extents)) {
    case 0:
        capsule->radius = (box->extents.y + box->extents.z) * 0.5f;
        capsule->start = nxVecPlus(box->center, nxVecScaled(axis0, box->extents.x - capsule->radius));
        capsule->end = nxVecMinus(box->center, nxVecScaled(axis0, box->extents.x - capsule->radius));
        break;
    case 1:
        capsule->radius = (box->extents.x + box->extents.z) * 0.5f;
        capsule->start = nxVecPlus(box->center, nxVecScaled(axis1, box->extents.y - capsule->radius));
        capsule->end = nxVecMinus(box->center, nxVecScaled(axis1, box->extents.y - capsule->radius));
        break;
    case 2:
        capsule->radius = (box->extents.x + box->extents.y) * 0.5f;
        capsule->start = nxVecPlus(box->center, nxVecScaled(axis2, box->extents.z - capsule->radius));
        capsule->end = nxVecMinus(box->center, nxVecScaled(axis2, box->extents.z - capsule->radius));
        break;
    }
}

// Inverse of a rotation + translation: the translation is taken from src on both paths, so in place
// (dst == src) it gives -(R^T t), a copy -(R t)
extern "C" void invertPRMatrix(NxMat34* dst, NxMat34* src)
{
    if (dst != src) {
        dst->rotation.m[0][0] = src->rotation.m[0][0];
        dst->rotation.m[0][1] = src->rotation.m[1][0];
        dst->rotation.m[0][2] = src->rotation.m[2][0];
        dst->rotation.m[1][0] = src->rotation.m[0][1];
        dst->rotation.m[1][1] = src->rotation.m[1][1];
        dst->rotation.m[1][2] = src->rotation.m[2][1];
        dst->rotation.m[2][0] = src->rotation.m[0][2];
        dst->rotation.m[2][1] = src->rotation.m[1][2];
        dst->rotation.m[2][2] = src->rotation.m[2][2];
    } else {
        f32 t21;
        f32 t20;
        f32 t10;
        t10 = dst->rotation.m[1][0];
        dst->rotation.m[1][0] = src->rotation.m[0][1];
        dst->rotation.m[0][1] = t10;
        t20 = dst->rotation.m[2][0];
        dst->rotation.m[2][0] = src->rotation.m[0][2];
        dst->rotation.m[0][2] = t20;
        t21 = dst->rotation.m[2][1];
        dst->rotation.m[2][1] = src->rotation.m[1][2];
        dst->rotation.m[1][2] = t21;
    }
    dst->translation.x = -(src->translation.x * src->rotation.m[0][0] + src->translation.y * src->rotation.m[0][1] + src->translation.z * src->rotation.m[0][2]);
    dst->translation.y = -(src->translation.x * src->rotation.m[1][0] + src->translation.y * src->rotation.m[1][1] + src->translation.z * src->rotation.m[1][2]);
    dst->translation.z = -(src->translation.x * src->rotation.m[2][0] + src->translation.y * src->rotation.m[2][1] + src->translation.z * src->rotation.m[2][2]);
}

// a box in the frame of mtx (NxBox::rotate: the extents, the centre as mtx * centre, the rotation as mtx.M * rot)
static inline void boxRotate(const NxBox& box, const NxMat34& mtx, NxBox& obb)
{
    obb.extents = box.extents;
    obb.center = nxVecPlus(nxMatTimes(mtx.rotation, box.center), mtx.translation);
    obb.rotation.multiply(mtx.rotation, box.rotation);
}

// The inverse of a box's pose (ICE's OBB::IsInside: the 4x4 of the box, then InvertPRMatrix)
static inline void boxInversePose(NxMat34& inverse, const NxBox& box)
{
    NxMat34 pose;
    pose.rotation = box.rotation;
    pose.translation = box.center;
    invertPRMatrix(&inverse, &pose);
}

// NxMath::abs
static inline double nxFabsD(double x) { return __fabs(x); }
static inline f32 nxFabsF(f32 x) { return (f32)nxFabsD((double)x); }
static inline f32 nxAbs(f32 a) { return nxFabsF(a); }

// Box a inside box b (ICE's OBB::IsInside): b's pose inverted, a taken into that frame (centre, extents, rotation),
// then a's reach along each axis of b against b's half size around the relative centre
extern "C" bool PxBoxInsideBox(const NxBox* a, const NxBox* b)
{
    NxMat34 inverse;
    inverse.translation.z = 0.0f;
    inverse.translation.y = 0.0f;
    inverse.translation.x = 0.0f;
    inverse.rotation.m[0][0] = 1.0f;
    inverse.rotation.m[0][1] = 0.0f;
    inverse.rotation.m[0][2] = 0.0f;
    inverse.rotation.m[1][0] = 0.0f;
    inverse.rotation.m[1][1] = 1.0f;
    inverse.rotation.m[1][2] = 0.0f;
    inverse.rotation.m[2][0] = 0.0f;
    inverse.rotation.m[2][1] = 0.0f;
    inverse.rotation.m[2][2] = 1.0f;
    boxInversePose(inverse, *b);
    NxBox rel;
    boxRotate(*a, inverse, rel);
    const NxMat33& mtx = rel.rotation;
    f32 f = nxAbs(a->extents.x * mtx.m[0][0]) + nxAbs(a->extents.y * mtx.m[1][0]) + nxAbs(a->extents.z * mtx.m[2][0]) - b->extents.x;
    if (f > rel.center.x) {
        return false;
    }
    if (-f < rel.center.x) {
        return false;
    }
    f = nxAbs(a->extents.x * mtx.m[0][1]) + nxAbs(a->extents.y * mtx.m[1][1]) + nxAbs(a->extents.z * mtx.m[2][1]) - b->extents.y;
    if (f > rel.center.y) {
        return false;
    }
    if (-f < rel.center.y) {
        return false;
    }
    f = nxAbs(a->extents.x * mtx.m[0][2]) + nxAbs(a->extents.y * mtx.m[1][2]) + nxAbs(a->extents.z * mtx.m[2][2]) - b->extents.z;
    if (f > rel.center.z) {
        return false;
    }
    if (-f < rel.center.z) {
        return false;
    }
    return true;
}

extern "C" u32* getBoxQuads() { return gBoxQuads; }
extern "C" u32* boxVertexToQuad(int n) { return gBoxVertexToQuads + n * 3; }

// Index of the component with the largest magnitude, compared on the float bits (sign cleared)
extern "C" u32 closestAxis(NxVec3* v)
{
    u32* bits = (u32*)v;
    u32 largest = 0;
    if ((bits[1] & 0x7FFFFFFF) > (bits[0] & 0x7FFFFFFF)) {
        largest = 1;
    }
    if ((bits[2] & 0x7FFFFFFF) > (bits[largest] & 0x7FFFFFFF)) {
        largest = 2;
    }
    return largest;
}

// Two axes perpendicular to *v: the first from the two smaller components (v is dropped on its largest), the second
// the cross product with it; the first is normalised
extern "C" void PxPerpendicularAxes(NxVec3* v, NxVec3* first, NxVec3* second)
{
    f32 x;
    u32 largest = closestAxis(v);
    if (largest == 0) {
        f32 negY;
        f32 y = v->y;
        f32 z = v->z;
        x = v->x;
        negY = -y;
        first->x = negY;
        first->y = x;
        first->z = 0.0f;
        second->x = -z * x;
        second->y = -z * y;
        second->z = x * x + y * y;
    } else if (largest == 1) {
        f32 y;
        f32 negZ;
        f32 z = v->z;
        f32 x = v->x;
        f32 zero = 0.0f;
        y = v->y;
        negZ = -z;
        first->y = negZ;
        first->x = zero;
        first->z = y;
        second->x = y * y + z * z;
        second->y = -x * y;
        second->z = -x * z;
    } else {
        f32 x = v->x;
        f32 y = v->y;
        f32 z = v->z;
        first->x = z;
        first->y = 0.0f;
        first->z = -x;
        second->x = -y * x;
        second->y = z * z + x * x;
        second->z = -y * z;
    }
    f32 length = PxFastSqrt(first->x * first->x + first->y * first->y + first->z * first->z);
    if (length) {
        f32 inverse = 1.0f / length;
        first->x *= inverse;
        first->y *= inverse;
        first->z *= inverse;
    }
}

// Unit direction from a to b into *dir, then two axes perpendicular to it
extern "C" void PxDirectionAndAxes(const NxVec3& a, const NxVec3& b, NxVec3* dir, NxVec3* axis1, NxVec3* axis2)
{
    f32 bx = b.x;
    f32 by = b.y;
    NxVec3 d;
    d.x = bx - a.x;
    d.y = by - a.y;
    d.z = b.z - a.z;
    dir->x = d.x;
    dir->y = d.y;
    dir->z = d.z;
    f32 length = PxFastSqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (length) {
        f32 inverse = 1.0f / length;
        dir->x *= inverse;
        dir->y *= inverse;
        dir->z *= inverse;
    }
    PxPerpendicularAxes(dir, axis1, axis2);
}

// The box around a capsule: centre = segment middle, half sizes (half length + radius, radius, radius), axes from the
// segment direction
extern "C" void PxBoxAroundCapsule(const NxCapsule* capsule, NxBox* box)
{
    box->center = nxVecScaled(nxVecPlus(capsule->start, capsule->end), 0.5f);
    f32 dx = capsule->start.x - capsule->end.x;
    f32 dy = capsule->start.y - capsule->end.y;
    f32 dz = capsule->start.z - capsule->end.z;
    f32 d = PxFastSqrt(dx * dx + dy * dy + dz * dz);
    box->extents.x = capsule->radius + d * 0.5f;
    box->extents.y = capsule->radius;
    box->extents.z = capsule->radius;
    NxVec3 axis0;
    NxVec3 axis1;
    NxVec3 axis2;

    PxDirectionAndAxes(capsule->start, capsule->end, &axis0, &axis1, &axis2);
    box->rotation.m[0][0] = axis0.x;
    box->rotation.m[0][1] = axis0.y;
    box->rotation.m[0][2] = axis0.z;
    box->rotation.m[1][0] = axis1.x;
    box->rotation.m[1][1] = axis1.y;
    box->rotation.m[1][2] = axis1.z;
    box->rotation.m[2][0] = axis2.x;
    box->rotation.m[2][1] = axis2.y;
    box->rotation.m[2][2] = axis2.z;
}

extern "C" void __ct__Q212NxFoundation15DebugRenderableFv(u8*) {}

inline void NxFoundation::DebugRenderable::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NxFoundation::DebugRenderable::~DebugRenderable()
{
}

NxUserAllocator* gPxAllocator;
NxUserAllocatorDefault gPxDefaultAllocator; // vptr stored by the __sinit
NxFoundation::FoundationSDK* gPxFoundationSDK;

inline void* NxFoundation::FoundationSDK::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline void NxFoundation::FoundationSDK::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NxFoundation::FoundationSDK::FoundationSDK()
{
    mpOutputStream = 0;
    mInUse = 1;
    mLastError = 0;
    mFirstError = 0;
    mRefCount = 0;
    mErrorCount = 0;
    PxTlsInit();
}

NxFoundation::FoundationSDK::~FoundationSDK()
{
    PxTlsShutdown();
}

// Release: the last one clears the in-use flag and, when no observers remain, destroys the object
void NxFoundation::FoundationSDK::release()
{
    mRefCount--;
    if (mRefCount == 0) {
        mInUse = 0;
        if (getNumObservers(this) == 0) {
            delete gPxFoundationSDK;
            gPxFoundationSDK = 0;
        }
    }
}

void NxFoundation::FoundationSDK::setErrorStream(NxUserOutputStream* stream)
{
    mpOutputStream = stream;
}

NxUserOutputStream* NxFoundation::FoundationSDK::getErrorStream()
{
    return mpOutputStream;
}

NxUserAllocator* NxFoundation::FoundationSDK::getAllocator()
{
    return gPxAllocator;
}

int NxFoundation::FoundationSDK::getRemoteDebugger()
{
    return 0;
}

// Event 2 with the object not in use destroys it
void NxFoundation::FoundationSDK::event(u32 event)
{
    if (event == 2 && mInUse == 0) {
        delete gPxFoundationSDK;
        gPxFoundationSDK = 0;
    }
}

int NxFoundation::FoundationSDK::getLastError()
{
    int error = mLastError;
    mLastError = 0;
    return error;
}

int NxFoundation::FoundationSDK::getFirstError()
{
    int error = mFirstError;
    mFirstError = 0;
    return error;
}

// Reports a message through the output stream: remembers the code (and the first one), asks the stream about an assert
// (code 0x6B: answer 1 sets *ignore, 2 returns true) or sends the formatted text
int NxFoundation::FoundationSDK::errorImpl(int code, char* file, int line, u8* ignore, char* format, va_list args)
{
    mLastError = code;
    if (mFirstError == 0) {
        mFirstError = code;
    }
    if (mpOutputStream != 0) {
        if (code == 0x6B) {
            switch (mpOutputStream->reportAssertViolation(format, file, line)) {
            case 0:
                break;
            case 2:
                return 1;
            case 1:
                *ignore = 1;
                break;
            }
            return 0;
        }
        char buffer[0xB0];
        char* text = buffer;
        int size = 0xA0;
        int written = vsnprintf(text, size, format, args);
        if (written == -1) {
            while (written == -1 && size < 1000000) {
                size *= 2;
                text = (char*)gPxAllocator->realloc(text, size + 1);
                written = vsnprintf(text, size, format, args);
            }
        }
        if (code == 0xD0) {
            mpOutputStream->print(text);
        } else {
            mpOutputStream->reportError(code, text, file, line);
        }
    }
    return 0;
}

// Creates the foundation object once (version 2.4.1.0 only), adds a reference and returns its interface
extern "C" NxFoundationSDK* createFoundationSDK(u32 version, NxUserOutputStream* stream, NxUserAllocator* allocator)
{
    if (version != 0x02040100) {
        return 0;
    }
    if (gPxFoundationSDK == 0) {
        gPxAllocator = allocator != 0 ? allocator : &gPxDefaultAllocator;
        gPxFoundationSDK = new (0x1E) NxFoundation::FoundationSDK;
    }
    gPxFoundationSDK->setErrorStream(stream);
    gPxFoundationSDK->mInUse = 1;
    gPxFoundationSDK->mRefCount++;
    return gPxFoundationSDK;
}
