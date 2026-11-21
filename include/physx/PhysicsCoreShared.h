#ifndef PHYSX_PHYSICSCORESHARED_H
#define PHYSX_PHYSICSCORESHARED_H

#include "physx/Articulation.h"
#include "physx/NxBounds3.h"
#include "physx/NxSphere.h"
#include "physx/AxisConstraint.h"
#include "physx/NxMatInline.h"
#include "physx/Joint.h"
#include "physx/NxArray.h"
#include "physx/NxQuickSort.h"
#include "physx/NxUserAllocator.h"
#include "physx/IceMaths.h"
#include "physx/NxMath.h" // MSL's fabs pair through MSLFabs.h
#include "physx/PhysicsSDK.h"
#include "physx/Body.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/px_types.h"
#include "game/msl_math_calls.h"
#include "physx/HeightFieldShape.h"
#include "physx/HeightField.h"
#include "physx/NxCapsule.h"
#include "physx/NxSegment.h"
#include "physx/NxBox.h"
#include "physx/NxToIce.h"
#include "physx/SphereShape.h"
#include "physx/CollisionMap.h"
#include "physx/NxRay.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxRaycastHit.h"
#include "physx/D6Joint.h"
#include "physx/BoxShape.h"
#include "physx/IceCore.h"
#include "physx/NvShapeDesc.h"
#include "physx/OpcodePruner.h"
#include "physx/ContactStream.h"
#include "physx/CylindricalJoint.h"
#include "physx/PlaneShape.h"
#include "physx/CapsuleShape.h"
#include "physx/TriggerPairs.h"
#include "physx/NPhaseCore.h"
#include "physx/NxVecSteps.h"

static inline void negate(NxVec3& result, const NxVec3& v)
{
    result.x = -v.x;
    result.y = -v.y;
    result.z = -v.z;
}

// The same growth with the element copy and destruction as range helpers (begin / end read once each)
template <class T>
static inline void copy(T* to, T* first, T* last)
{
    while (first != last) {
        *to++ = *first++;
    }
}

static inline void setZero(NxVec3& v)
{
    v.x = v.y = v.z = 0.0f;
}

static inline void subtract(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    result.z = a.z - b.z;
}

// Out of line in this unit, later: copy constructions of a vector and a quaternion
extern "C" NxVec3* __ct__6NxVec3FRC6NxVec3(NxVec3* to, const NxVec3* from);
extern "C" NxQuat* __ct__6NxQuatFRC6NxQuat(NxQuat* to, const NxQuat* from);

extern "C" void* __dt__7NxMat34Fv(void* m, int flag); // NxMat34's destructor

// The SDK inlines' out of line copies (Articulation.cpp), called by name
extern "C" f32 sqrt__6NxMathFf(f32 a);
extern "C" f32 acos__6NxMathFf(f32 f);
extern "C" f32 SquareMagnitude__Q28IceMaths5PointCFv(const IceMaths::Point* p);
extern "C" void conjugate__6NxQuatFv(NxQuat* q);

#define IR(x) ((udword&)(x)) // a float's bits (ICE)

// The SDK's NxBounds3::boundsOfOBB
inline void NxBounds3::boundsOfOBB(const NxMat33& orientation, const NxVec3& translation, const NxVec3& halfDims)
{
    f32 dimx = halfDims[0];
    f32 dimy = halfDims[1];
    f32 dimz = halfDims[2];
    f32 x = fabsf(dimx * orientation.m[0][0]) + fabsf(dimy * orientation.m[0][1]) + fabsf(dimz * orientation.m[0][2]);
    f32 y = fabsf(dimx * orientation.m[1][0]) + fabsf(dimy * orientation.m[1][1]) + fabsf(dimz * orientation.m[1][2]);
    f32 z = fabsf(dimx * orientation.m[2][0]) + fabsf(dimy * orientation.m[2][1]) + fabsf(dimz * orientation.m[2][2]);
    set(-x + translation[0], -y + translation[1], -z + translation[2], x + translation[0], y + translation[1],
        z + translation[2]);
}

// difference with its components computed z, y, x and declared x, y, z
static inline void differenceZyxDeclXyz(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z - b.z;
    y = a.y - b.y;
    x = a.x - b.x;
    assign(result, x, y, z);
}

static inline void copy(NxQuat& to, const NxQuat& from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
    to.w = from.w;
}

// The core capsule shape's own words
struct CapsuleShapeCore : public Shape {
  f32 mRadius;
  f32 mHalfHeight;
  u32 mFlags;
};

// The compound shape as this code reads it: its children (CompoundShape.h's declarations clash with Shape.h's,
// so this unit does not include it)
struct CompoundShapeCore : public Shape {
  NxArray<Shape*> mChildren;
  NxArray<NxShapeInterface*> mShapes; // the children's shape interfaces, in step with mChildren
};
extern "C" bool needContacts__13NPhaseContextFRC5ShapeRC5Shape(void* d, Shape* a, Shape* b);
extern "C" void shapePairCollide(CollisionMap* object, Shape* a, Shape* b, void* c, void* d);
extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBox(const NxSphere* sphere, const NxBox* box);                                        // sphere against box
extern "C" f32 segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(const NxSegment* segment, const NxVec3* center, const NxVec3* extents, const NxMat33* rotation, f32* s, NxVec3* boxPoint); // segment-box squared distance

// A shape whose world bounds are marked stale recomputes them
static inline void updateWorldBounds(Shape* shape)
{
    if (shape->mUpdateFlags & 8) {
        shape->mUpdateFlags &= ~8;
        shape->computeWorldBounds((NxBounds3*)&shape->mBoundsMin);
    }
}
bool intersectCapsuleCapsule(const NxCapsule& a, const NxCapsule& b); // ContactBoxHeightField2.cpp

static inline void capColumn(const NxMat33& m, int col, NxVec3& v)
{
    v.x = m.m[0][col];
    v.y = m.m[1][col];
    v.z = m.m[2][col];
}

static inline void capScaleIn(NxVec3& v, f32 s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

static inline void capAddIn(NxVec3& v, const NxVec3& a)
{
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}

// nxVecNeg with the components computed z, y, x
static inline NxVec3 capNegZyx(const NxVec3& v)
{
    f32 z = -v.z;
    f32 y = -v.y;
    f32 x = -v.x;
    return NxVec3(x, y, z);
}

// The capsule's world segment: the pose's y axis scaled by the half height, either side of the pose's origin.
static inline void capsuleWorldSegment(CapsuleShapeCore* shape, NxSegment* segment)
{
    capColumn(shape->mAbsPose.rotation, 1, segment->end);
    capScaleIn(segment->end, shape->mHalfHeight);
    segment->start = nxVecNeg(segment->end);
    capAddIn(segment->start, shape->mAbsPose.translation);
    capAddIn(segment->end, shape->mAbsPose.translation);
}
extern "C" bool triggerCapsuleCapsule(CapsuleShapeCore* a, CapsuleShapeCore* b); // ContactBoxHeightField2.cpp
extern "C" void __as__6NxVec3FRC6NxVec3(NxVec3* to, const NxVec3* from);
extern "C" void __ct__6NxVec3Fv(NxVec3* v);
extern "C" void contactCapsuleCapsule(CapsuleShapeCore* a, CapsuleShapeCore* b, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp

extern "C" bool triggerCapsuleHeightField(CapsuleShapeCore* capsule, HeightFieldShape* field); // ContactBoxHeightField2.cpp
extern "C" NxVec3* __ct__6NxVec3Ffff(NxVec3* v, f32 x, f32 y, f32 z);                    // NxVec3's three-float constructor
extern "C" void* __dt__7NxMat34Fv(void*, int);                                      // NxMat34's destructor
extern "C" f32 PxSegmentPointDistanceSq(const NxSegment* segment, const NxVec3* point, f32* t);
extern "C" void contactCapsuleHeightField(CapsuleShapeCore* capsule, HeightFieldShape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" void contactSphereHeightField(SphereShape* sphere, HeightFieldShape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" void contactPlaneCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" void contactSphereCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" void contactBoxCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" void contactCapsuleCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" void contactHeightFieldCompound(Shape* shape, CompoundShapeCore* a, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" void contactCompoundCompound(Shape* shapeA, Shape* shapeB, void* c, void* d); // ContactBoxHeightField2.cpp
extern "C" bool triggerCapsuleCompound(CapsuleShapeCore* capsule, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" int triggerPlaneCompound(void* a, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" int triggerMeshCompound(void* a, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" int triggerHeightFieldCompound(void* a, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" bool triggerSphereCompound(SphereShape* sphereShape, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" void __ct__6NxQuatFv(NxQuat*);
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(Body* body, const NxVec3* position, const NxQuat* orientation); // the body's pose
void face(int i0, int i1, int i2, NxVec3& pnt, const NxVec3& dir, const NxVec3& extents, const NxVec3& pmE, f32* lineParam, f32& sqrDistance); // ContactBoxHeightField2.cpp

// The SDK's operator- and unary minus (three-float constructors), as values
// nxVecNeg with the components computed z, y, x
static inline NxVec3 segNegateZyxDeclXyz(const NxVec3& v)
{
    f32 x, y, z;
    z = -v.z;
    y = -v.y;
    x = -v.x;
    return NxVec3(x, y, z);
}
extern "C" void vertex2World__8BoxShapeCFiiiR6NxVec3(const BoxShape* self, int sx, int sy, int sz, NxVec3* out); // Articulation.cpp

extern f32 gPhysicsParameterValues[]; // the SDK's parameters (PhysicsSDK.cpp); [0] the penalty force

extern "C" bool triggerPlaneSphere(const PlaneShape* plane, const SphereShape* sphere); // ContactBoxHeightField2.cpp
extern "C" bool triggerPlaneCapsule(PlaneShape* plane, CapsuleShapeCore* capsule); // ContactBoxHeightField2.cpp
extern "C" bool triggerPlaneBox(PlaneShape* plane, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" void contactPlaneBox(PlaneShape* plane, Shape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" void contactPlaneCapsule(PlaneShape* plane, Shape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
bool intersectSphereCapsule(const NxSphere& sphere, const NxCapsule& capsule); // ContactBoxHeightField2.cpp
extern "C" bool triggerSphereSphere(SphereShape* a, SphereShape* b); // ContactBoxHeightField2.cpp
extern "C" void contactPlaneSphere(PlaneShape* plane, SphereShape* sphere, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" bool triggerSphereBox(SphereShape* sphere, BoxShape* box); // ContactBoxHeightField2.cpp
extern "C" void contactSphereBox(SphereShape* sphere, BoxShape* box, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp

// the capsule's world segment (its pose's second column, half the height long, both ways from the centre)
static inline void capsuleWorldSegment(const CapsuleShape* capsule, NxSegment& segment)
{
    segment.end.x = capsule->mAbsPose.rotation.m[0][1];
    segment.end.y = capsule->mAbsPose.rotation.m[1][1];
    segment.end.z = capsule->mAbsPose.rotation.m[2][1];
    f32 h = capsule->mHalfHeight;
    segment.end.x *= h;
    segment.end.y *= h;
    segment.end.z *= h;
    segment.start = nxVecNeg(segment.end);
    addTo(segment.start, capsule->mAbsPose.translation);
    addTo(segment.end, capsule->mAbsPose.translation);
}
extern "C" bool triggerSphereCapsule(SphereShape* sphere, CapsuleShape* capsule); // ContactBoxHeightField2.cpp

extern "C" void contactSphereCapsule(SphereShape* sphere, Shape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" void contactSphereSphere(Shape* shapeA, Shape* shapeB, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" bool triggerBoxHeightField(Shape* shapeA, HeightFieldShape* shape); // ContactBoxHeightField2.cpp
extern "C" bool triggerSphereHeightField(SphereShape* sphereShape, HeightFieldShape* shape); // ContactBoxHeightField2.cpp
extern "C" void contactBoxHeightField(BoxShape* box, HeightFieldShape* shape, NearPhasePairCache* cache); // ContactBoxHeightField2.cpp
extern "C" bool triggerBoxCompound(BoxShape* self, Shape* shape); // ContactBoxHeightField2.cpp
extern "C" IceMaths::Point __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(const IceMaths::Point& a, const IceMaths::Point& b); // a ^ b, below

// ICE's Point::Normalize
static inline void iceNormalize(IceMaths::Point& p)
{
    f32 m = p.x * p.x + p.y * p.y + p.z * p.z;
    if (m) {
        m = 1.0f / (f32)sqrt(m);
        p.x *= m;
        p.y *= m;
        p.z *= m;
    }
}

// an edge (a0 - a1) against the capsule's segment (b0 - b1) along a direction: true with the
// distance and the point
extern "C" bool EdgeEdgeContact__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRfRQ28IceMaths5Point(const IceMaths::Point* p1, const IceMaths::Point* p2, const IceMaths::Point* dir,
                            const IceMaths::Point* p3, const IceMaths::Point* p4, f32* dist, IceMaths::Point* ip);

class AxisConstraint;

namespace NxFoundation {
// The SDK foundation's array (NxFoundation::NxArraySDK, with its own destructor beside NxArray's). Its destroy
// takes the begin by reference and the end by value.
template <class T>
class NxArraySDK {
public:
  T* mBegin;
  T* mEnd;
  T* mCapacityEnd;
    u8 pad_0C[4];

    NxArraySDK()
        : mBegin(0)
        , mEnd(0)
        , mCapacityEnd(0)
    {
    }
    ~NxArraySDK()
    {
        if (this) {
            destroy(mBegin, mEnd);
            if (mBegin) {
                deallocate(mBegin);
            }
            mBegin = 0;
            mEnd = 0;
            mCapacityEnd = 0;
        }
    }

    u32 size() const { return mEnd - mBegin; }
    u32 capacity() const { return mBegin == 0 ? 0 : (u32)(mCapacityEnd - mBegin); }
    void reserve(u32 n)
    {
        if (capacity() < n) {
            T* s = allocate(n);
            copy(mBegin, mEnd, s);
            destroy(mBegin, mEnd);
            if (mBegin) {
                deallocate(mBegin);
            }
            mCapacityEnd = s + n;
            mEnd = s + size();
            mBegin = s;
        }
    }
    void pushBack(const T& x)
    {
        if (mCapacityEnd <= mEnd) {
            reserve((1 + size()) * 2);
        }
        *mEnd = x;
        mEnd++;
    }
    static T* copy(const T* f, const T* l, T* p)
    {
        for (; f != l; ++p, ++f) {
            *p = *f;
        }
        return p;
    }
    static void destroy(T* const& first, T* last)
    {
        for (T* element = first; element != last; element++) {
            element->~T();
        }
    }
    static T* allocate(u32 n) { return (T*)PxArrayAllocator::malloc(n * sizeof(T)); }
    static void deallocate(void* block)
    {
        if (block) {
            PxArrayAllocator::free(block);
        }
    }
};
} // namespace NxFoundation

#endif
