// HeightFieldShape.cpp: the core height-field shape: its setters, the ray cast walking the sample grid
// cell edge by cell edge, the overlap tests and the triangle queries.

#include "physx/HeightFieldShape.h"
#include "physx/HeightField.h"
#include "physx/IceMaths.h"
#include "physx/NxRaycastHit.h"
#include "physx/Scene.h"
#include "physx/NPhaseContext.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NvShapeDesc.h"
#include "physx/NxVecOps.h"

// the shape's height scale, read through an inline
static inline f32 heightScaleOf(const HeightFieldShape* shape) { return shape->mHeightScale; }

// a vector component, read through an inline
static inline f32 yOf(const NxVec3& v) { return v.y; }

namespace NxFoundation {
class FoundationSDK;
}

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp
extern "C" int PxRaySlabRange(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* tNear, f32* tFar);
extern "C" f32 floorf(f32);
extern "C" double floor(double);
extern "C" double ceil(double);
extern "C" int PxTlsGetValue(int n); // the calling thread's value n (FPU)
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner); // the calling thread's NPhaseContext, made when it has none

extern NxFoundation::FoundationSDK* gPxFoundationSDK; // Box
extern const f32 gSqrt2;                    // sqrt(2)
extern const f32 kS16MaxF;                    // 32767.0, the largest sample height
extern const f32 kS16MinF;                    // -32768.0, the smallest sample height

// SDK inlines kept out of line
extern "C" int heightFieldGetFormatInline(const HeightField* field);
extern "C" void __ct__9NxBounds3Fv(NxBounds3* bounds);                        // NxBounds3's constructor: empty bounds
extern "C" f32 getVerticalExtent__11HeightFieldCFv(const HeightField* field);
extern "C" f32 absInline__6NxMathFf(f32 a);                                     // NxMath::abs
extern "C" u16 getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(const HeightFieldShape* shape);
extern "C" bool intersectHeightFieldSphere__FRC16HeightFieldShapeRC8NxSphere(const HeightFieldShape* shape, const NxSphere* sphere); // shape-space sphere test
extern "C" bool heightFieldShapeOverlapsBox(const HeightFieldShape* shape, const NxBox* box);       // shape-space box test
extern "C" void getTriangleVertexIndices__11HeightFieldCFUiRUiRUiRUi(const HeightField* field, u32 triangle, u32* v0, u32* v1, u32* v2); // its vertices
extern "C" void getTriangleEdgeIndices__11HeightFieldCFUiRUiRUiRUi(const HeightField* field, u32 triangle, u32* e0, u32* e1, u32* e2); // its edges
extern "C" bool intersectHeightFieldCapsule__FRC16HeightFieldShapeRC9NxCapsule(const HeightFieldShape* shape, const NxCapsule* capsule); // shape-space capsule test

extern "C" double __fabs(double); // the fabs instruction

// Out-of-line helpers, defined after the ray cast that calls them.
extern "C" NxVec3 shapeTransformPoint(HeightFieldShape* shape, const NxVec3& v);
extern "C" NxVec3 shapeRotateVector(const HeightFieldShape* shape, const NxVec3& v);
extern "C" NxVec3 heightFieldShapeToSampleSpace(HeightFieldShape* shape, const NxVec3& v);
extern "C" int shapeGetNxShape(const HeightFieldShape* shape);

// ---- the constructor, the deleting destructor and the bounds ----

// The vector inlines the bounds functions expand
static inline NxVec3 d6ScaledOrdered(const NxVec3& v, f32 s)
{
    f32 x = v.x * s;
    f32 y = v.y * s;
    f32 z = v.z * s;
    return NxVec3(x, y, z);
}

extern "C" Shape* __ct__5ShapeFRC11NvShapeDescP5SceneUi(void* self, const NvShapeDesc* desc,
                                                                         Scene* scene, u32 id); // Joint

extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // Joint: the shape base's destructor

extern "C" const void* __vt__16HeightFieldShape[]; // the height field shape's table

// the height field shape's constructor: the shape base's, the table pointer, the scales,
// the two material words and the flags from the description, the type 7, the field set, then the inverse
// scales (FLT_MAX for a scale of about zero)
extern "C" HeightFieldShape* __ct__16HeightFieldShapeFRC11NvShapeDescP5SceneUi(HeightFieldShape* self,
                                                                               const NvShapeDesc* desc, Scene* scene,
                                                                               u32 id)
{
    __ct__5ShapeFRC11NvShapeDescP5SceneUi(self, desc, scene, id);
    ((const void**)self)[0] = __vt__16HeightFieldShape;
    self->mHeightScale = desc->paramY;
    self->mRowScale = desc->paramZ;
    self->mColumnScale = desc->paramW;
    self->mMaterialIndexHighBits = desc->materialIndexHighBits;
    self->mHoleMaterial = desc->holeMaterial;
    self->mMeshFlags = desc->meshFlags;
    self->mType = 7;
    self->setHeightField((NvHeightField*)desc->heightField);
    self->mInvHeightScale = self->mHeightScale > 1.1920929e-7f ? 1.0f / self->mHeightScale : 3.402823466e+38f;
    self->mInvRowScale = fabsf(self->mRowScale) > 1.1920929e-7f ? 1.0f / self->mRowScale : 3.402823466e+38f;
    self->mInvColumnScale = fabsf(self->mColumnScale) > 1.1920929e-7f ? 1.0f / self->mColumnScale : 3.402823466e+38f;
    return self;
}

// a shape's deleting destructor (the shape base's, then the SDK allocator's free under the flag)
extern "C" Shape* __dt__16HeightFieldShapeFv(Shape* self, int flag)
{
    if (self) {
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// the shape's absolute pose (Shape::getAbsPoseFast)
static inline const NxMat34& hfAbsPose(const HeightFieldShape* s) { return s->mAbsPose; }

// HeightFieldShape::computeWorldBounds: the local bounds through the absolute pose
extern "C" void computeWorldBounds__16HeightFieldShapeCFR9NxBounds3(HeightFieldShape* self, NxBounds3* bounds)
{
    self->computeLocalBounds(bounds);
    bounds->transform(hfAbsPose(self).rotation, hfAbsPose(self).translation);
}

// the world bounding sphere (the local one, its centre moved by
// the shape's pose)
extern "C" void computeWorldSphere__16HeightFieldShapeCFR8NxSphere(HeightFieldShape* self, NxSphere* sphere)
{
    self->computeLocalSphere(sphere);
    const NxMat34& pose = self->mAbsPose;
    NxVec3 rotated;
    pose.rotation.multiply(sphere->center, rotated);
    sphere->center =
        NxVec3(rotated.x + pose.translation.x, rotated.y + pose.translation.y, rotated.z + pose.translation.z);
}

// the local bounding sphere: the local bounds' centre and the half diagonal's length
extern "C" void computeLocalSphere__16HeightFieldShapeCFR8NxSphere(HeightFieldShape* self, NxSphere* sphere)
{
    NxBounds3 bounds;
    bounds.min.x = 3.402823466e+38f;
    bounds.min.y = 3.402823466e+38f;
    bounds.min.z = 3.402823466e+38f;
    bounds.max.x = NX_MIN_REAL;
    bounds.max.y = NX_MIN_REAL;
    bounds.max.z = NX_MIN_REAL;
    self->computeLocalBounds(&bounds);
    NxVec3 extents = d6ScaledOrdered(nxVecMinus(bounds.max, bounds.min), 0.5f);
    sphere->center = nxVecPlus(bounds.min, extents);
    sphere->radius = PxFastSqrt(nxDot(extents, extents));
}

// empty bounds (NxBounds3::setEmpty)
extern "C" void __ct__9NxBounds3Fv(NxBounds3* bounds)
{
    bounds->min.x = 3.402823466e+38f;
    bounds->min.y = 3.402823466e+38f;
    bounds->min.z = 3.402823466e+38f;
    bounds->max.x = NX_MIN_REAL;
    bounds->max.y = NX_MIN_REAL;
    bounds->max.z = NX_MIN_REAL;
}

// the local bounds: the samples' range times the height scale (widened to the vertical extent on
// the field's side), the rows and columns times their scales (from 0 on the scale's side)
extern "C" void computeLocalBounds__16HeightFieldShapeCFR9NxBounds3(HeightFieldShape* self, NxBounds3* bounds)
{
    bounds->min.y = self->mHeightScale * self->mpHeightField->getMinHeight();
    bounds->max.y = self->mHeightScale * self->mpHeightField->getMaxHeight();
    if (self->mpHeightField->mVerticalExtent <= 0.0f && bounds->min.y > self->mpHeightField->mVerticalExtent) {
        bounds->min.y = self->mpHeightField->mVerticalExtent;
    } else if (self->mpHeightField->mVerticalExtent > 0.0f && bounds->max.y < self->mpHeightField->mVerticalExtent) {
        bounds->max.y = self->mpHeightField->mVerticalExtent;
    }
    if (self->mRowScale > 0.0f) {
        bounds->min.x = 0.0f;
        bounds->max.x = self->mRowScale * (f32)(u32)(self->mpHeightField->mNbRows - 1);
    } else {
        bounds->min.x = self->mRowScale * (f32)(u32)(self->mpHeightField->mNbRows - 1);
        bounds->max.x = 0.0f;
    }
    if (self->mColumnScale > 0.0f) {
        bounds->min.z = 0.0f;
        bounds->max.z = self->mColumnScale * (f32)(u32)(self->mpHeightField->mNbColumns - 1);
    } else {
        bounds->min.z = self->mColumnScale * (f32)(u32)(self->mpHeightField->mNbColumns - 1);
        bounds->max.z = 0.0f;
    }
}

// ---- setters ----

void HeightFieldShape::setMeshFlags(NxU32 flags)
{
    if (mMeshFlags == flags) {
        return;
    }
    mMeshFlags = flags;
    if (flags & ~1) {
        PxReportError(1, "HeightFieldShape.cpp", 151, 0,
                      "HeightFieldShape::setMeshFlags: The only allowed flag is NX_MESH_SMOOTH_SPHERE_COLLISIONS!");
    }
}

// the foundation SDK the error reports go to
extern "C" NxFoundation::FoundationSDK* foundationSDKGet()
{
    return gPxFoundationSDK;
}

#include "physx/MSLFabs.h" // MSL's math.h pair

void HeightFieldShape::setHeightScale(f32 scale)
{
    if (fabsf(mHeightScale - scale) < 1.1920929e-7f) {
        return;
    }
    mHeightScale = scale;
    mInvHeightScale = (f32)(double)scale > 1.1920929e-7f ? 1.0f / scale : 3.402823466e+38f;
    if (mHeightScale <= 1.1920929e-7f) {
        PxReportError(1, "HeightFieldShape.cpp", 163, 0, "HeightFieldShape::setHeightScale: Height scale must be positive!");
    }
    sizeChangeNotify();
}

void HeightFieldShape::setRowScale(f32 scale)
{
    if (fabsf(mRowScale - scale) < 1.1920929e-7f) {
        return;
    }
    mRowScale = scale;
    mInvRowScale = fabsf(scale) > 1.1920929e-7f ? 1.0f / scale : 3.402823466e+38f;
    if (fabsf(mRowScale) <= 1.1920929e-7f) {
        PxReportError(1, "HeightFieldShape.cpp", 181, 0, "HeightFieldShape::setColumnScale: Row scale must be non-zero!");
    }
    sizeChangeNotify();
}

void HeightFieldShape::setColumnScale(f32 scale)
{
    if (fabsf(mColumnScale - scale) < 1.1920929e-7f) {
        return;
    }
    mColumnScale = scale;
    mInvColumnScale = fabsf(scale) > 1.1920929e-7f ? 1.0f / scale : 3.402823466e+38f;
    if (fabsf(mColumnScale) <= 1.1920929e-7f) {
        PxReportError(1, "HeightFieldShape.cpp", 199, 0,
                      "HeightFieldShape::setColumnScale: Column scale must be non-zero!");
    }
    sizeChangeNotify();
}

void HeightFieldShape::setMaterialIndexHighBits(u16 bits)
{
    mMaterialIndexHighBits = bits;
    if (mMaterialIndexHighBits != (bits & 0xFF80)) {
        PxReportError(1, "HeightFieldShape.cpp", 213, 0,
                      "HeightFieldShape::setMaterialIndexHighBits: Only the upper nine bits may be set!");
    }
}

void HeightFieldShape::setHoleMaterial(u16 material)
{
    mHoleMaterial = material;
    if (mHoleMaterial != (material & 0x7F)) {
        PxReportError(1, "HeightFieldShape.cpp", 221, 0,
                      "HeightFieldShape::setHoleMaterial: Only the lower seven bits may be set!");
    }
}

void HeightFieldShape::visualize()
{
}

// ---- ray cast ----

// ---- SDK inlines the ray cast calls out of line ----

inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

inline NxVec3 NxMat34::operator*(const NxVec3& v) const
{
    NxVec3 rotated;
    rotation.multiply(v, rotated);
    NxVec3 result;
    result = NxVec3(rotated.x + translation.x, rotated.y + translation.y, rotated.z + translation.z);
    return result;
}

static inline f32 hfMax(f32 a, f32 b)
{
    return a > b ? a : b;
}

// The SDK's inline sample accessors
inline NxU32 HeightField::isZerothVertexShared(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).tessFlag;
}

inline u16 HeightField::getMaterialIndex0(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).materialIndex0;
}

inline u16 HeightField::getMaterialIndex1(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).materialIndex1;
}

// the height under a shape-space point
extern "C" inline f32 getHeightAtShapePointInline__16HeightFieldShapeCFff(const HeightFieldShape* shape, f32 x, f32 z)
{
    const HeightField* field = shape->mpHeightField;
    f32 fx = hfMax(x * shape->mInvRowScale, 0.0f);
    f32 fz = hfMax(z * shape->mInvColumnScale, 0.0f);
    NxU32 row = (NxU32)fx;
    f32 u = fx - (f32)row;
    if (row > field->mNbRows - 2) {
        row = field->mNbRows - 2;
        u = 1.0f;
    }
    NxU32 column = (NxU32)fz;
    f32 v = fz - (f32)column;
    if (column > field->mNbColumns - 2) {
        column = field->mNbColumns - 2;
        v = 1.0f;
    }
    NxU32 cell = column + row * field->mNbColumns;
    NxU32 columns = field->mNbColumns;
    f32 height;
    if (field->isZerothVertexShared(cell)) {
        if (v > u) {
            f32 h00 = field->getSample(cell).height;
            f32 h01 = field->getSample(cell + 1).height;
            f32 h11 = field->getSample(cell + columns + 1).height;
            height = h00 + v * (h01 - h00) + u * (h11 - h01);
        } else {
            f32 h00 = field->getSample(cell).height;
            f32 h10 = field->getSample(cell + columns).height;
            f32 h11 = field->getSample(cell + columns + 1).height;
            height = h00 + u * (h10 - h00) + v * (h11 - h10);
        }
    } else if (u + v < 1.0f) {
        f32 h00 = field->getSample(cell).height;
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + columns).height;
        height = h00 + v * (h01 - h00) + u * (h10 - h00);
    } else {
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + columns).height;
        f32 h11 = field->getSample(cell + columns + 1).height;
        height = h11 + (1.0f - v) * (h10 - h11) + (1.0f - u) * (h01 - h11);
    }
    return shape->mHeightScale * height;
}

// The face normal of the field's triangle under a shape-space point, in sample space
static inline NxVec3 hfSampleNormalAt(const HeightFieldShape* shape, f32 x, f32 z)
{
    x *= shape->mInvRowScale;
    z *= shape->mInvColumnScale;
    const HeightField* field = shape->mpHeightField;
    f32 u = hfMax(x, 0.0f);
    f32 sz = hfMax(z, 0.0f);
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
    NxU32 columns = field->mNbColumns;
    NxVec3 normal;
    if (field->getSample(cell).tessFlag) {
        if (v >= u) {
            f32 h00 = field->getSample(cell).height;
            f32 h01 = field->getSample(cell + 1).height;
            f32 h11 = field->getSample(cell + columns + 1).height;
            normal.x = -(h11 - h01);
            normal.y = 1.0f;
            normal.z = -(h01 - h00);
        } else {
            f32 h00 = field->getSample(cell).height;
            f32 h10 = field->getSample(cell + columns).height;
            f32 h11 = field->getSample(cell + columns + 1).height;
            normal.x = -(h10 - h00);
            normal.y = 1.0f;
            normal.z = -(h11 - h10);
        }
    } else if (u + v <= 1.0f) {
        f32 h00 = field->getSample(cell).height;
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + columns).height;
        normal.x = -(h10 - h00);
        normal.y = 1.0f;
        normal.z = -(h01 - h00);
    } else {
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + columns).height;
        f32 h11 = field->getSample(cell + columns + 1).height;
        normal.x = -(h11 - h01);
        normal.y = 1.0f;
        normal.z = -(h11 - h10);
    }
    return field->mVerticalExtent <= 0.0f ? normal : nxVecNeg(normal);
}

// the face normal under a shape-space point, scaled back into shape space
extern "C" inline NxVec3 getNormalAtShapePointInline__16HeightFieldShapeCFff(HeightFieldShape* shape, f32 x, f32 z)
{
    return heightFieldShapeToSampleSpace(shape, hfSampleNormalAt(shape, x, z));
}

// Inline, as in the SDK
inline RayCastCallback::RayCastCallback()
{
    mFound = false;
}

inline u16 HeightField::getTriangleMaterial(NxU32 triangleIndex) const
{
    if ((triangleIndex & 1) == 0) {
        return getMaterialIndex0(triangleIndex >> 1);
    }
    return getMaterialIndex1(triangleIndex >> 1);
}

// The ray in shape space, clipped against the field's box, then walked over the grid (traceSegment). A hit between
// the first sample point and the field's surface that the walk did not see is found between the start and the end.
// The high bits are or'ed with the triangle's material.
bool HeightFieldShape::raycast(NxRay* worldRay, f32 maxDist, u32 hintFlags, void* result, int firstHit)
{
    NxRaycastHit& hit = *(NxRaycastHit*)result;
    hit.flags = 0;

    NxMat34 inverse(true);
    mAbsPose.getInverseRT(inverse);

    NxRay ray;
    ray.origin = inverse * worldRay->origin;
    ray.direction = inverse.rotation * worldRay->direction;

    NxBounds3 bounds;
    bounds.min.y = kS16MinF * mHeightScale;
    bounds.max.y = kS16MaxF * mHeightScale;
    if (getVerticalExtent__11HeightFieldCFv(mpHeightField) <= 0.0f && bounds.min.y > getVerticalExtent__11HeightFieldCFv(mpHeightField)) {
        bounds.min.y = getVerticalExtent__11HeightFieldCFv(mpHeightField);
    } else if (getVerticalExtent__11HeightFieldCFv(mpHeightField) > 0.0f && bounds.max.y < getVerticalExtent__11HeightFieldCFv(mpHeightField)) {
        bounds.max.y = getVerticalExtent__11HeightFieldCFv(mpHeightField);
    }
    if (mRowScale > 0.0f) {
        bounds.min.x = 0.0f;
        bounds.max.x = mRowScale * (f32)(mpHeightField->getRowCount() - 1);
    } else {
        bounds.min.x = mRowScale * (f32)(mpHeightField->getRowCount() - 1);
        bounds.max.x = 0.0f;
    }
    if (mColumnScale > 0.0f) {
        bounds.min.z = 0.0f;
        bounds.max.z = mColumnScale * (f32)(mpHeightField->getColumnCount() - 1);
    } else {
        bounds.min.z = mColumnScale * (f32)(mpHeightField->getColumnCount() - 1);
        bounds.max.z = 0.0f;
    }

    f32 tNear;
    f32 tFar;
    if (PxRaySlabRange(&bounds.min.x, &bounds.max.x, &ray.origin.x, &ray.direction.x, &tNear, &tFar) == -1) {
        return false;
    }
    if (tNear < 0.0f) {
        tNear = 0.0f;
    }
    if (tFar > maxDist) {
        tFar = maxDist;
    }
    if (!(tNear < tFar)) {
        return false;
    }

    NxVec3 start = ray.origin + ray.direction * tNear;
    NxVec3 end = ray.origin + ray.direction * tFar;

    RayCastCallback trace;
    trace.mPoint = start;
    trace.mDist = start.y - getHeightAtShapePointInline__16HeightFieldShapeCFff(this, start.x, start.z);
    traceSegment(start, end, &trace);
    if (!trace.mFound) {
        f32 d0 = trace.mDist;
        f32 d1 = end.y - getHeightAtShapePointInline__16HeightFieldShapeCFff(this, end.x, end.z);
        if ((d0 > 0.0f && d1 <= 0.0f) || (d0 <= 0.0f && d1 > 0.0f)) {
            trace.mHit = end + (trace.mPoint - end) * (d1 / (d1 - d0));
            trace.mTriangle = getSolidTriangleAt(trace.mHit.x, trace.mHit.z);
            if (trace.mTriangle != 0xFFFFFFFF) {
                u16 material = mpHeightField->getTriangleMaterial(trace.mTriangle);
                u16 high = getMaterialIndexHighBitsInline__16HeightFieldShapeCFv(this);
                trace.mMaterial = high | material;
                trace.mFound = true;
            }
        }
    }
    if (trace.mFound) {
        if (hintFlags & 0x10) { // NX_RAYCAST_DISTANCE
            hit.distance = (trace.mHit - ray.origin).dot(ray.direction);
            hit.flags |= 0x10;
        }
        hit.worldImpact = shapeTransformPoint(this, trace.mHit);
        hit.flags |= 2;
        if (hintFlags & 4) { // NX_RAYCAST_NORMAL
            hit.worldNormal = shapeRotateVector(this, getSmoothNormal(trace.mHit.x, trace.mHit.z));
            hit.worldNormal.normalize();
            hit.flags |= 4;
        } else if (hintFlags & 0x40) { // NX_RAYCAST_FACE_NORMAL
            hit.worldNormal = shapeRotateVector(this, getNormalAtShapePointInline__16HeightFieldShapeCFff(this, trace.mHit.x, trace.mHit.z));
            hit.worldNormal.normalize();
            hit.flags |= 0x40;
        }
        if (hintFlags & 8) {
            hit.faceID = trace.mTriangle;
            hintFlags |= 8;
            hit.internalFaceID = trace.mTriangle;
        }
        if (hintFlags & 0x80) { // NX_RAYCAST_MATERIAL
            hit.materialIndex = trace.mMaterial;
            hit.flags |= 0x80;
        }
        if (hintFlags & 1) { // NX_RAYCAST_SHAPE
            hit.shape = shapeGetNxShape(this);
            hit.flags |= 1;
        }
        return true;
    }
    return false;
}

#include "physx/NxVecOps.h" // NxMat33::multiply and nxMatTimes, defined before their first use

inline void vec3Add(const NxVec3& a, const NxVec3& b, NxVec3& r)
{
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

// a shape-space point in world space (the absolute pose; NxMat34 operator*)
extern "C" inline NxVec3 shapeTransformPoint(HeightFieldShape* shape, const NxVec3& v)
{
    return nxMat34Times(shape->mAbsPose, v);
}

// a shape-space direction in world space
extern "C" inline NxVec3 shapeRotateVector(const HeightFieldShape* shape, const NxVec3& v)
{
    NxVec3 out;
    shape->mAbsPose.rotation.multiply(v, out);
    return out;
}

// a vector times the inverse scales: a shape-space point in sample units (row, height, column), or a
// sample-space normal in shape space (getTriangle)
extern "C" inline NxVec3 heightFieldShapeToSampleSpace(HeightFieldShape* shape, const NxVec3& v)
{
    return NxVec3(v.x * shape->mInvRowScale, v.y * shape->mInvHeightScale, v.z * shape->mInvColumnScale);
}

// the shape's interface object
extern "C" inline int shapeGetNxShape(const HeightFieldShape* shape)
{
    return shape->mNxShape;
}

// Walks the segment start-end over the cells of the sample grid: in sample units each step goes to the nearest of the
// next row line, column line and the two diagonals, and tests the edge it crosses (until a cell test reports a hit).
void HeightFieldShape::traceSegment(const NxVec3& start, const NxVec3& end, RayCastCallback* trace)
{
    f32 x = start.x * mInvRowScale;
    f32 z = start.z * mInvColumnScale;
    f32 sy = start.y;
    f32 ex = end.x * mInvRowScale;
    f32 ez = end.z * mInvColumnScale;
    f32 ey = end.y;
    f32 dx = ex - x;
    f32 dz = ez - z;
    f32 dy = ey - sy;
    int row = (int)floorf(x);
    int col = (int)floorf(z);

    f32 invDx = absInline__6NxMathFf(dx) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(dx) : 3.402823466e+38f;
    f32 invDz = absInline__6NxMathFf(dz) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(dz) : 3.402823466e+38f;
    f32 fx, fz;
    f32 d1 = (dx + dz) / gSqrt2;
    fx = x - (f32)row;
    fz = z - (f32)col;
    f32 invD1 = absInline__6NxMathFf(d1) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(d1) : 3.402823466e+38f;
    f32 t1 = absInline__6NxMathFf(dx + dz) > 1.1920929e-7f ? (1.0f - fx - fz) * absInline__6NxMathFf(d1) / (dz + dx) : 3.402823466e+38f;
    f32 d2 = (dz - dx) / gSqrt2;
    f32 invD2 = absInline__6NxMathFf(d2) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(d2) : 3.402823466e+38f;
    f32 t2 = absInline__6NxMathFf(dz - dx) > 1.1920929e-7f ? (fx - fz) * absInline__6NxMathFf(d2) / (dz - dx) : 3.402823466e+38f;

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
    f32 y = sy; // the walk's height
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
            fz -= sx * absInline__6NxMathFf(dz);
            t1 -= sx * absInline__6NxMathFf(d1);
            t2 -= sx * absInline__6NxMathFf(d2);
            fx = 0.0f;
            if (dx > 0.0f) {
                row++;
                if (!crossRowLine(row, col, trace, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            } else {
                if (!crossRowLine(row--, col, trace, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            }
        } else if (sz <= sx && sz <= s1 && sz <= s2) {
            t += sz;
            if (t > 1.0f) {
                return;
            }
            y = dy * sz + y;
            fx -= sz * absInline__6NxMathFf(dx);
            t1 -= sz * absInline__6NxMathFf(d1);
            t2 -= sz * absInline__6NxMathFf(d2);
            fz = 0.0f;
            if (dz > 0.0f) {
                col++;
                if (!crossColumnLine(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            } else {
                if (!crossColumnLine(row, col--, trace, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            }
        } else if (s1 <= s2) {
            t += s1;
            if (t > 1.0f) {
                return;
            }
            y = dy * s1 + y;
            fx -= s1 * absInline__6NxMathFf(dx);
            fz -= s1 * absInline__6NxMathFf(dz);
            t2 -= s1 * absInline__6NxMathFf(d2);
            t1 = 0.0f;
            if (!crossDiagonal1(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, dz > 0.0f ? 1.0f - fz : fz, y)) {
                return;
            }
        } else {
            t += s2;
            if (t > 1.0f) {
                return;
            }
            y = dy * s2 + y;
            fx -= s2 * absInline__6NxMathFf(dx);
            fz -= s2 * absInline__6NxMathFf(dz);
            t1 -= s2 * absInline__6NxMathFf(d1);
            t2 = 0.0f;
            if (!crossDiagonal2(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, dz > 0.0f ? 1.0f - fz : fz, y)) {
                return;
            }
        }
        fx = fx > 0.0f ? fx : 1.0f;
        fz = fz > 0.0f ? fz : 1.0f;
        t1 = t1 > 0.0f ? t1 : 0.70710677f;
        t2 = t2 > 0.0f ? t2 : 0.70710677f;
    }
}

// HeightField::getTriangleMaterial, inlined here: through getMaterialIndex0 / 1
inline u16 triangleMaterial(const HeightField& field, NxU32 triangle)
{
    return (triangle & 1) == 0 ? field.getMaterialIndex0(triangle >> 1) : field.getMaterialIndex1(triangle >> 1);
}

// The shape's height field through a const shape
inline const HeightField& shapeHeightField(const HeightFieldShape* shape)
{
    return *shape->mpHeightField;
}

// The surface height at a along an edge from height h0 to h1 (sample units to shape space).
inline f32 HeightFieldShape::surfaceHeight(f32 h0, f32 h1, f32 a) const
{
    return mHeightScale * (a * (h1 - h0) + h0);
}

// The common end of the four edge tests: the distance above the surface at p against the previous point's; on a sign
// change the hit is interpolated between them and its triangle and material looked up. False = hit found (stop).
inline bool HeightFieldShape::crossEdge(const HeightField* field, RayCastCallback* trace, f32 dist, f32 x, f32 y,
                                        f32 z) const
{
    NxVec3 p(x, y, z);
    if ((dist > 0.0f && trace->mDist <= 0.0f) || (dist <= 0.0f && trace->mDist > 0.0f)) {
        f32 t = dist / (dist - trace->mDist);
        trace->mHit = nxVecPlus(p, nxVecScaled(nxVecMinus(trace->mPoint, p), t));
        trace->mTriangle = ((HeightFieldShape*)this)->getSolidTriangleAt(trace->mHit.x, trace->mHit.z);
        if (trace->mTriangle != 0xFFFFFFFF) {
            trace->mMaterial = mMaterialIndexHighBits | triangleMaterial(*field, trace->mTriangle);
            trace->mFound = true;
            return false;
        }
    }
    trace->mDist = dist;
    trace->mPoint = p;
    return true;
}

// A coordinate of the crossing's hit point, (index + d) * scale (the diagonals' form)
static inline f32 crossCoordinateN(int index, f32 d, f32 scale)
{
    f32 c = (f32)(u32)index + d;
    return c * scale;
}

// The line tests' form (and the contact point's x): the sum is the product's argument
static inline f32 scaledBy(f32 value, f32 scale)
{
    return value * scale;
}

static inline f32 crossCoordinateP(int index, f32 d, f32 scale)
{
    return scaledBy((f32)(u32)index + d, scale);
}

// the shape's height field
static inline const HeightField* shapeField(const HeightFieldShape* shape)
{
    return shape->mpHeightField;
}

// Crossing the diagonal of a cell whose zeroth vertex is shared (tessellated from vertex 0 to the opposite corner).
bool HeightFieldShape::crossDiagonal2(int row, int col, RayCastCallback* trace, f32 a, f32 b, f32 y) const
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (!mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns + 1).height;
    f32 height = surfaceHeight(h0, h1, a);
    f32 dist = y - height;
    return crossEdge(field, trace, dist, crossCoordinateN(row, a, mRowScale), y, crossCoordinateN(col, b, mRowScale));
}

// Crossing the other diagonal (cells whose zeroth vertex is not shared).
bool HeightFieldShape::crossDiagonal1(int row, int col, RayCastCallback* trace, f32 a, f32 b, f32 y) const
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex + 1).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    f32 height = surfaceHeight(h0, h1, a);
    f32 dist = y - height;
    return crossEdge(field, trace, dist, crossCoordinateN(row, a, mRowScale), y, crossCoordinateN(col, b, mRowScale));
}

// Crossing a column line (constant column, between two rows).
bool HeightFieldShape::crossColumnLine(int row, int col, RayCastCallback* trace, f32 a, f32 y) const
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 1) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    f32 height = surfaceHeight(h0, h1, a);
    f32 dist = y - height;
    return crossEdge(field, trace, dist, crossCoordinateP(row, a, mRowScale), y, crossCoordinateP(col, 0.0f, mRowScale));
}

// Crossing a row line (constant row, between two columns).
bool HeightFieldShape::crossRowLine(int row, int col, RayCastCallback* trace, f32 a, f32 y) const
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 1) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + 1).height;
    f32 height = surfaceHeight(h0, h1, a);
    f32 dist = y - height;
    return crossEdge(field, trace, dist, crossCoordinateP(row, 0.0f, mRowScale), y, crossCoordinateP(col, a, mRowScale));
}

// The SDK's inline NxMat33 / NxMat34 members: the ray cast above calls them out of line;
// the shape tests below expand them.
#include "physx/NxMatInline.h"

// NxMat33::setTransposed
static inline void setTransposedOf(NxMat33& dest, const NxMat33& other)
{
    if (&dest != &other) {
        dest.m[0][0] = other.m[0][0];
        dest.m[0][1] = other.m[1][0];
        dest.m[0][2] = other.m[2][0];
        dest.m[1][0] = other.m[0][1];
        dest.m[1][1] = other.m[1][1];
        dest.m[1][2] = other.m[2][1];
        dest.m[2][0] = other.m[0][2];
        dest.m[2][1] = other.m[1][2];
        dest.m[2][2] = other.m[2][2];
    } else {
        f32 t = dest.m[1][0];
        dest.m[1][0] = other.m[0][1];
        dest.m[0][1] = t;
        t = dest.m[2][0];
        dest.m[2][0] = other.m[0][2];
        dest.m[0][2] = t;
        t = dest.m[2][1];
        dest.m[2][1] = other.m[1][2];
        dest.m[1][2] = t;
    }
}

static inline bool inverseRT(const NxMat34& m, NxMat34& dest)
{
    setTransposedOf(dest.rotation, m.rotation);
    dest.rotation.multiply(nxVecScaled(m.translation, -1.0f), dest.translation);
    return true;
}

inline void NxBounds3::getCenter(NxVec3& center) const
{
    center.x = min.x + max.x;
    center.y = min.y + max.y;
    center.z = min.z + max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
}

inline void NxBounds3::getExtents(NxVec3& extents) const
{
    extents.x = max.x - min.x;
    extents.y = max.y - min.y;
    extents.z = max.z - min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
}

// NxMath::abs (::fabsf)
static inline f32 hfAbs(f32 a) { return fabsf(a); }

// NxBounds3::boundsOfOBB (inline)
static inline void hfBoundsOfOBB(NxBounds3& b, const NxMat33& orientation, const NxVec3& translation, const NxVec3& halfDims)
{
    f32 dimx = halfDims[0];
    f32 dimy = halfDims[1];
    f32 dimz = halfDims[2];
    f32 x = hfAbs(dimx * orientation.m[0][0]) + hfAbs(dimy * orientation.m[0][1]) +
          hfAbs(dimz * orientation.m[0][2]);
    f32 y = hfAbs(dimx * orientation.m[1][0]) + hfAbs(dimy * orientation.m[1][1]) +
          hfAbs(dimz * orientation.m[1][2]);
    f32 z = hfAbs(dimx * orientation.m[2][0]) + hfAbs(dimy * orientation.m[2][1]) +
          hfAbs(dimz * orientation.m[2][2]);
    b.set(-x + translation[0], -y + translation[1], -z + translation[2], x + translation[0], y + translation[1],
          z + translation[2]);
}

inline void NxBounds3::transform(const NxMat33& orientation, const NxVec3& translation)
{
    NxVec3 center;
    NxVec3 extents;
    getCenter(center);
    getExtents(extents);
    center = nxVecPlus(nxMatTimes(orientation, center), translation);
    hfBoundsOfOBB(*this, orientation, center, extents);
}

// The cell index of a sample-space coordinate, clamped to [0, last]
inline u32 clampCell(int i, int last)
{
    if (i > last) {
        return last;
    }
    if (i < 0) {
        return 0;
    }
    return i;
}

// The triangles under a world box: the box in sample space, then each cell of its rows and columns whose corner
// heights it reaches (below the surface, or above it for a field of positive thickness) and whose triangles are not
// holes. With flag 2 the first such triangle answers; else the triangle indices go to the thread's list.
int HeightFieldShape::overlapAABBTriangles(NxBounds3 worldBounds, u32 flags, u32& count, const u32*& triangles) const
{
    NPhaseCoreSingle* owner = mScene->mNPhaseCore;
    NPhaseContext* cache = (NPhaseContext*)PxTlsGetValue(owner->mTlsSlot);
    cache = cache ? cache : createContext__16NPhaseCoreSingleFv(owner);
    udword tri1;
    udword tri0;
    IceCore::Container& list = cache->mTriangleList;
    list.Reset();

    NxMat34 inverse(true);
    inverseRT(mAbsPose, inverse);
    NxBounds3 bounds = worldBounds;
    bounds.transform(inverse.rotation, inverse.translation);
    bounds.min.x *= mInvRowScale;
    bounds.min.y *= mInvHeightScale;
    bounds.min.z *= mInvColumnScale;
    bounds.max.x *= mInvRowScale;
    bounds.max.y *= mInvHeightScale;
    bounds.max.z *= mInvColumnScale;
    if (mRowScale < 0.0f) {
        f32 t = bounds.min.x;
        bounds.min.x = bounds.max.x;
        bounds.max.x = t;
    }
    if (mColumnScale < 0.0f) {
        f32 t = bounds.min.z;
        bounds.min.z = bounds.max.z;
        bounds.max.z = t;
    }

    count = 0;
    u32 rowStart = clampCell((int)(f32)floor(bounds.min.x), mpHeightField->mNbRows - 2);
    u32 rowEnd = clampCell((int)(f32)ceil(bounds.max.x), mpHeightField->mNbRows - 1);
    u32 colStart = clampCell((int)(f32)floor(bounds.min.z), mpHeightField->mNbColumns - 2);
    u32 colEnd = clampCell((int)(f32)ceil(bounds.max.z), mpHeightField->mNbColumns - 1);

    u32 vertex = colStart + rowStart * mpHeightField->mNbColumns;
    for (u32 row = rowStart; row < rowEnd; row++) {
        tri0 = vertex * 2;
        tri1 = tri0 + 1;
        for (u32 col = colStart; col < colEnd; col++) {
            bool touches = false;
            if (mpHeightField->mVerticalExtent <= 0.0f) {
                f32 height = mpHeightField->getSample(vertex).height;
                if (bounds.min.y <= height || bounds.min.y <= mpHeightField->getSample(vertex + 1).height ||
                    bounds.min.y <= mpHeightField->getSample(vertex + mpHeightField->mNbColumns).height ||
                    bounds.min.y <= mpHeightField->getSample(vertex + mpHeightField->mNbColumns + 1).height) {
                    touches = true;
                }
            } else {
                f32 height = mpHeightField->getSample(vertex).height;
                if (bounds.max.y >= height || bounds.max.y >= mpHeightField->getSample(vertex + 1).height ||
                    bounds.max.y >= mpHeightField->getSample(vertex + mpHeightField->mNbColumns).height ||
                    bounds.max.y >= mpHeightField->getSample(vertex + mpHeightField->mNbColumns + 1).height) {
                    touches = true;
                }
            }
            if (touches) {
                u16 material0 = mpHeightField->getSample(vertex).materialIndex0;
                if (material0 != mHoleMaterial) {
                    if (flags & 2) {
                        return 1;
                    }
                    list.Add(tri0);
                }
                u16 material1 = mpHeightField->getSample(vertex).materialIndex1;
                if (material1 != mHoleMaterial) {
                    if (flags & 2) {
                        return 1;
                    }
                    list.Add(tri1);
                }
            }
            tri0 += 2;
            tri1 += 2;
            vertex++;
        }
        vertex += mpHeightField->mNbColumns - (colEnd - colStart);
    }
    count = list.GetNbEntries();
    triangles = (const u32*)list.GetEntries();
    return count != 0;
}

// The sphere test: the sphere in shape space.
bool HeightFieldShape::checkOverlapSphere(const NxSphere* worldSphere) const
{
    NxMat34 inverse(true);
    const NxMat34& pose = mAbsPose;
    inverseRT(pose, inverse);
    NxSphere sphere;
    sphere.center = nxMat34Times(inverse, worldSphere->center);
    sphere.radius = worldSphere->radius;
    return intersectHeightFieldSphere__FRC16HeightFieldShapeRC8NxSphere(this, &sphere);
}

bool HeightFieldShape::checkOverlapOBB(NxBox*)
{
    return true;
}

// The bounds test: the bounds' extents as a box at the inverse pose.
bool HeightFieldShape::checkOverlapAABB(const NxBounds3* bounds)
{
    NxBox box;
    NxMat34 inverse(true);
    const NxMat34& pose = mAbsPose;
    inverseRT(pose, inverse);
    box.rotation = inverse.rotation;
    box.center = inverse.translation;
    bounds->getExtents(box.extents);
    return heightFieldShapeOverlapsBox(this, &box);
}

// The capsule test: the capsule in shape space.
bool HeightFieldShape::checkOverlapCapsule(const NxCapsule* worldCapsule) const
{
    NxMat34 inverse(true);
    const NxMat34& pose = mAbsPose;
    inverseRT(pose, inverse);
    NxCapsule capsule;
    capsule.start = nxMat34Times(inverse, worldCapsule->start);
    capsule.end = nxMat34Times(inverse, worldCapsule->end);
    capsule.radius = worldCapsule->radius;
    return intersectHeightFieldCapsule__FRC16HeightFieldShapeRC9NxCapsule(this, &capsule);
}

// A triangle of the field: its corners (in world space with worldSpace, else in shape space), with edgeNormals each
// edge's normal (the triangle's, averaged with the neighbour's across an inner edge) and with flags its active edges
// and boundary edges. The answer: the triangle is not a hole.
int HeightFieldShape::getTriangle(NxVec3* triangle, NxVec3* edgeNormals, u32* flags, u32 triangleIndex, int worldSpace)
{
    u32 activeEdge[3] = {1, 2, 4};
    u32 boundaryEdge[3] = {0x10, 0x20, 0x40};
    if (!mpHeightField->isValidTriangle(triangleIndex)) {
        foundationSDKGet();
        PxReportError(1, "HeightFieldShape.cpp", 732, 0, "HeightFieldShape::getTriangle: Invalid triangle index!");
        return 0;
    }

    u32 vertices[3];
    getTriangleVertexIndices__11HeightFieldCFUiRUiRUiRUi(mpHeightField, triangleIndex, &vertices[0], &vertices[1], &vertices[2]);
    if (worldSpace) {
        for (u32 i = 0; i < 3; i++) {
            triangle[i] = samplePointToWorld(mpHeightField->getVertex(vertices[i]));
        }
    } else {
        for (u32 i = 0; i < 3; i++) {
            triangle[i] = samplePointToShape(mpHeightField->getVertex(vertices[i]));
        }
    }

    if (edgeNormals) {
        NxVec3 normal;
        if (worldSpace) {
            normal = sampleNormalToWorld(mpHeightField->getTriangleNormal(triangleIndex));
        } else {
            normal = heightFieldShapeToSampleSpace(this, mpHeightField->getTriangleNormal(triangleIndex));
        }
        normal.normalize();

        u32 edges[3];
        getTriangleEdgeIndices__11HeightFieldCFUiRUiRUiRUi(mpHeightField, triangleIndex, &edges[0], &edges[1], &edges[2]);
        for (u32 i = 0; i < 3; i++) {
            u32 edge = edges[i];
            if (mpHeightField->isConvexEdge(edge) && flags) {
                *flags |= activeEdge[i];
            }
            edgeNormals[i] = normal;
            if (((HeightFieldShape*)this)->isBoundaryEdge(edge)) {
                if (flags) {
                    *flags |= boundaryEdge[i];
                }
            } else {
                NxVec3 other;
                NxU32 neighbours[2];
                NxU32 count;
                mpHeightField->getEdgeTriangleIndices(edge, neighbours, &count);
                if (count > 1) {
                    if (neighbours[0] != triangleIndex) {
                        if (worldSpace) {
                            other = sampleNormalToWorld(mpHeightField->getTriangleNormal(neighbours[0]));
                        } else {
                            other = heightFieldShapeToSampleSpace(this, mpHeightField->getTriangleNormal(neighbours[0]));
                        }
                    } else {
                        if (worldSpace) {
                            other = sampleNormalToWorld(mpHeightField->getTriangleNormal(neighbours[1]));
                        } else {
                            other = heightFieldShapeToSampleSpace(this, mpHeightField->getTriangleNormal(neighbours[1]));
                        }
                    }
                    other.normalize();
                    edgeNormals[i] += other;
                    edgeNormals[i] *= 0.5f;
                }
            }
        }
    }
    return mpHeightField->getTriangleMaterial(triangleIndex) != mHoleMaterial;
}

// Whether a triangle index names a triangle of the field: its cell is not on the last row or column.
bool HeightField::isValidTriangle(NxU32 triangleIndex) const
{
    u32 cell = triangleIndex >> 1;
    u32 row = cell / mNbColumns;
    if (row >= mNbRows - 1) {
        return false;
    }
    return cell % mNbColumns < mNbColumns - 1;
}

// The SDK's inline sample-space helpers of HeightFieldShape and HeightField: getTriangle above calls them out of
// line; the functions below expand them.

// a sample-space point (row, height, column) in world space: scaled, then the shape's pose (M * v + t).
inline NxVec3 HeightFieldShape::samplePointToWorld(NxVec3 v)
{
    NxVec3 dest;
    NxVec3 scaled;
    scaled.x = v.x * mRowScale;
    scaled.y = v.y * mHeightScale;
    scaled.z = v.z * mColumnScale;
    NxVec3 r = nxMatTimes(mAbsPose.rotation, scaled);
    dest = NxVec3(r.x + mAbsPose.translation.x, r.y + mAbsPose.translation.y, r.z + mAbsPose.translation.z);
    return dest;
}

// a sample-space point in shape space (the scales)
inline NxVec3 HeightFieldShape::samplePointToShape(const NxVec3& v)
{
    return NxVec3(v.x * mRowScale, v.y * mHeightScale, v.z * mColumnScale);
}

// a vertex in sample space: its row, its height, its column
inline NxVec3 HeightField::getVertex(NxU32 vertexIndex) const
{
    NxU32 row = vertexIndex / mNbColumns;
    NxU32 column = vertexIndex % mNbColumns;
    return NxVec3((f32)row, (f32)getSample(column + row * mNbColumns).height, (f32)column);
}

// a sample-space normal in world space: the inverse scales, then the shape's rotation
inline NxVec3 HeightFieldShape::sampleNormalToWorld(NxVec3 n)
{
    NxVec3 dest;
    NxVec3 scaled;
    scaled.x = n.x * mInvRowScale;
    scaled.y = n.y * mInvHeightScale;
    scaled.z = n.z * mInvColumnScale;
    mAbsPose.rotation.multiply(scaled, dest);
    return dest;
}

// The three vertices of a triangle: the cell's two
// triangles split along the diagonal the tessellation flag picks
inline void triangleVertexIndices(const HeightField* field, NxU32 triangleIndex, NxU32& v0, NxU32& v1, NxU32& v2)
{
    NxU32 cell = triangleIndex >> 1;
    if (field->getSample(triangleIndex >> 1).tessFlag) {
        if (!(triangleIndex & 1)) {
            v1 = cell;
            v0 = cell + field->mNbColumns;
            v2 = v0 + 1;
        } else {
            v2 = cell;
            v0 = cell + 1;
            v1 = cell + field->mNbColumns + 1;
        }
    } else {
        if (!(triangleIndex & 1)) {
            v0 = cell;
            v1 = cell + 1;
            v2 = cell + field->mNbColumns;
        } else {
            v2 = cell + 1;
            v0 = cell + field->mNbColumns;
            v1 = v0;
            v0++;
        }
    }
}

// a triangle's normal in sample space (unnormalized: the height differences along its two legs, y = 1)
inline NxVec3 HeightField::getTriangleNormal(NxU32 triangleIndex) const
{
    NxU32 v0, v1, v2;
    NxU32 cell = triangleIndex >> 1;
    NxU32 stride = mSampleStride;
    triangleVertexIndices(this, triangleIndex, v0, v1, v2);
    f32 h0 = ((const sPxHeightFieldSample*)((const u8*)mSamples + v0 * stride))->height;
    f32 h1 = ((const sPxHeightFieldSample*)((const u8*)mSamples + v1 * stride))->height;
    f32 h2 = ((const sPxHeightFieldSample*)((const u8*)mSamples + v2 * stride))->height;
    NxVec3 normal(0.0f, 1.0f, 0.0f);
    if (getSample(cell).tessFlag) {
        if (!(triangleIndex & 1)) {
            normal.x = -(h0 - h1);
            normal.z = -(h2 - h0);
        } else {
            normal.x = -(h1 - h0);
            normal.z = -(h0 - h2);
        }
    } else {
        if (!(triangleIndex & 1)) {
            normal.x = -(h2 - h0);
            normal.z = -(h1 - h0);
        } else {
            normal.x = -(h0 - h2);
            normal.z = -(h0 - h1);
        }
    }
    return normal;
}

// whether an edge (cell * 3 + 0 row edge, 1 diagonal, 2 column edge) is convex: the height step across it
// against the field's convexity threshold, the sign by the thickness; the field's last row and column have none
inline bool HeightField::isConvexEdge(NxU32 edgeIndex) const
{
    u32 cell = edgeIndex / 3;
    NxU32 nbColumns = mNbColumns;
    NxU32 row = cell / nbColumns;
    if (row > mNbRows - 2) {
        return false;
    }
    NxU32 column = cell - row * nbColumns;
    if (column > nbColumns - 2) {
        return false;
    }
    f32 convexity = 0.0f;
    // one set of heights for cases 0 and 2, zeroed first
    f32 a0 = 0.0f, a1 = 0.0f, b0 = 0.0f, b1 = 0.0f;
    switch (edgeIndex % 3) {
    case 0: {
        if (row < 1) {
            return false;
        }
        if (getSample(cell - mNbColumns).tessFlag) {
            a0 = getSample(cell - mNbColumns).height;
            a1 = getSample(cell).height;
        } else {
            a0 = getSample(cell - mNbColumns + 1).height;
            a1 = getSample(cell + 1).height;
        }
        if (getSample(cell).tessFlag) {
            b0 = getSample(cell + 1).height;
            b1 = getSample(cell + mNbColumns + 1).height;
        } else {
            b0 = getSample(cell).height;
            b1 = getSample(cell + mNbColumns).height;
        }
        convexity = (a1 - a0) - (b1 - b0);
        break;
    }
    case 1: {
        f32 h00 = getSample(cell).height;
        f32 h01 = getSample(cell + 1).height;
        f32 h10 = getSample(cell + mNbColumns).height;
        f32 h11 = getSample(cell + mNbColumns + 1).height;
        if (getSample(cell).tessFlag) {
            convexity = (h00 + h11) - (h01 + h10);
        } else {
            convexity = (h10 + h01) - (h00 + h11);
        }
        break;
    }
    case 2: {
        if (column < 1) {
            return false;
        }
        if (getSample(cell - 1).tessFlag) {
            a0 = getSample(cell - 1).height;
            a1 = getSample(cell).height;
        } else {
            a0 = getSample(cell - 1 + mNbColumns).height;
            a1 = getSample(cell + mNbColumns).height;
        }
        if (getSample(cell).tessFlag) {
            b0 = getSample(cell + mNbColumns).height;
            b1 = getSample(cell + mNbColumns + 1).height;
        } else {
            b0 = getSample(cell).height;
            b1 = getSample(cell + 1).height;
        }
        convexity = (a1 - a0) - (b1 - b0);
        break;
    }
    }
    if (mVerticalExtent <= 0.0f) {
        return convexity > mConvexEdgeThreshold;
    }
    return convexity < -mConvexEdgeThreshold;
}

// the triangles on either side of an edge (one at the field's border)
inline void HeightField::getEdgeTriangleIndices(NxU32 edgeIndex, NxU32* triangles, NxU32* count) const
{
    NxU32 cell = edgeIndex / 3;
    *count = 0;
    NxU32 row = cell / mNbColumns;
    NxU32 column = cell - row * mNbColumns;
    switch (edgeIndex % 3) {
    case 0:
        if (column >= mNbColumns - 1) {
            return;
        }
        if (row != 0) {
            if (getSample(cell - mNbColumns).tessFlag) {
                triangles[0] = (cell - mNbColumns) * 2;
                *count = 1;
            } else {
                triangles[0] = (cell - mNbColumns) * 2 + 1;
                *count = 1;
            }
        }
        if (row >= mNbRows - 1) {
            return;
        }
        if (getSample(cell).tessFlag) {
            triangles[(*count)++] = cell * 2 + 1;
        } else {
            triangles[(*count)++] = cell * 2;
        }
        break;
    case 1:
        if (row >= mNbRows - 1) {
            return;
        }
        if (column >= mNbColumns - 1) {
            return;
        }
        triangles[0] = cell * 2;
        *count = 1;
        triangles[1] = cell * 2 + 1;
        *count = 2;
        break;
    case 2:
        if (row >= mNbRows - 1) {
            return;
        }
        if (column != 0) {
            triangles[0] = (cell - 1) * 2 + 1;
            *count = 1;
        }
        if (column >= mNbColumns - 1) {
            return;
        }
        triangles[(*count)++] = cell * 2;
        break;
    }
}

// the height field's interface object
int HeightFieldShape::getHeightField()
{
    return mpHeightField->getNpHeightField();
}

HeightField* HeightFieldShape::getNvHeightField()
{
    return mpHeightField;
}

HeightField* HeightFieldShape::getConstNvHeightField()
{
    return mpHeightField;
}

void HeightFieldShape::setHeightField(NvHeightField* field)
{
    mpHeightField = (HeightField*)field;
}

// The NxVec3 operators: getTriangle above calls them out of line; the normals below expand them.
#include "physx/NxVecInline.h"

// the smooth normal under a shape-space point: the vertex normals of the triangle under it, interpolated
// over the cell
NxVec3 HeightFieldShape::getSmoothNormal(f32 x, f32 z)
{
    NxU32 row;
    NxU32 column;
    f32 u;
    f32 v;
    x /= mRowScale;
    z /= mColumnScale;
    mpHeightField->computeCellCoordinates(x, z, row, column, u, v);
    NxU32 vertex = column + row * mpHeightField->mNbColumns;
    NxVec3 normal(0.0f, 0.0f, 0.0f);
    if (mpHeightField->getSample(vertex).tessFlag) {
        if (v > u) {
            NxVec3 n0 = getVertexNormal(vertex);
            NxVec3 n1 = getVertexNormal(vertex + 1);
            NxVec3 n2 = getVertexNormal(vertex + mpHeightField->mNbColumns + 1);
            normal = n0 + v * (n1 - n0) + u * (n2 - n1);
        } else {
            NxVec3 n0 = getVertexNormal(vertex);
            NxVec3 n1 = getVertexNormal(vertex + mpHeightField->mNbColumns);
            NxVec3 n2 = getVertexNormal(vertex + mpHeightField->mNbColumns + 1);
            normal = n0 + u * (n1 - n0) + v * (n2 - n1);
        }
    } else {
        if (u + v < 1.0f) {
            NxVec3 n0 = getVertexNormal(vertex);
            NxVec3 n1 = getVertexNormal(vertex + 1);
            NxVec3 n2 = getVertexNormal(vertex + mpHeightField->mNbColumns);
            normal = n0 + v * (n1 - n0) + u * (n2 - n0);
        } else {
            NxVec3 n0 = getVertexNormal(vertex + mpHeightField->mNbColumns + 1);
            NxVec3 n1 = getVertexNormal(vertex + mpHeightField->mNbColumns);
            NxVec3 n2 = getVertexNormal(vertex + 1);
            normal = n0 + (1.0f - v) * (n1 - n0) + (1.0f - u) * (n2 - n0);
        }
    }
    return normal;
}

// getVertexNormal's edge loop body, triangle normal and mean as inlines
static inline NxVec3 meanNormal(const HeightFieldShape* shape, const NxVec3& sum, NxU32 nbNormals)
{
    f32 inv = 1.0f / nbNormals;
    NxVec3 mean = sum * inv;
    return NxVec3(mean.x * shape->mInvRowScale, mean.y * shape->mInvHeightScale, mean.z * shape->mInvColumnScale);
}

static inline NxVec3 triangleNormalOf(const HeightField* field, NxU32 triangle)
{
    return field->getTriangleNormal(triangle);
}

// Case 2 shares the edge's field, case 1 reloads it through the const accessor
static inline void addEdgeNormals(const HeightFieldShape* shape, NxU32 edge, NxVec3& sum, NxU32& nbNormals, NxVec3& normal)
{
    NxU32 triangles[2];
    NxU32 count;
    const HeightField* edgeField = shape->mpHeightField;
    edgeField->getEdgeTriangleIndices(edge, triangles, &count);
    switch (count) {
    case 2:
        if (triangleMaterial(*edgeField, triangles[1]) != shape->mHoleMaterial) {
            normal = triangleNormalOf(edgeField, triangles[1]);
            normal.normalize();
            sum += normal;
            nbNormals++;
        }
    case 1:
        const HeightField* caseField = &shapeHeightField(shape);
        if (triangleMaterial(*caseField, triangles[0]) != shape->mHoleMaterial) {
            {
                NxVec3 triangleNormal = triangleNormalOf(caseField, triangles[0]);
                normal = triangleNormal;
            }
            normal.normalize();
            sum += normal;
            nbNormals++;
        }
    }
}

// a vertex's normal in shape space: the mean of the normalized normals of the solid triangles on the edges
// around it, times the inverse scales
NxVec3 HeightFieldShape::getVertexNormal(NxU32 vertexIndex) const
{
    const HeightField* field = mpHeightField;
    NxU32 edges[8];
    NxU32 nbEdges = 0;
    NxU32 column;
    NxU32 row = vertexIndex / field->mNbColumns;
    column = vertexIndex - row * field->mNbColumns;
    if (row != 0) {
        edges[nbEdges++] = (vertexIndex - field->mNbColumns) * 3 + 2;
    }
    if (column < field->mNbColumns - 1) {
        if (row != 0 && !field->getSample(vertexIndex - field->mNbColumns).tessFlag) {
            edges[nbEdges++] = (vertexIndex - field->mNbColumns) * 3 + 1;
        }
        edges[nbEdges++] = vertexIndex * 3;
        if (row < field->mNbRows - 1 && field->getSample(vertexIndex).tessFlag) {
            edges[nbEdges++] = vertexIndex * 3 + 1;
        }
    }
    if (row < field->mNbRows - 1) {
        edges[nbEdges++] = vertexIndex * 3 + 2;
    }
    if (column != 0) {
        if (row < field->mNbRows - 1 && !field->getSample(vertexIndex - 1).tessFlag) {
            edges[nbEdges++] = (vertexIndex - 1) * 3 + 1;
        }
        edges[nbEdges++] = (vertexIndex - 1) * 3;
        if (row != 0 && field->getSample(vertexIndex - field->mNbColumns - 1).tessFlag) {
            edges[nbEdges++] = (vertexIndex - field->mNbColumns - 1) * 3 + 1;
        }
    }

    NxVec3 sum(0.0f, 0.0f, 0.0f);
    NxU32 nbNormals = 0;
    for (NxU32 i = 0; i < nbEdges; i++) {
        NxVec3 normal;
        addEdgeNormals(this, edges[i], sum, nbNormals, normal);
    }
    return meanNormal(this, sum, nbNormals);
}

inline u32 HeightField::getRowCount() const
{
    return mNbRows;
}

inline u32 HeightField::getColumnCount() const
{
    return mNbColumns;
}

inline f32 HeightField::getHeight(NxU32 vertexIndex) const
{
    return getSample(vertexIndex).height;
}

// clips a direction at an edge: for each solid triangle on the edge, the direction's part along the edge's
// normal in the triangle's plane (towards its third vertex) is removed when positive; returns whether any was
bool HeightFieldShape::clipDirectionAtEdge(NxVec3& direction, NxU32 edgeIndex) const
{
    NxU32 vertexIndex = edgeIndex / 3;
    NxU32 row = vertexIndex / mpHeightField->getColumnCount();
    NxU32 column = vertexIndex % mpHeightField->getColumnCount();
    NxU32 nbColumns = mpHeightField->getColumnCount();
    NxU32 nbRows = mpHeightField->getRowCount();
    heightFieldGetFormatInline(mpHeightField);
    bool result = false;
    switch (edgeIndex % 3) {
    case 0:
        if (row != 0) {
            NxU32 above = vertexIndex - nbColumns;
            if (mpHeightField->isZerothVertexShared(above)) {
                if (mpHeightField->getMaterialIndex0(above) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(above);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
                    NxVec3 edge(0.0f, h2 - h1, mColumnScale);
                    NxVec3 side(-mRowScale, h0 - h1, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            } else {
                if (mpHeightField->getMaterialIndex1(above) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(above + 1);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    NxVec3 edge(0.0f, h2 - h1, -mColumnScale);
                    NxVec3 side(-mRowScale, h0 - h1, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            }
        }
        if (row < nbRows - 1) {
            if (mpHeightField->isZerothVertexShared(vertexIndex)) {
                if (mpHeightField->getMaterialIndex1(vertexIndex) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns + 1);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    NxVec3 edge(0.0f, h2 - h0, -mColumnScale);
                    NxVec3 side(mRowScale, h1 - h0, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            } else {
                if (mpHeightField->getMaterialIndex0(vertexIndex) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
                    NxVec3 edge(0.0f, h2 - h0, mColumnScale);
                    NxVec3 side(mRowScale, h1 - h0, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            }
        }
        break;
    case 1:
        if (row < nbRows - 1 && column < nbColumns - 1) {
            f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex);
            f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
            f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
            f32 h3 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns + 1);
            if (mpHeightField->isZerothVertexShared(vertexIndex)) {
                NxVec3 edge(mRowScale, h3 - h0, mColumnScale);
                f32 sq = ((const IceMaths::Point&)edge).SquareMagnitude();
                if (mpHeightField->getMaterialIndex0(vertexIndex) != mHoleMaterial) {
                    NxVec3 side(mRowScale, h2 - h0, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / sq;
                    f32 d = normal.dot(direction);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
                if (mpHeightField->getMaterialIndex1(vertexIndex) != mHoleMaterial) {
                    NxVec3 side1(0.0f, h1 - h0, mColumnScale);
                    NxVec3 normal1 = side1 - edge * edge.dot(side1) / sq;
                    f32 d = normal1.dot(direction);
                    if (d > 0.0f) {
                        direction -= normal1 * d / ((const IceMaths::Point&)normal1).SquareMagnitude();
                        result = true;
                    }
                }
            } else {
                NxVec3 edge(mRowScale, h2 - h1, -mColumnScale);
                f32 sq = ((const IceMaths::Point&)edge).SquareMagnitude();
                if (mpHeightField->getMaterialIndex0(vertexIndex) != mHoleMaterial) {
                    NxVec3 side(0.0f, h0 - h1, -mColumnScale);
                    NxVec3 normal = side - edge * edge.dot(side) / sq;
                    f32 d = normal.dot(direction);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
                if (mpHeightField->getMaterialIndex1(vertexIndex) != mHoleMaterial) {
                    NxVec3 side1(mRowScale, h3 - h1, 0.0f);
                    NxVec3 normal1 = side1 - edge * edge.dot(side1) / sq;
                    f32 d = normal1.dot(direction);
                    if (d > 0.0f) {
                        direction -= normal1 * d / ((const IceMaths::Point&)normal1).SquareMagnitude();
                        result = true;
                    }
                }
            }
        }
        break;
    case 2:
        if (column != 0) {
            if (mpHeightField->isZerothVertexShared(vertexIndex - 1)) {
                if (mpHeightField->getMaterialIndex1(vertexIndex - 1) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex - 1);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    NxVec3 side(0.0f, h0 - h1, -mColumnScale);
                    NxVec3 edge(mRowScale, h2 - h1, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            } else {
                if (mpHeightField->getMaterialIndex1(vertexIndex - 1) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex + (nbColumns - 1));
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    NxVec3 side(0.0f, h0 - h1, -mColumnScale);
                    NxVec3 edge(-mRowScale, h2 - h1, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            }
        }
        if (column < nbColumns - 1) {
            if (mpHeightField->isZerothVertexShared(vertexIndex)) {
                if (mpHeightField->getMaterialIndex0(vertexIndex) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns + 1);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    NxVec3 side(0.0f, h1 - h0, mColumnScale);
                    NxVec3 edge(-mRowScale, h2 - h0, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            } else {
                if (mpHeightField->getMaterialIndex0(vertexIndex) != mHoleMaterial) {
                    f32 h0 = mHeightScale * mpHeightField->getHeight(vertexIndex);
                    f32 h1 = mHeightScale * mpHeightField->getHeight(vertexIndex + 1);
                    f32 h2 = mHeightScale * mpHeightField->getHeight(vertexIndex + nbColumns);
                    NxVec3 side(0.0f, h1 - h0, mColumnScale);
                    NxVec3 edge(mRowScale, h2 - h0, 0.0f);
                    NxVec3 normal = side - edge * edge.dot(side) / ((const IceMaths::Point&)edge).SquareMagnitude();
                    f32 d = direction.dot(normal);
                    if (d > 0.0f) {
                        direction -= normal * d / ((const IceMaths::Point&)normal).SquareMagnitude();
                        result = true;
                    }
                }
            }
        }
        break;
    }
    return result;
}

extern "C" int heightFieldGetFormatInline(const HeightField* field)
{
    return field->mFormat;
}

// clips a direction at a vertex: for each of the (up to four) grid edges leaving the vertex, the direction's
// part along the edge is removed when positive; returns whether any was
bool HeightFieldShape::clipDirectionAtVertex(NxVec3& direction, NxU32 vertexIndex)
{
    const HeightField* field = mpHeightField;
    NxU32 nbColumns = field->getColumnCount();
    NxU32 row = vertexIndex / nbColumns;
    NxU32 column = vertexIndex % nbColumns;
    f32 height = field->getHeight(vertexIndex);
    bool result = false;
    if (row != 0) {
        NxVec3 edge(-mRowScale, mHeightScale * (mpHeightField->getHeight(vertexIndex - nbColumns) - height), 0.0f);
        f32 d = edge.dot(direction);
        if (d > 0.0f) {
            direction -= edge * d / edge.magnitudeSquared();
            result = true;
        }
    }
    if (row < mpHeightField->getRowCount() - 1) {
        NxVec3 edge(mRowScale, mHeightScale * (mpHeightField->getHeight(vertexIndex + mpHeightField->getColumnCount()) - height), 0.0f);
        f32 d = edge.dot(direction);
        if (d > 0.0f) {
            direction -= edge * d / edge.magnitudeSquared();
            result = true;
        }
    }
    if (column != 0) {
        NxVec3 edge(0.0f, mHeightScale * (mpHeightField->getHeight(vertexIndex - 1) - height), -mColumnScale);
        f32 d = edge.dot(direction);
        if (d > 0.0f) {
            direction -= edge * d / edge.magnitudeSquared();
            result = true;
        }
    }
    if (column < mpHeightField->getColumnCount() - 1) {
        NxVec3 edge(0.0f, mHeightScale * (mpHeightField->getHeight(vertexIndex + 1) - height), mColumnScale);
        f32 d = edge.dot(direction);
        if (d > 0.0f) {
            direction -= edge * d / edge.magnitudeSquared();
            result = true;
        }
    }
    return result;
}

// whether an edge bounds the solid part of the field: of its two triangles exactly one is a hole, or its only
// triangle is not a hole
bool HeightFieldShape::isBoundaryEdge(NxU32 edgeIndex)
{
    const HeightField* field = mpHeightField;
    NxU32 triangles[2];
    NxU32 count;
    field->getEdgeTriangleIndices(edgeIndex, triangles, &count);
    if (count > 1) {
        u16 material0 = triangleMaterial(*field, triangles[0]);
        u16 material1 = triangleMaterial(*field, triangles[1]);
        if (material0 == mHoleMaterial) {
            return material1 != mHoleMaterial;
        }
        if (material1 == mHoleMaterial) {
            return material0 != mHoleMaterial;
        }
        return false;
    }
    u16 material = triangleMaterial(*field, triangles[0]);
    return material != mHoleMaterial;
}

// The edges around a vertex
inline void HeightField::getVertexEdgeIndices(NxU32 vertexIndex, NxU32* edgeIndices, NxU32& count) const
{
    count = 0;
    NxU32 row = vertexIndex / mNbColumns;
    NxU32 column = vertexIndex - row * mNbColumns;
    if (row != 0) {
        edgeIndices[count++] = (vertexIndex - mNbColumns) * 3 + 2;
    }
    if (column < mNbColumns - 1) {
        if (row != 0 && !getSample(vertexIndex - mNbColumns).tessFlag) {
            edgeIndices[count++] = (vertexIndex - mNbColumns) * 3 + 1;
        }
        edgeIndices[count++] = vertexIndex * 3;
        if (row < mNbRows - 1 && getSample(vertexIndex).tessFlag) {
            edgeIndices[count++] = vertexIndex * 3 + 1;
        }
    }
    if (row < mNbRows - 1) {
        edgeIndices[count++] = vertexIndex * 3 + 2;
    }
    if (column != 0) {
        if (row < mNbRows - 1 && !getSample(vertexIndex - 1).tessFlag) {
            edgeIndices[count++] = (vertexIndex - 1) * 3 + 1;
        }
        edgeIndices[count++] = (vertexIndex - 1) * 3;
        if (row != 0 && getSample(vertexIndex - mNbColumns - 1).tessFlag) {
            edgeIndices[count++] = (vertexIndex - mNbColumns - 1) * 3 + 1;
        }
    }
}

// whether an edge takes part in collisions: an edge with one solid triangle (a border, unless the field's flag
// flag bit 0 excludes the borders), or between two solid triangles a convex one
bool HeightFieldShape::isBoundaryOrConvexEdge(NxU32 edgeIndex) const
{
    const HeightField* field = &shapeHeightField(this);
    NxU32 triangles[2];
    NxU32 count;
    field->getEdgeTriangleIndices(edgeIndex, triangles, &count);
    if (count > 1) {
        u16 material0 = triangleMaterial(*field, triangles[0]);
        u16 material1 = triangleMaterial(*field, triangles[1]);
        if (material0 == mHoleMaterial) {
            return material1 != mHoleMaterial;
        }
        if (material1 == mHoleMaterial) {
            return material0 != mHoleMaterial;
        }
    } else {
        if (field->mFlags & 1) {
            return false;
        }
        u16 material = triangleMaterial(*field, triangles[0]);
        return material != mHoleMaterial;
    }
    return field->isConvexEdge(edgeIndex);
}

// Whether a vertex is convex: its height's second differences along the row and the column (where it has both
// neighbours), not a saddle, their sum against the threshold with the sign by the thickness
inline bool HeightField::isConvexVertex(NxU32 vertexIndex) const
{
    f32 weightRow = 0.0f;
    f32 weightColumn = 0.0f;
    f32 curvatureRow = 0.0f;
    f32 curvatureColumn = 0.0f;
    NxU32 row = vertexIndex / mNbColumns;
    NxU32 column = vertexIndex - row * mNbColumns;
    f32 height2 = 2.0f * getHeight(vertexIndex);
    if (row != 0 && row < mNbRows - 1) {
        curvatureRow = height2 - getHeight(vertexIndex + mNbColumns) - getHeight(vertexIndex - mNbColumns);
        weightRow = 1.0f;
    }
    if (column != 0 && column < mNbColumns - 1) {
        curvatureColumn = height2 - getHeight(vertexIndex + 1) - getHeight(vertexIndex - 1);
        weightColumn = 1.0f;
    }
    if (weightRow || weightColumn) {
        if (curvatureRow > 0.0f && curvatureColumn < 0.0f) {
            return false;
        }
        if (curvatureRow < 0.0f && curvatureColumn > 0.0f) {
            return false;
        }
        if (mVerticalExtent <= 0.0f) {
            return curvatureRow + curvatureColumn > mConvexEdgeThreshold;
        }
        return curvatureRow + curvatureColumn < -mConvexEdgeThreshold;
    }
    return true;
}

// whether a vertex takes part in collisions: one of the edges around it bounds the solid part, or it has
// solid triangles and is convex; with the field's flag bit 0 the border vertices never do
bool HeightFieldShape::isBoundaryOrConvexVertex(NxU32 vertexIndex)
{
    const HeightField* field = mpHeightField;
    if (field->mFlags & 1) {
        NxU32 row = vertexIndex / field->mNbRows;
        NxU32 column = vertexIndex - row * field->mNbRows;
        if (row < 1 || column < 1 || row > field->mNbRows - 2 || column > field->mNbColumns - 2) {
            return false;
        }
    }
    NxU32 edges[8];
    NxU32 nbSolid = 0;
    NxU32 nbBoundary = 0;
    NxU32 count;
    mpHeightField->getVertexEdgeIndices(vertexIndex, edges, count);
    for (NxU32 i = 0; i < count; i++) {
        NxU32 triangles[2];
        NxU32 n;
        mpHeightField->getEdgeTriangleIndices(edges[i], triangles, &n);
        if (n > 1) {
            if (triangleMaterial(shapeHeightField(this), triangles[0]) != mHoleMaterial) {
                nbSolid++;
                if (triangleMaterial(shapeHeightField(this), triangles[1]) == mHoleMaterial) {
                    nbBoundary++;
                }
            }
            if (triangleMaterial(shapeHeightField(this), triangles[1]) != mHoleMaterial) {
                nbSolid++;
                if (triangleMaterial(shapeHeightField(this), triangles[0]) == mHoleMaterial) {
                    nbBoundary++;
                }
            }
        } else if (triangleMaterial(shapeHeightField(this), triangles[0]) != mHoleMaterial) {
            nbSolid++;
            nbBoundary++;
        }
    }
    return nbBoundary != 0 || (nbSolid != 0 && mpHeightField->isConvexVertex(vertexIndex));
}

// Whether a shape-space point (x, z) lies over the field (in sample space inside its first and last rows and columns)
inline bool HeightFieldShape::isOverField(f32 x, f32 z) const
{
    x *= mInvRowScale;
    z *= mInvColumnScale;
    f32 fx = x;
    f32 fz = z;
    return !(fx < 0.0f) && !(fz < 0.0f) && fx < (f32)(mpHeightField->getRowCount() - 1) && fz < (f32)(mpHeightField->getColumnCount() - 1);
}

// The triangle under a sample-space point (x, z), the point clamped to the field's cells (HeightField
// getTriangleIndex, inline here)
inline NxU32 triangleIndexAt(const HeightField* field, f32 x, f32 z)
{
    f32 u; // the fractions
    f32 v;
    f32 fx = x;
    f32 fz = z;
    if (fx < 0.0f) {
        fx = 0.0f;
    }
    if (fz < 0.0f) {
        fz = 0.0f;
    }
    NxU32 row = (NxU32)fx;
    u = fx - (f32)row;
    if (row > field->getRowCount() - 2) {
        row = field->getRowCount() - 2;
        u = 1.0f;
    }
    NxU32 column = (NxU32)fz;
    v = fz - (f32)column;
    if (column > field->getColumnCount() - 2) {
        column = field->getColumnCount() - 2;
        v = 1.0f;
    }
    NxU32 cell = column + row * field->getColumnCount();
    if (field->getSample(cell).tessFlag) {
        if (v > u) {
            return cell * 2 + 1;
        }
        return cell * 2;
    }
    if (u + v > 1.0f) {
        return cell * 2 + 1;
    }
    return cell * 2;
}

// the solid triangle under a shape-space point (x, z), or -1 (off the field or a hole)
NxU32 HeightFieldShape::getSolidTriangleAt(f32 x, f32 z)
{
    if (isOverField(x, z)) {
        const HeightField* field = mpHeightField;
        NxU32 triangle = triangleIndexAt(field, x * mInvRowScale, z * mInvColumnScale);
        return triangleMaterial(*field, triangle) == mHoleMaterial ? 0xFFFFFFFF : triangle;
    }
    return 0xFFFFFFFF;
}

// the first solid triangle on an edge, or -1
NxU32 HeightFieldShape::getEdgeSolidTriangle(NxU32 edgeIndex)
{
    const HeightField* field = mpHeightField;
    NxU32 triangles[2];
    NxU32 count;
    field->getEdgeTriangleIndices(edgeIndex, triangles, &count);
    if (count > 1) {
        if (triangleMaterial(*field, triangles[0]) != mHoleMaterial) {
            return triangles[0];
        }
        u16 hole = mHoleMaterial;
        if (triangleMaterial(*field, triangles[1]) != hole) {
            return triangles[1];
        }
    } else if (triangleMaterial(*field, triangles[0]) != mHoleMaterial) {
        return triangles[0];
    }
    return 0xFFFFFFFF;
}

// a solid triangle at a vertex: the first one getEdgeSolidTriangle finds on every other edge around it, or -1
NxU32 HeightFieldShape::getVertexSolidTriangle(NxU32 vertexIndex)
{
    NxU32 edges[8];
    NxU32 count;
    mpHeightField->getVertexEdgeIndices(vertexIndex, edges, count);
    for (NxU32 i = 0; i < count; i += 2) {
        NxU32 triangle = ((HeightFieldShape*)this)->getEdgeSolidTriangle(edges[i]);
        if (triangle != 0xFFFFFFFF) {
            return triangle;
        }
    }
    return 0xFFFFFFFF;
}

// A vertex's height in shape space
inline f32 HeightFieldShape::scaledHeight(NxU32 vertexIndex) const
{
    return mHeightScale * mpHeightField->getHeight(vertexIndex);
}

// an edge's first vertex and the vector to its second, in shape space (cell * 3 + 0 along the column, 1 the
// diagonal the tessellation flag picks, 2 along the row)
void HeightFieldShape::getEdge(NxU32 edgeIndex, NxVec3& origin, NxVec3& extent)
{
    NxU32 cell = edgeIndex / 3;
    const HeightField* field = mpHeightField;
    NxU32 row = cell / field->mNbColumns;
    NxU32 column = cell - row * field->mNbColumns;
    switch (edgeIndex % 3) {
    case 0: {
        f32 height0 = mHeightScale * field->getHeight(cell);
        f32 height1 = mHeightScale * field->getHeight(cell + 1);
        origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
        extent = NxVec3(0.0f, height1 - height0, mColumnScale);
        break;
    }
    case 1:
        if (mpHeightField->getSample(cell).tessFlag) {
            f32 height0 = mHeightScale * field->getHeight(cell);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns + 1);
            origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
            extent = NxVec3(mRowScale, height1 - height0, mColumnScale);
        } else {
            f32 height0 = mHeightScale * field->getHeight(cell + 1);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns);
            origin = NxVec3((f32)row * mRowScale, height0, (f32)(column + 1) * mColumnScale);
            extent = NxVec3(mRowScale, height1 - height0, -mColumnScale);
        }
        break;
    case 2: {
        f32 height0 = mHeightScale * field->getHeight(cell);
        f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns);
        origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
        extent = NxVec3(mRowScale, height1 - height0, 0.0f);
        break;
    }
    }
}

// an edge's vector in shape space (zero for an index that is no edge)
NxVec3 HeightFieldShape::getEdgeVector(NxU32 edgeIndex)
{
    NxU32 cell = edgeIndex / 3;
    switch (edgeIndex % 3) {
    case 0: {
        f32 height0 = mHeightScale * mpHeightField->getHeight(cell);
        f32 height1 = mHeightScale * mpHeightField->getHeight(cell + 1);
        return NxVec3(0.0f, height1 - height0, mColumnScale);
    }
    case 1: {
        const HeightField* field = mpHeightField;
        if (mpHeightField->getSample(cell).tessFlag) {
            f32 height0 = mHeightScale * field->getHeight(cell);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns + 1);
            return NxVec3(mRowScale, height1 - height0, mColumnScale);
        } else {
            f32 height0 = mHeightScale * field->getHeight(cell + 1);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns);
            return NxVec3(mRowScale, height1 - height0, -mColumnScale);
        }
    }
    case 2: {
        f32 height0 = mHeightScale * mpHeightField->getHeight(cell);
        f32 height1 = mHeightScale * mpHeightField->getHeight(cell + mpHeightField->mNbColumns);
        return NxVec3(mRowScale, height1 - height0, 0.0f);
    }
    }
    return NxVec3(0.0f, 0.0f, 0.0f);
}

// the points of a cell closest to a shape-space point, each with the solid triangle it belongs to: the
// projections into the cell's two triangles, then (with testEdges) the closest points of its edges and vertices that
// a found projection does not cover (the far row / column edges and vertices only in the field's last row / column);
// returns their number
NxU32 HeightFieldShape::findClosestPointsOnCell(NxU32 row, NxU32 column, const NxVec3& point, NxVec3* points,
                                                NxU32* features, bool testEdges) const
{
    const HeightField* field = mpHeightField;
    NxU32 count = 0;
    NxU32 cell = column + row * field->mNbColumns;
    NxU32 edge = cell * 3;
    bool lastRow = row == field->mNbRows - 2;
    bool lastColumn = column == field->mNbColumns - 2;
    bool testVertex0 = testEdges;
    bool testEdge2 = testEdges;
    bool testDiagonal = testEdges;
    bool testVertex1 = lastColumn && testEdges;
    bool testVertex2 = lastRow && testEdges;
    bool testEdge4 = lastColumn && testEdges;
    bool testEdge3 = lastRow && testEdges;
    bool testVertex3 = lastRow && lastColumn && testEdges;
    NxU32 triangle0 = cell * 2;
    u16 material0 = triangleMaterial(*field, triangle0);
    NxU32 triangle1 = triangle0 + 1;
    u16 material1 = triangleMaterial(*field, triangle1);

    NxVec3 projection0;
    if (material0 != mHoleMaterial && ((HeightFieldShape*)this)->projectPointOnTriangle(triangle0, point, projection0)) {
        points[0] = projection0;
        if (features) {
            features[0] = triangle0;
        }
        testDiagonal = false;
        testEdge2 = false;
        testVertex0 = false;
        testVertex2 = false;
        count = 1;
    }
    NxVec3 projection1;
    if (material1 != mHoleMaterial && ((HeightFieldShape*)this)->projectPointOnTriangle(triangle1, point, projection1)) {
        points[count] = projection1;
        if (features) {
            features[count] = triangle1;
        }
        testEdge4 = false;
        testDiagonal = false;
        testVertex1 = false;
        testVertex3 = false;
        count++;
    }

    if (testVertex0 || testEdges || testVertex1) {
        NxVec3 closest;
        f32 t = ((HeightFieldShape*)this)->projectPointOnEdge(edge, point, closest);
        if (t <= 0.0f) {
            if (testVertex0 && ((HeightFieldShape*)this)->getVertexSolidTriangle(cell) != 0xFFFFFFFF) {
                points[count] = closest;
                if (features) {
                    features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getVertexSolidTriangle(cell);
                }
                count++;
            }
            testVertex0 = false;
        } else if (t < 1.0f) {
            if (testEdges && ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge) != 0xFFFFFFFF) {
                if (features) {
                    features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge);
                }
                points[count] = closest;
                if (features) {
                    features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge);
                }
                count++;
            }
        } else if (testVertex1 && ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + 1) != 0xFFFFFFFF) {
            points[count] = closest;
            if (features) {
                features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + 1);
            }
            count++;
        }
    }

    if (testVertex0 || testEdge2 || testVertex2) {
        NxVec3 closest;
        f32 t = ((HeightFieldShape*)this)->projectPointOnEdge(edge + 2, point, closest);
        if (t <= 0.0f) {
            if (testVertex0 && ((HeightFieldShape*)this)->getVertexSolidTriangle(cell) != 0xFFFFFFFF) {
                points[count] = closest;
                if (features) {
                    features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getVertexSolidTriangle(cell);
                }
                count++;
            }
        } else if (t < 1.0f) {
            if (testEdge2 && ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + 2) != 0xFFFFFFFF) {
                points[count] = closest;
                if (features) {
                    features[count] = ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + 2);
                }
                count++;
            }
        } else if (testVertex2 && ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + mpHeightField->mNbColumns) != 0xFFFFFFFF) {
            points[count] = closest;
            if (features) {
                features[count] = material0 != mHoleMaterial ? triangle0 : ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + mpHeightField->mNbColumns);
            }
            count++;
        }
    }

    if (testEdge3) {
        NxVec3 closest;
        f32 t = ((HeightFieldShape*)this)->projectPointOnEdge(edge + mpHeightField->mNbColumns * 3, point, closest);
        if (!(t <= 0.0f) && t < 1.0f && ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + mpHeightField->mNbColumns * 3) != 0xFFFFFFFF) {
            points[count] = closest;
            if (features) {
                features[count] = material1 != mHoleMaterial ? triangle1 : ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + mpHeightField->mNbColumns * 3);
            }
            count++;
        }
    }

    if (testEdge4) {
        NxVec3 closest;
        f32 t = ((HeightFieldShape*)this)->projectPointOnEdge(edge + 5, point, closest);
        if (!(t <= 0.0f) && t < 1.0f && ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + 5) != 0xFFFFFFFF) {
            points[count] = closest;
            if (features) {
                features[count] = ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + 5);
            }
            count++;
        }
    }

    if (testVertex3 && ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + mpHeightField->mNbColumns + 1) != 0xFFFFFFFF) {
        points[count] = NxVec3((f32)(row + 1) * mRowScale, mHeightScale * mpHeightField->getHeight(cell + mpHeightField->mNbColumns + 1),
                               (f32)(column + 1) * mColumnScale);
        if (features) {
            features[count] = material1 != mHoleMaterial ? triangle1 : ((HeightFieldShape*)this)->getVertexSolidTriangle(cell + ((HeightFieldShape*)this)->mpHeightField->mNbColumns + 1);
        }
        count++;
    }

    if (testDiagonal && ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge + 1) != 0xFFFFFFFF) {
        NxVec3 closest;
        f32 t = ((HeightFieldShape*)this)->projectPointOnEdge(edge + 1, point, closest);
        if (!(t <= 0.0f) && t < 1.0f) {
            points[count] = closest;
            if (features) {
                features[count] = material0 != mHoleMaterial ? triangle0 : triangle1;
            }
            count++;
        }
    }
    return count;
}

// the point of an edge closest to a shape-space point; returns its parameter along the edge (the point
// clamped to the edge's ends outside 0 .. 1)
f32 HeightFieldShape::projectPointOnEdge(NxU32 edgeIndex, const NxVec3& point, NxVec3& closest)
{
    NxVec3 origin;
    NxVec3 extent;
    f32 length;
    NxU32 cell = edgeIndex / 3;
    const HeightField* field = mpHeightField;
    NxU32 row = cell / field->mNbColumns;
    NxU32 column = cell - row * field->mNbColumns;
    switch (edgeIndex % 3) {
    case 0: {
        f32 height0 = mHeightScale * field->getHeight(cell);
        f32 height1 = mHeightScale * field->getHeight(cell + 1);
        origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
        f32 dy = height1 - height0;
        extent = NxVec3(0.0f, dy, mColumnScale);
        length = mColumnScale * mColumnScale + dy * dy;
        break;
    }
    case 1:
        if (mpHeightField->getSample(cell).tessFlag) {
            f32 height0 = mHeightScale * field->getHeight(cell);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns + 1);
            origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
            f32 dy = height1 - height0;
            extent = NxVec3(mRowScale, dy, mColumnScale);
            length = mRowScale * mRowScale + mColumnScale * mColumnScale + dy * dy;
        } else {
            f32 height0 = mHeightScale * field->getHeight(cell + 1);
            f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns);
            origin = NxVec3((f32)row * mRowScale, height0, (f32)(column + 1) * mColumnScale);
            f32 dy = height1 - height0;
            extent = NxVec3(mRowScale, dy, -mColumnScale);
            length = mRowScale * mRowScale + mColumnScale * mColumnScale + dy * dy;
        }
        break;
    case 2: {
        f32 height0 = mHeightScale * field->getHeight(cell);
        f32 height1 = mHeightScale * field->getHeight(cell + field->mNbColumns);
        origin = NxVec3((f32)row * mRowScale, height0, (f32)column * mColumnScale);
        f32 dy = height1 - height0;
        extent = NxVec3(mRowScale, dy, 0.0f);
        length = mRowScale * mRowScale + dy * dy;
        break;
    }
    }
    NxVec3 delta = point - origin;
    f32 t = delta.dot(extent) / length;
    if (t < 0.0f) {
        closest = origin;
    } else if (t > 1.0f) {
        closest = origin + extent;
    } else {
        closest = origin + extent * t;
    }
    return t;
}

// projects a shape-space point onto a triangle's plane; true (and the projection) when it falls inside the
// triangle. The plane is the triangle's height gradient over its first vertex, by the inverse scales
bool HeightFieldShape::projectPointOnTriangle(NxU32 triangleIndex, const NxVec3& point, NxVec3& projection)
{
    NxU32 cell = triangleIndex >> 1;
    const HeightField* field = mpHeightField;
    NxU32 row = cell / field->mNbColumns;
    NxU32 column = cell - row * field->mNbColumns;
    f32 h00 = mHeightScale * field->getHeight(cell);
    f32 h01 = mHeightScale * field->getHeight(cell + 1);
    f32 h10 = mHeightScale * field->getHeight(cell + field->mNbColumns);
    f32 h11 = mHeightScale * field->getHeight(cell + field->mNbColumns + 1);
    NxVec3 origin;
    f32 height0;
    f32 heightZ;
    f32 heightX;
    f32 invZ;
    f32 invX;
    if (field->getSample(cell).tessFlag) {
        if ((triangleIndex & 1) == 0) {
            origin = NxVec3((f32)(row + 1) * mRowScale, h10, (f32)column * mColumnScale);
            height0 = h10;
            heightZ = h11;
            heightX = h00;
            invZ = mInvColumnScale;
            invX = -mInvRowScale;
        } else {
            origin = NxVec3((f32)row * mRowScale, h01, (f32)(column + 1) * mColumnScale);
            height0 = h01;
            heightZ = h00;
            heightX = h11;
            invZ = -mInvColumnScale;
            invX = mInvRowScale;
        }
    } else if ((triangleIndex & 1) == 0) {
        origin = NxVec3((f32)row * mRowScale, h00, (f32)column * mColumnScale);
        height0 = h00;
        heightZ = h01;
        heightX = h10;
        invZ = mInvColumnScale;
        invX = mInvRowScale;
    } else {
        origin = NxVec3((f32)(row + 1) * mRowScale, h11, (f32)(column + 1) * mColumnScale);
        height0 = h11;
        heightZ = h10;
        heightX = h01;
        invZ = -mInvColumnScale;
        invX = -mInvRowScale;
    }
    NxVec3 diff = point - origin;
    f32 gradientZ = invZ * -(heightZ - height0);
    f32 gradientX = invX * -(heightX - height0);
    f32 t = (diff.y + (gradientZ * diff.z + gradientX * diff.x)) / (1.0f + (gradientZ * gradientZ + gradientX * gradientX));
    f32 projZ = diff.z - gradientZ * t;
    f32 v = projZ * invZ;
    if (v > 0.0f) {
        f32 projX = diff.x - gradientX * t;
        f32 u = projX * invX;
        if (u > 0.0f && v + u < 1.0f) {
            f32 projY = diff.y - t;
            projection.z = origin.z + projZ;
            projection.y = origin.y + projY;
            projection.x = origin.x + projX;
            return true;
        }
    }
    return false;
}

// the contact walk over the cells the segment start-end crosses: traceSegment's walk with the contact trace
// each edge test adds the contacts of the edges it crosses into the solid side
void HeightFieldShape::traceSegment(const NxVec3& start, const NxVec3& end, ContactTraceLineCallback* trace)
{
    f32 x = start.x * mInvRowScale;
    f32 z = start.z * mInvColumnScale;
    f32 sy = start.y;
    f32 ex = end.x * mInvRowScale;
    f32 ez = end.z * mInvColumnScale;
    f32 ey = end.y;
    f32 dx = ex - x;
    f32 dz = ez - z;
    f32 dy = ey - sy;
    int row = (int)floorf(x);
    int col = (int)floorf(z);

    f32 invDx = absInline__6NxMathFf(dx) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(dx) : 3.402823466e+38f;
    f32 invDz = absInline__6NxMathFf(dz) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(dz) : 3.402823466e+38f;
    f32 fx, fz;
    f32 d1 = (dx + dz) / gSqrt2;
    fx = x - (f32)row;
    fz = z - (f32)col;
    f32 invD1 = absInline__6NxMathFf(d1) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(d1) : 3.402823466e+38f;
    f32 t1 = absInline__6NxMathFf(dx + dz) > 1.1920929e-7f ? (1.0f - fx - fz) * absInline__6NxMathFf(d1) / (dz + dx) : 3.402823466e+38f;
    f32 d2 = (dz - dx) / gSqrt2;
    f32 invD2 = absInline__6NxMathFf(d2) > 1.1920929e-7f ? 1.0f / absInline__6NxMathFf(d2) : 3.402823466e+38f;
    f32 t2 = absInline__6NxMathFf(dz - dx) > 1.1920929e-7f ? (fx - fz) * absInline__6NxMathFf(d2) / (dz - dx) : 3.402823466e+38f;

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
    f32 y = sy; // the walk's height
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
            fz -= sx * absInline__6NxMathFf(dz);
            t1 -= sx * absInline__6NxMathFf(d1);
            t2 -= sx * absInline__6NxMathFf(d2);
            fx = 0.0f;
            if (dx > 0.0f) {
                row++;
                if (!((HeightFieldShape*)this)->crossRowLine(row, col, trace, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            } else {
                if (!((HeightFieldShape*)this)->crossRowLine(row--, col, trace, dz > 0.0f ? 1.0f - fz : fz, y)) {
                    return;
                }
            }
        } else if (sz <= sx && sz <= s1 && sz <= s2) {
            t += sz;
            if (t > 1.0f) {
                return;
            }
            y = dy * sz + y;
            fx -= sz * absInline__6NxMathFf(dx);
            t1 -= sz * absInline__6NxMathFf(d1);
            t2 -= sz * absInline__6NxMathFf(d2);
            fz = 0.0f;
            if (dz > 0.0f) {
                col++;
                if (!((HeightFieldShape*)this)->crossColumnLine(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            } else {
                if (!((HeightFieldShape*)this)->crossColumnLine(row, col--, trace, dx > 0.0f ? 1.0f - fx : fx, y)) {
                    return;
                }
            }
        } else if (s1 <= s2) {
            t += s1;
            if (t > 1.0f) {
                return;
            }
            y = dy * s1 + y;
            fx -= s1 * absInline__6NxMathFf(dx);
            fz -= s1 * absInline__6NxMathFf(dz);
            t2 -= s1 * absInline__6NxMathFf(d2);
            t1 = 0.0f;
            if (!((HeightFieldShape*)this)->crossDiagonal1(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, dz > 0.0f ? 1.0f - fz : fz, y)) {
                return;
            }
        } else {
            t += s2;
            if (t > 1.0f) {
                return;
            }
            y = dy * s2 + y;
            fx -= s2 * absInline__6NxMathFf(dx);
            fz -= s2 * absInline__6NxMathFf(dz);
            t1 -= s2 * absInline__6NxMathFf(d1);
            t2 = 0.0f;
            if (!((HeightFieldShape*)this)->crossDiagonal2(row, col, trace, dx > 0.0f ? 1.0f - fx : fx, dz > 0.0f ? 1.0f - fz : fz, y)) {
                return;
            }
        }
        fx = fx > 0.0f ? fx : 1.0f;
        fz = fz > 0.0f ? fz : 1.0f;
        t1 = t1 > 0.0f ? t1 : 0.70710677f;
        t2 = t2 > 0.0f ? t2 : 0.70710677f;
    }
}

// -v (NxVec3 unary operator-)
// The common end of the four contact edge tests: below the surface
// (above it for a field of positive thickness) a boundary or convex edge gives a contact against the trace's shape: the
// normal across the edge and the walk's direction, turned up, clipped at the edge and normalised (none when it points
// down or vanishes), the depth along it; both turned over for a positive thickness, then in world space.
inline bool HeightFieldShape::contactEdge(const HeightField* field, ContactTraceLineCallback* trace, NxU32 edge, int row, int col,
                                          f32 a, f32 y, f32 b, f32 height) const
{
    f32 dist = y - height;
    if ((field->getVerticalExtent() <= 0.0f && dist < 0.0f) || (field->getVerticalExtent() > 0.0f && dist > 0.0f)) {
        if (isBoundaryOrConvexEdge(edge)) {
            NxU32 triangle = ((HeightFieldShape*)this)->getEdgeSolidTriangle(edge);
            u16 material = triangleMaterial(*field, triangle);
            NxVec3 edgeVector = ((HeightFieldShape*)this)->getEdgeVector(edge);
            const NxVec3& d = trace->mDirection;
            NxVec3 normal;
            nxCrossInto(normal, edgeVector, d);
            if (normal.y < 0.0f) {
                normal = nxVecNeg(normal);
            }
            clipDirectionAtEdge(normal, edge);
            if (yOf(normal) < 0.0f) {
                return true;
            }
            f32 lengthSquared = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
            if (lengthSquared > 0.0f) {
                f32 inverse = 1.0f / PxFastSqrt(lengthSquared);
                normal.x *= inverse;
                normal.y *= inverse;
                normal.z *= inverse;
            } else {
                return true;
            }
            f32 depth = dist * normal.y;
            if (field->getVerticalExtent() > 0.0f) {
                normal = nxVecNeg(normal);
                depth = -depth;
            }
            NxVec3 point(crossCoordinateP(row, a, mRowScale), height, crossCoordinateN(col, b, mColumnScale));
            trace->mCache->addContact(trace->mShape, (Shape*)this, depth,
                                      mAbsPose * point, nxMatTimes(mAbsPose.rotation, normal), trace->mShape->getMaterial(),
                                      material | materialIndexHighBits(), 0xFFFFFFFF, triangle);
        }
    }
    return true;
}

// the contact edge test of a diagonal of a cell whose zeroth vertex is shared (crossDiagonal2's cell).
bool HeightFieldShape::crossDiagonal2(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 b, f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (!mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns + 1).height;
    f32 height = surfaceHeight(h0, h1, a);
    return contactEdge(field, trace, vertex * 3 + 1, row, col, a, y, b, height);
}

// the contact edge test of the other diagonal (crossDiagonal1's cell)
bool HeightFieldShape::crossDiagonal1(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 b, f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = mpHeightField;
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    if (mpHeightField->getSample(vertex).tessFlag) {
        return true;
    }
    f32 h0 = field->getSample(vertex + 1).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    f32 height = surfaceHeight(h0, h1, a);
    return contactEdge(field, trace, vertex * 3 + 1, row, col, a, y, b, height);
}

// the contact edge test of a column line (crossColumnLine's edge)
bool HeightFieldShape::crossColumnLine(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shapeField(this);
    if (row > field->mNbRows - 2) {
        return true;
    }
    if (col > field->mNbColumns - 1) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + field->mNbColumns).height;
    f32 height = surfaceHeight(h0, h1, a);
    return contactEdge(field, trace, vertex * 3 + 2, row, col, a, y, 0.0f, height);
}

// the contact edge test of a row line (crossRowLine's edge); the field as crossColumnLine
bool HeightFieldShape::crossRowLine(int row, int col, ContactTraceLineCallback* trace, f32 a, f32 y)
{
    if (row < 0) {
        return true;
    }
    if (col < 0) {
        return true;
    }
    const HeightField* field = shapeField(this);
    if (row > field->mNbRows - 1) {
        return true;
    }
    if (col > field->mNbColumns - 2) {
        return true;
    }
    u32 vertex = col + row * field->mNbColumns;
    f32 h0 = field->getSample(vertex).height;
    f32 h1 = field->getSample(vertex + 1).height;
    f32 height = surfaceHeight(h0, h1, a);
    return contactEdge(field, trace, vertex * 3, row, col, 0.0f, y, a, height);
}

// Whether a shape-space point (x, z) is over the field's cells, as a value built in statements (the queries below)
inline bool HeightFieldShape::isOnField(f32 x, f32 z) const
{
    x *= mInvRowScale;
    z *= mInvColumnScale;
    f32 fx = x;
    f32 fz = z;
    bool inside = !(fx < 0.0f) && !(fz < 0.0f);
    inside = inside && fx < (f32)(mpHeightField->getRowCount() - 1);
    inside = inside && fz < (f32)(mpHeightField->getColumnCount() - 1);
    return inside;
}

// the smooth normal under a shape-space point (x, z); zero off the field
NxVec3 HeightFieldShape::getSmoothNormalAtShapePoint(f32 x, f32 z)
{
    return isOverField(x, z) ? ((HeightFieldShape*)this)->getSmoothNormal(x, z) : NxVec3(0.0f, 0.0f, 0.0f);
}

// A sample-space slope in shape space
inline NxVec3 HeightFieldShape::slopeToShape(const NxVec3& n) const
{
    return NxVec3(n.x * mInvRowScale, n.y * mInvHeightScale, n.z * mInvColumnScale);
}

// HeightField::getNormal: the slope of the triangle under a sample-space point (x, z), turned down for a
// field of positive thickness
static inline NxVec3 fieldNormalAt(const HeightField* field, f32 fx, f32 fz)
{
    fx = fx >= 0.0f ? fx : 0.0f;
    fz = fz >= 0.0f ? fz : 0.0f;
    NxU32 row = (NxU32)fx;
    f32 u = fx - (f32)row;
    if (row > field->mNbRows - 2) {
        row = field->mNbRows - 2;
        u = 1.0f;
    }
    NxU32 column = (NxU32)fz;
    f32 v = fz - (f32)column;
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
    return field->mVerticalExtent <= 0.0f ? normal : nxVecNeg(normal);
}

// The normal of the triangle under a shape-space point (x, z) over the field (getNormalAtShapePoint's body)
inline NxVec3 HeightFieldShape::getTriangleNormalAt(f32 x, f32 z) const
{
    const HeightField* field = mpHeightField;
    f32 fx = x * mInvRowScale;
    f32 fz = z * mInvColumnScale;
    return slopeToShape(fieldNormalAt(field, fx, fz));
}

// the normal of the triangle under a shape-space point (x, z), in shape space (not normalised; downwards for
// a field of positive thickness); zero off the field
NxVec3 HeightFieldShape::getNormalAtShapePoint(f32 x, f32 z)
{
    return isOnField(x, z) ? getTriangleNormalAt(x, z) : NxVec3(0.0f, 0.0f, 0.0f);
}

// the material under a shape-space point (x, z); 0xFFFF off the field or over a hole
int HeightFieldShape::getMaterialAtShapePoint(f32 x, f32 z)
{
    if (isOverField(x, z)) {
        NxU32 triangle = ((HeightFieldShape*)this)->getSolidTriangleAt(x, z);
        if (triangle != 0xFFFFFFFF) {
            const HeightField* field = mpHeightField;
            if ((triangle & 1) == 0) {
                return field->getSample(triangle >> 1).materialIndex0;
            }
            return field->getSample(triangle >> 1).materialIndex1;
        }
    }
    return 0xFFFF;
}

// getHeightAtShapePoint's part on the field
static inline f32 heightOnField(const HeightFieldShape* self, f32 x, f32 z)
{
    const HeightField* field = self->mpHeightField;
    f32 fx = x * self->mInvRowScale;
    f32 fz = z * self->mInvColumnScale;
    fx = fx >= 0.0f ? fx : 0.0f;
    fz = fz >= 0.0f ? fz : 0.0f;
    NxU32 row = (NxU32)fx;
    f32 u = fx - (f32)row;
    if (row > field->mNbRows - 2) {
        row = field->mNbRows - 2;
        u = 1.0f;
    }
    NxU32 column = (NxU32)fz;
    f32 v = fz - (f32)column;
    if (column > field->mNbColumns - 2) {
        column = field->mNbColumns - 2;
        v = 1.0f;
    }
    NxU32 cell = column + row * field->mNbColumns;
    f32 height;
    if (field->getSample(cell).tessFlag) {
        if (v > u) {
            f32 h00 = field->getSample(cell).height;
            f32 h01 = field->getSample(cell + 1).height;
            f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
            height = h00 + v * (h01 - h00) + u * (h11 - h01);
        } else {
            f32 h00 = field->getSample(cell).height;
            f32 h10 = field->getSample(cell + field->mNbColumns).height;
            f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
            height = h00 + u * (h10 - h00) + v * (h11 - h10);
        }
    } else if (u + v < 1.0f) {
        f32 h00 = field->getSample(cell).height;
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + field->mNbColumns).height;
        height = h00 + v * (h01 - h00) + u * (h10 - h00);
    } else {
        f32 h01 = field->getSample(cell + 1).height;
        f32 h10 = field->getSample(cell + field->mNbColumns).height;
        f32 h11 = field->getSample(cell + field->mNbColumns + 1).height;
        height = h11 + (1.0f - v) * (h10 - h11) + (1.0f - u) * (h01 - h11);
    }
    return self->mHeightScale * height;
}

// the field's height under a shape-space point (x, z), in shape space; 0 off the field
f32 HeightFieldShape::getHeightAtShapePoint(f32 x, f32 z)
{
    return isOnField(x, z) ? heightOnField(this, x, z) : 0.0f;
}

// whether a shape-space point (x, z) is over the field's cells
int HeightFieldShape::isShapePointOnHeightField(f32 x, f32 z)
{
    return isOverField(x, z);
}

u16 HeightFieldShape::getHoleMaterial() const
{
    return mHoleMaterial;
}

u16 HeightFieldShape::getMaterialIndexHighBits() const
{
    return mMaterialIndexHighBits;
}

f32 HeightFieldShape::getColumnScale() const
{
    return mColumnScale;
}

f32 HeightFieldShape::getRowScale() const
{
    return mRowScale;
}

f32 HeightFieldShape::getHeightScale() const
{
    return mHeightScale;
}

// the mesh flags
int HeightFieldShape::getShapeMeshFlags()
{
    return getMeshFlags();
}

void HeightFieldShape::asShape()
{
}

Shape* HeightFieldShape::getShape()
{
    return this;
}

void HeightFieldShape::getConstShape()
{
}

// ICE's 4x4 product (IceMatrix4x4.h's inline, out of line here: the OPC_LSSCollider colliders call it)
IceMaths::Matrix4x4 IceMaths::Matrix4x4::operator*(const Matrix4x4& mat) const
{
    return Matrix4x4(m[0][0] * mat.m[0][0] + m[0][1] * mat.m[1][0] + m[0][2] * mat.m[2][0] + m[0][3] * mat.m[3][0],

                     m[0][0] * mat.m[0][1] + m[0][1] * mat.m[1][1] + m[0][2] * mat.m[2][1] + m[0][3] * mat.m[3][1],

                     m[0][0] * mat.m[0][2] + m[0][1] * mat.m[1][2] + m[0][2] * mat.m[2][2] + m[0][3] * mat.m[3][2],

                     m[0][0] * mat.m[0][3] + m[0][1] * mat.m[1][3] + m[0][2] * mat.m[2][3] + m[0][3] * mat.m[3][3],

                     m[1][0] * mat.m[0][0] + m[1][1] * mat.m[1][0] + m[1][2] * mat.m[2][0] + m[1][3] * mat.m[3][0],

                     m[1][0] * mat.m[0][1] + m[1][1] * mat.m[1][1] + m[1][2] * mat.m[2][1] + m[1][3] * mat.m[3][1],

                     m[1][0] * mat.m[0][2] + m[1][1] * mat.m[1][2] + m[1][2] * mat.m[2][2] + m[1][3] * mat.m[3][2],

                     m[1][0] * mat.m[0][3] + m[1][1] * mat.m[1][3] + m[1][2] * mat.m[2][3] + m[1][3] * mat.m[3][3],

                     m[2][0] * mat.m[0][0] + m[2][1] * mat.m[1][0] + m[2][2] * mat.m[2][0] + m[2][3] * mat.m[3][0],

                     m[2][0] * mat.m[0][1] + m[2][1] * mat.m[1][1] + m[2][2] * mat.m[2][1] + m[2][3] * mat.m[3][1],

                     m[2][0] * mat.m[0][2] + m[2][1] * mat.m[1][2] + m[2][2] * mat.m[2][2] + m[2][3] * mat.m[3][2],

                     m[2][0] * mat.m[0][3] + m[2][1] * mat.m[1][3] + m[2][2] * mat.m[2][3] + m[2][3] * mat.m[3][3],

                     m[3][0] * mat.m[0][0] + m[3][1] * mat.m[1][0] + m[3][2] * mat.m[2][0] + m[3][3] * mat.m[3][0],

                     m[3][0] * mat.m[0][1] + m[3][1] * mat.m[1][1] + m[3][2] * mat.m[2][1] + m[3][3] * mat.m[3][1],

                     m[3][0] * mat.m[0][2] + m[3][1] * mat.m[1][2] + m[3][2] * mat.m[2][2] + m[3][3] * mat.m[3][2],

                     m[3][0] * mat.m[0][3] + m[3][1] * mat.m[1][3] + m[3][2] * mat.m[2][3] + m[3][3] * mat.m[3][3]);
}

// a 4x4 and a 3x3 nothing reads; their constructors are empty, and the static initialiser
// registers their destructors for the exit
static IceMaths::Matrix4x4 sMatrix4x4;
static IceMaths::Matrix3x3 sMatrix3x3;

// The vtables, written out: the classes are not declared with their virtual functions (or their tables are stored
// by hand), so the compiler does not emit them.
extern "C" void shapeIsPageInstanceMapped();
extern "C" void shapeUnmapPageInstance();
extern "C" void shapeMapPageInstance();
extern "C" void getAbsPose__5ShapeCFv();
extern "C" void isTrigger__5ShapeCFv();
extern "C" void shapeGetGroup();
extern "C" void getCollisionGroup__5ShapeCFv();
extern "C" void getFlag__5ShapeCF11NxShapeFlag();
extern "C" void shapeGetID();
extern "C" void shapeGetNpShape();
extern "C" void getWorldBounds__5ShapeCFR9NxBounds3();
extern "C" void shapeSetGroup();
extern "C" void shapeMoveToCompound();
extern "C" void shapeGetNbShapes();
extern "C" void shapeGetNvShapesConst();
extern "C" void shapeGetNvShapes();
extern "C" void shapeSetScale();
extern "C" void shapeGetScale();
extern "C" void shapeOverlapAABBTrianglesAsync();
extern "C" void shapeGetTriangleMesh();
extern "C" void shapeSetTriangleMesh();
extern "C" void shapeGetNvTriangleMesh();
extern "C" void shapeGetNvTriangleMeshConst();
extern "C" void shapeGetConvexMesh();
extern "C" void shapeSetConvexMesh();
extern "C" void shapeGetNvConvexMesh();
extern "C" void shapeGetNvConvexMeshConst();
extern "C" void shapeGetContact();
extern "C" void shapeGetWheelAxleSpeed();
extern "C" void shapeSetWheelAxleSpeed();
extern "C" void shapeGetWheelLngImpulse();
extern "C" void shapeSetWheelLngImpulse();
extern "C" void shapeGetWheelLateralTireForceFunction();
extern "C" void shapeSetWheelLateralTireForceFunction();
extern "C" void shapeGetWheelLongitudalTireForceFunction();
extern "C" void shapeSetWheelLongitudalTireForceFunction();
extern "C" void shapeGetWheelSuspension();
extern "C" void shapeSetWheelSuspension();
extern "C" void shapeGetWheelSteerAngle();
extern "C" void shapeSetWheelSteerAngle();
extern "C" void shapeGetWheelBrakeTorque();
extern "C" void shapeSetWheelBrakeTorque();
extern "C" void shapeGetWheelMotorTorque();
extern "C" void shapeSetWheelMotorTorque();
extern "C" void shapeGetWheelFlags();
extern "C" void shapeSetWheelFlags();
extern "C" void shapeGetWheelInverseMass();
extern "C" void shapeSetWheelInverseMass();
extern "C" void shapeGetWheelSuspensionTravel();
extern "C" void shapeSetWheelSuspensionTravel();
extern "C" void shapeGetWheelRadius();
extern "C" void shapeSetWheelRadius();
extern "C" void shapeSetPlaneEquation();
extern "C" void shapeGetPlaneEquation();
extern "C" void shapeGetWorldCapsule();
extern "C" void shapeSetCapsuleFlags();
extern "C" void shapeGetCapsuleFlags();
extern "C" void shapeGetHeight();
extern "C" void shapeGetRadius();
extern "C" void shapeSetHeight();
extern "C" void shapeSetRadius();
extern "C" void shapeGetNxActor();
extern "C" void shapeGetBoxDimensions();
extern "C" void shapeSetDimensions();
extern "C" void shapeRelease();
extern "C" void shapeGetShape2ActorP();
extern "C" void shapeGetShape2ActorQ();
extern "C" void shapeSetShape2ActorP();
extern "C" void shapeSetShape2ActorQ();
extern "C" void shapeSetShape2ActorPQ();
extern "C" void poseChangeNotify__5ShapeFb();
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b();
extern "C" void getActorPublicFlags__5ShapeCFv();
extern "C" void getCCDSkeleton__5ShapeCFv();
extern "C" void getColumnScale__16HeightFieldShapeCFv();
extern "C" void getFlags__5ShapeCFv();
extern "C" void getGroupsMask__5ShapeCFv();
extern "C" void getHeightAtShapePoint__16HeightFieldShapeFff();
extern "C" void getHeightField__16HeightFieldShapeFv();
extern "C" void getHeightScale__16HeightFieldShapeCFv();
extern "C" void getHoleMaterial__16HeightFieldShapeCFv();
extern "C" void getMaterialAtShapePoint__16HeightFieldShapeFff();
extern "C" void getMaterialIndexHighBits__16HeightFieldShapeCFv();
extern "C" void getMaterial__5ShapeCFv();
extern "C" void getMeshFlags__16HeightFieldShapeCFv();
extern "C" void getNormalAtShapePoint__16HeightFieldShapeFff();
extern "C" void getNvBody__5ShapeCFv();
extern "C" void getNxShape__5ShapeFv();
extern "C" void getNxShapes__5ShapeFv();
extern "C" void getPreviousAbsPose__5ShapeCFv();
extern "C" void getRowScale__16HeightFieldShapeCFv();
extern "C" void getSkinWidth__5ShapeCFv();
extern "C" void getSmoothNormalAtShapePoint__16HeightFieldShapeFff();
extern "C" void getTriangle__16HeightFieldShapeFP6NxVec3P6NxVec3PUlUli();
extern "C" void getType__5ShapeCFv();
extern "C" void isShapePointOnHeightField__16HeightFieldShapeFff();
extern "C" void setActorGroup__5ShapeFUs();
extern "C" void setActorPublicFlags__5ShapeFUi();
extern "C" void setCCDSkeleton__5ShapeFP13NvCCDSkeleton();
extern "C" void setColumnScale__16HeightFieldShapeFf();
extern "C" void setFlags__5ShapeFUi();
extern "C" void setGroupsMask__5ShapeFRC12NxGroupsMask();
extern "C" void setHeightField__16HeightFieldShapeFP13NvHeightField();
extern "C" void setHeightScale__16HeightFieldShapeFf();
extern "C" void setHoleMaterial__16HeightFieldShapeFUs();
extern "C" void setMaterialIndexHighBits__16HeightFieldShapeFUs();
extern "C" void setMaterial__5ShapeFUs();
extern "C" void setMeshFlags__16HeightFieldShapeFUi();
extern "C" void setRowScale__16HeightFieldShapeFf();
extern "C" void setSkinWidth__5ShapeFf();
extern "C" void visualize__16HeightFieldShapeFv();
extern "C" void getShape__16HeightFieldShapeFv();
extern "C" void getConstShape__16HeightFieldShapeFv();
extern "C" void asShape__16HeightFieldShapeFv();
extern "C" void getShapeMeshFlags__16HeightFieldShapeFv();
extern "C" void raycast__16HeightFieldShapeFP5NxRayfUlPvi();
extern "C" void checkOverlapSphere__16HeightFieldShapeCFPC8NxSphere();
extern "C" void checkOverlapOBB__16HeightFieldShapeFP5NxBox();
extern "C" void checkOverlapAABB__16HeightFieldShapeFPC9NxBounds3();
extern "C" void checkOverlapCapsule__16HeightFieldShapeCFPC9NxCapsule();
extern "C" void overlapAABBTriangles__16HeightFieldShapeCF9NxBounds3UlRUlRPCUl();
extern "C" void getNvHeightField__16HeightFieldShapeFv();
extern "C" void getConstNvHeightField__16HeightFieldShapeFv();

extern "C" const void* __vt__16HeightFieldShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__16HeightFieldShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3,
    (void*)raycast__16HeightFieldShapeFP5NxRayfUlPvi, (void*)checkOverlapSphere__16HeightFieldShapeCFPC8NxSphere,
    (void*)checkOverlapOBB__16HeightFieldShapeFP5NxBox, (void*)checkOverlapAABB__16HeightFieldShapeFPC9NxBounds3,
    (void*)checkOverlapCapsule__16HeightFieldShapeCFPC9NxCapsule, (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton,
    (void*)getCCDSkeleton__5ShapeCFv, (void*)shapeSetDimensions, (void*)shapeGetBoxDimensions, (void*)shapeSetRadius, (void*)shapeSetHeight,
    (void*)shapeGetRadius, (void*)shapeGetHeight, (void*)shapeGetCapsuleFlags, (void*)shapeSetCapsuleFlags, (void*)shapeGetWorldCapsule,
    (void*)shapeGetPlaneEquation, (void*)shapeSetPlaneEquation, (void*)shapeSetWheelRadius, (void*)shapeGetWheelRadius, (void*)shapeSetWheelSuspensionTravel,
    (void*)shapeGetWheelSuspensionTravel, (void*)shapeSetWheelInverseMass, (void*)shapeGetWheelInverseMass, (void*)shapeSetWheelFlags, (void*)shapeGetWheelFlags,
    (void*)shapeSetWheelMotorTorque, (void*)shapeGetWheelMotorTorque, (void*)shapeSetWheelBrakeTorque, (void*)shapeGetWheelBrakeTorque, (void*)shapeSetWheelSteerAngle,
    (void*)shapeGetWheelSteerAngle, (void*)shapeSetWheelSuspension, (void*)shapeGetWheelSuspension, (void*)shapeSetWheelLongitudalTireForceFunction, (void*)shapeGetWheelLongitudalTireForceFunction,
    (void*)shapeSetWheelLateralTireForceFunction, (void*)shapeGetWheelLateralTireForceFunction, (void*)shapeSetWheelLngImpulse, (void*)shapeGetWheelLngImpulse, (void*)shapeSetWheelAxleSpeed,
    (void*)shapeGetWheelAxleSpeed, (void*)shapeGetContact, (void*)shapeGetNvConvexMesh, (void*)shapeGetNvConvexMeshConst, (void*)shapeSetConvexMesh,
    (void*)shapeGetConvexMesh, (void*)shapeGetNvTriangleMesh, (void*)shapeGetNvTriangleMeshConst, (void*)shapeSetTriangleMesh, (void*)shapeGetTriangleMesh,
    (void*)shapeMapPageInstance, (void*)shapeUnmapPageInstance, (void*)shapeIsPageInstanceMapped, (void*)getMeshFlags__16HeightFieldShapeCFv,
    (void*)setMeshFlags__16HeightFieldShapeFUi, (void*)getTriangle__16HeightFieldShapeFP6NxVec3P6NxVec3PUlUli,
    (void*)overlapAABBTriangles__16HeightFieldShapeCF9NxBounds3UlRUlRPCUl, (void*)shapeOverlapAABBTrianglesAsync, (void*)shapeGetScale,
    (void*)shapeSetScale, (void*)getNvHeightField__16HeightFieldShapeFv, (void*)getConstNvHeightField__16HeightFieldShapeFv,
    (void*)setHeightField__16HeightFieldShapeFP13NvHeightField, (void*)getHeightField__16HeightFieldShapeFv,
    (void*)getHeightScale__16HeightFieldShapeCFv, (void*)setHeightScale__16HeightFieldShapeFf,
    (void*)getRowScale__16HeightFieldShapeCFv, (void*)setRowScale__16HeightFieldShapeFf,
    (void*)getColumnScale__16HeightFieldShapeCFv, (void*)setColumnScale__16HeightFieldShapeFf,
    (void*)getMaterialIndexHighBits__16HeightFieldShapeCFv, (void*)setMaterialIndexHighBits__16HeightFieldShapeFUs,
    (void*)getHoleMaterial__16HeightFieldShapeCFv, (void*)setHoleMaterial__16HeightFieldShapeFUs,
    (void*)isShapePointOnHeightField__16HeightFieldShapeFff, (void*)getHeightAtShapePoint__16HeightFieldShapeFff,
    (void*)getMaterialAtShapePoint__16HeightFieldShapeFff, (void*)getNormalAtShapePoint__16HeightFieldShapeFff,
    (void*)getSmoothNormalAtShapePoint__16HeightFieldShapeFff, (void*)shapeGetNvShapesConst, (void*)shapeGetNvShapes,
    (void*)shapeGetNbShapes, (void*)shapeMoveToCompound, (void*)__dt__16HeightFieldShapeFv, (void*)visualize__16HeightFieldShapeFv,
    (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b, (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv,
    (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv, (void*)getAbsPose__5ShapeCFv,
    (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__16HeightFieldShapeCFR9NxBounds3, (void*)computeWorldBounds__16HeightFieldShapeCFR9NxBounds3, (void*)computeLocalSphere__16HeightFieldShapeCFR8NxSphere,
    (void*)getShape__16HeightFieldShapeFv, (void*)getConstShape__16HeightFieldShapeFv, (void*)asShape__16HeightFieldShapeFv,
    (void*)getShapeMeshFlags__16HeightFieldShapeFv,
};
