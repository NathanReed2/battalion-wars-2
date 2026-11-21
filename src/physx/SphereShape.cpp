// SphereShape.cpp: the sphere shape: its radius, bounds, ray cast and overlap tests.

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp

// to = from, read before written
static inline void set(NxVec3& to, const NxVec3& from)
{
    f32 x = from.x;
    f32 y = from.y;
    f32 z = from.z;
    to.x = x;
    to.y = y;
    to.z = z;
}
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);

// The shape description as the shape constructors read it
struct CoreShapeDesc {
  u32 shapeType;
  Body* actor;
  CompoundShape* compound;
  int ccdSkeleton;
  int actorInterface;
  int nxShape;
  int npShape;
  u16 actorGroup;
  u16 pad_1E;
  u32 actorFlags;
  NxVec3 position;
  NxQuat orientation;
  u16 group;
  u16 materialIndex;
  u32 shapeFlags;
  f32 skinWidth;
  NxGroupsMask groupsMask;
};
#include "physx/SphereShape.h"

// The sphere shape's members as C symbols, as the shape base's
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // the shape base's destructor
extern "C" bool intersectSphereSphere__FRC8NxSphereRC8NxSphere(const NxSphere* a, const NxSphere* b);   // Articulation.cpp: sphere against sphere
extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBox(const NxSphere* sphere, const NxBox* box); // Articulation.cpp: sphere against box
bool intersectSphereCapsule(const NxSphere& sphere, const NxCapsule& capsule);

// The sphere's description: the shape's, then the radius
struct CoreSphereShapeDesc : CoreShapeDesc {
  f32 radius;
};

// The SDK's NxBounds3::set(min, max): its corners as temporaries, max built first
static inline void setBounds(NxBounds3& bounds, const NxVec3& min, const NxVec3& max)
{
    bounds.min = min;
    bounds.max = max;
}
#include "physx/NxRaycastHit.h"

extern "C" bool PxRaySphereIntersect(const NxVec3* rayStart, const NxVec3* rayDir, f32 maxDistance,
                                     const NxVec3* sphereCenter, f32 radius, f32* t, NxVec3* hit); // Observable.cpp
extern "C" f32 PxFastSqrt(f32 x);                                                            // IceContainer: the square root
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
extern "C" void shapeGetSmoothNormalAtShapePoint();
extern "C" void shapeGetNormalAtShapePoint();
extern "C" void shapeGetMaterialAtShapePoint();
extern "C" void shapeGetHeightAtShapePoint();
extern "C" void shapeIsShapePointOnHeightField();
extern "C" void shapeSetHoleMaterial();
extern "C" void shapeGetHoleMaterial();
extern "C" void shapeSetMaterialIndexHighBits();
extern "C" void shapeGetMaterialIndexHighBits();
extern "C" void shapeSetColumnScale();
extern "C" void shapeGetColumnScale();
extern "C" void shapeSetRowScale();
extern "C" void shapeGetRowScale();
extern "C" void shapeSetHeightScale();
extern "C" void shapeGetHeightScale();
extern "C" void shapeGetHeightField();
extern "C" void shapeSetHeightField();
extern "C" void shapeGetNvHeightField();
extern "C" void shapeGetNvHeightFieldConst();
extern "C" void shapeSetScale();
extern "C" void shapeGetScale();
extern "C" void shapeOverlapAABBTrianglesAsync();
extern "C" void shapeOverlapAABBTriangles();
extern "C" void shapeGetTriangle();
extern "C" void shapeSetMeshFlags();
extern "C" void shapeGetMeshFlags();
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
extern "C" void shapeSetHeight();
extern "C" void shapeGetNxActor();
extern "C" void shapeGetBoxDimensions();
extern "C" void shapeSetDimensions();
extern "C" void getActorPublicFlags__5ShapeCFv();
extern "C" void getFlags__5ShapeCFv();
extern "C" void getGroupsMask__5ShapeCFv();
extern "C" void getMaterial__5ShapeCFv();
extern "C" void getNxShape__5ShapeFv();
extern "C" void getNxShapes__5ShapeFv();
extern "C" void getPreviousAbsPose__5ShapeCFv();
extern "C" void getSkinWidth__5ShapeCFv();
extern "C" void getType__5ShapeCFv();
extern "C" void setFlags__5ShapeFUi();
extern "C" void setGroupsMask__5ShapeFRC12NxGroupsMask();

extern "C" void shapeGetShape2ActorP(NxVec3* result, Shape* self);
extern "C" void shapeGetShape2ActorQ(NxQuat* result, Shape* self);
extern "C" void setCCDSkeleton__5ShapeFP13NvCCDSkeleton(Shape* self, int skeleton);
extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self);
extern "C" void setMaterial__5ShapeFUs(Shape* self, u16 material);
extern "C" void setSkinWidth__5ShapeFf(Shape* self, f32 width);
extern "C" void poseChangeNotify__5ShapeFb(Shape* self, int flag);
extern "C" void setActorPublicFlags__5ShapeFUi(Shape* self, int flags);
extern "C" void setActorGroup__5ShapeFUs(Shape* self, u16 group);
extern "C" Body* getNvBody__5ShapeCFv(const Shape* self);
extern "C" void shapeRelease(Shape* self);
extern "C" void shapeSetShape2ActorP(Shape* self, const NxVec3* position);
extern "C" void shapeSetShape2ActorQ(Shape* self, const NxQuat* orientation);
extern "C" void shapeSetShape2ActorPQ(Shape* self, const NxVec3* position, const NxQuat* orientation);

// the base's, the radius, the type 1
SphereShape::SphereShape(const NvShapeDesc& shapeDesc, Scene* scene, unsigned int id)
    : Shape(shapeDesc, scene, id)
{
    mRadius = ((const CoreSphereShapeDesc&)shapeDesc).radius;
    mType = 1;
}

// the shape base's destructor, the SDK's allocator's free under the flag
extern "C" SphereShape* __dt__11SphereShapeFv(SphereShape* self, int flag)
{
    if (self) {
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// the radius set
extern "C" void setRadius__11SphereShapeFf(SphereShape* self, f32 radius)
{
    self->mRadius = radius;
    if ((f32)(double)radius <= 0.0f) {
        PxReportError(1, "SphereShape.cpp", 45, 0, "SphereShape::setRadius: radius should be positive!");
    }
    self->sizeChangeNotify();
}

// the world bounds
extern "C" void computeWorldBounds__11SphereShapeCFR9NxBounds3(SphereShape* self, NxBounds3& bounds)
{
    const NxVec3& c = self->mAbsPose.translation;
    bounds.set(c.x - self->mRadius, c.y - self->mRadius, c.z - self->mRadius, c.x + self->mRadius, c.y + self->mRadius,
               c.z + self->mRadius);
}

// the world sphere
extern "C" void computeWorldSphere__11SphereShapeCFR8NxSphere(SphereShape* self, NxSphere* sphere)
{
    sphere->center.x = self->mAbsPose.translation.x;
    sphere->center.y = self->mAbsPose.translation.y;
    sphere->center.z = self->mAbsPose.translation.z;
    sphere->radius = self->mRadius;
}

// the local sphere
extern "C" void computeLocalSphere__11SphereShapeCFR8NxSphere(SphereShape* self, NxSphere& sphere)
{
    sphere.center.z = 0.0f;
    sphere.center.y = 0.0f;
    sphere.center.x = 0.0f;
    sphere.radius = self->mRadius;
}

// the local bounds
extern "C" void computeLocalBounds__11SphereShapeCFR9NxBounds3(SphereShape* self, NxBounds3* bounds)
{
    f32 r = self->mRadius;
    setBounds(*bounds, NxVec3(-r, -r, -r), NxVec3(r, r, r));
}

extern "C" void visualize__11SphereShapeCFRQ212NxFoundation15DebugRenderable(SphereShape*) {}

// the ray against the world sphere; the hit (the impact's normal and the
// material when asked for)
extern "C" bool raycast__11SphereShapeCFRC5NxRayfUiR12NxRaycastHitb(SphereShape* self, const NxRay* ray, f32 maxDist, u32 hintFlags, NxRaycastHit* hit,
                            int firstHit)
{
    if (!PxRaySphereIntersect(&ray->origin, &ray->direction, maxDist, &self->mAbsPose.translation, self->mRadius,
                              &hit->distance, &hit->worldImpact)) {
        return false;
    }
    hit->shape = self->mNxShape;
    hit->faceID = 0;
    hit->internalFaceID = 0;
    hit->u = 0.0f;
    hit->v = 0.0f;
    hit->flags = 0x13;
    if (hintFlags & 4) {
        NxVec3 n = nxVecMinus(hit->worldImpact, self->mAbsPose.translation);
        hit->worldNormal = n;
        f32 m = PxFastSqrt(hit->worldNormal.x * hit->worldNormal.x + hit->worldNormal.y * hit->worldNormal.y +
                            hit->worldNormal.z * hit->worldNormal.z);
        if (m) {
            f32 il = 1.0f / m;
            hit->worldNormal.x *= il;
            hit->worldNormal.y *= il;
            hit->worldNormal.z *= il;
        }
        hit->flags |= 4;
    }
    if (hintFlags & 0x80) {
        hit->flags |= 0x80;
        hit->materialIndex = self->mMaterialIndex;
    }
    return true;
}

// the world sphere against a sphere, a box, a capsule
extern "C" bool checkOverlapSphere__11SphereShapeCFRC8NxSphere(SphereShape* self, const NxSphere* other)
{
    NxSphere sphere;
    sphere.center.x = self->mAbsPose.translation.x;
    sphere.center.y = self->mAbsPose.translation.y;
    sphere.center.z = self->mAbsPose.translation.z;
    sphere.radius = self->mRadius;
    return intersectSphereSphere__FRC8NxSphereRC8NxSphere(other, &sphere);
}

extern "C" bool checkOverlapOBB__11SphereShapeCFRC5NxBox(SphereShape* self, const NxBox* box)
{
    NxSphere sphere;
    sphere.center.x = self->mAbsPose.translation.x;
    sphere.center.y = self->mAbsPose.translation.y;
    sphere.center.z = self->mAbsPose.translation.z;
    sphere.radius = self->mRadius;
    return contactSphereBox__FRC8NxSphereRC5NxBox(&sphere, box);
}

// the world sphere against a bounds (as a box without rotation)
extern "C" bool checkOverlapAABB__11SphereShapeCFRC9NxBounds3(SphereShape* self, const NxBounds3* bounds)
{
    NxBox box;
    box.center.x = bounds->min.x + bounds->max.x;
    box.center.y = bounds->min.y + bounds->max.y;
    box.center.z = bounds->min.z + bounds->max.z;
    box.center.x *= 0.5f;
    box.center.y *= 0.5f;
    box.center.z *= 0.5f;
    box.extents.x = bounds->max.x - bounds->min.x;
    box.extents.y = bounds->max.y - bounds->min.y;
    box.extents.z = bounds->max.z - bounds->min.z;
    box.extents.x *= 0.5f;
    box.extents.y *= 0.5f;
    box.extents.z *= 0.5f;
    box.rotation.m[0][0] = 1.0f;
    box.rotation.m[0][1] = 0.0f;
    box.rotation.m[0][2] = 0.0f;
    box.rotation.m[1][0] = 0.0f;
    box.rotation.m[1][1] = 1.0f;
    box.rotation.m[1][2] = 0.0f;
    box.rotation.m[2][0] = 0.0f;
    box.rotation.m[2][1] = 0.0f;
    box.rotation.m[2][2] = 1.0f;
    NxSphere sphere;
    sphere.center.x = self->mAbsPose.translation.x;
    sphere.center.y = self->mAbsPose.translation.y;
    sphere.center.z = self->mAbsPose.translation.z;
    sphere.radius = self->mRadius;
    return contactSphereBox__FRC8NxSphereRC5NxBox(&sphere, &box);
}

extern "C" bool checkOverlapCapsule__11SphereShapeCFRC9NxCapsule(SphereShape* self, const NxCapsule* capsule)
{
    NxSphere sphere;
    sphere.center.x = self->mAbsPose.translation.x;
    sphere.center.y = self->mAbsPose.translation.y;
    sphere.center.z = self->mAbsPose.translation.z;
    sphere.radius = self->mRadius;
    return intersectSphereCapsule(sphere, *capsule);
}

// the radius; then the empty members
extern "C" f32 getRadius__11SphereShapeCFv(SphereShape* self)
{
    return self->mRadius;
}

extern "C" void __opR5Shape__11SphereShapeFv(SphereShape*) {}

extern "C" void getShape__11SphereShapeFv(SphereShape*) {}

extern "C" void getShape__11SphereShapeCFv(SphereShape*) {}

// the sphere shape's vtable
extern "C" void* __vt__11SphereShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__11SphereShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3,
    (void*)raycast__11SphereShapeCFRC5NxRayfUiR12NxRaycastHitb, (void*)checkOverlapSphere__11SphereShapeCFRC8NxSphere, (void*)checkOverlapOBB__11SphereShapeCFRC5NxBox, (void*)checkOverlapAABB__11SphereShapeCFRC9NxBounds3, (void*)checkOverlapCapsule__11SphereShapeCFRC9NxCapsule,
    (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton, (void*)getCCDSkeleton__5ShapeCFv, (void*)shapeSetDimensions,
    (void*)shapeGetBoxDimensions, (void*)setRadius__11SphereShapeFf, (void*)shapeSetHeight, (void*)getRadius__11SphereShapeCFv, (void*)shapeGetHeight,
    (void*)shapeGetCapsuleFlags, (void*)shapeSetCapsuleFlags, (void*)shapeGetWorldCapsule, (void*)shapeGetPlaneEquation, (void*)shapeSetPlaneEquation,
    (void*)shapeSetWheelRadius, (void*)shapeGetWheelRadius, (void*)shapeSetWheelSuspensionTravel, (void*)shapeGetWheelSuspensionTravel, (void*)shapeSetWheelInverseMass,
    (void*)shapeGetWheelInverseMass, (void*)shapeSetWheelFlags, (void*)shapeGetWheelFlags, (void*)shapeSetWheelMotorTorque, (void*)shapeGetWheelMotorTorque,
    (void*)shapeSetWheelBrakeTorque, (void*)shapeGetWheelBrakeTorque, (void*)shapeSetWheelSteerAngle, (void*)shapeGetWheelSteerAngle, (void*)shapeSetWheelSuspension,
    (void*)shapeGetWheelSuspension, (void*)shapeSetWheelLongitudalTireForceFunction, (void*)shapeGetWheelLongitudalTireForceFunction, (void*)shapeSetWheelLateralTireForceFunction, (void*)shapeGetWheelLateralTireForceFunction,
    (void*)shapeSetWheelLngImpulse, (void*)shapeGetWheelLngImpulse, (void*)shapeSetWheelAxleSpeed, (void*)shapeGetWheelAxleSpeed, (void*)shapeGetContact,
    (void*)shapeGetNvConvexMesh, (void*)shapeGetNvConvexMeshConst, (void*)shapeSetConvexMesh, (void*)shapeGetConvexMesh, (void*)shapeGetNvTriangleMesh,
    (void*)shapeGetNvTriangleMeshConst, (void*)shapeSetTriangleMesh, (void*)shapeGetTriangleMesh, (void*)shapeMapPageInstance, (void*)shapeUnmapPageInstance,
    (void*)shapeIsPageInstanceMapped, (void*)shapeGetMeshFlags, (void*)shapeSetMeshFlags, (void*)shapeGetTriangle, (void*)shapeOverlapAABBTriangles,
    (void*)shapeOverlapAABBTrianglesAsync, (void*)shapeGetScale, (void*)shapeSetScale, (void*)shapeGetNvHeightField, (void*)shapeGetNvHeightFieldConst,
    (void*)shapeSetHeightField, (void*)shapeGetHeightField, (void*)shapeGetHeightScale, (void*)shapeSetHeightScale, (void*)shapeGetRowScale,
    (void*)shapeSetRowScale, (void*)shapeGetColumnScale, (void*)shapeSetColumnScale, (void*)shapeGetMaterialIndexHighBits, (void*)shapeSetMaterialIndexHighBits,
    (void*)shapeGetHoleMaterial, (void*)shapeSetHoleMaterial, (void*)shapeIsShapePointOnHeightField, (void*)shapeGetHeightAtShapePoint, (void*)shapeGetMaterialAtShapePoint,
    (void*)shapeGetNormalAtShapePoint, (void*)shapeGetSmoothNormalAtShapePoint, (void*)shapeGetNvShapesConst, (void*)shapeGetNvShapes, (void*)shapeGetNbShapes,
    (void*)shapeMoveToCompound, (void*)__dt__11SphereShapeFv, (void*)visualize__11SphereShapeCFRQ212NxFoundation15DebugRenderable, (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b,
    (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv, (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv,
    (void*)getAbsPose__5ShapeCFv, (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__11SphereShapeCFR9NxBounds3,
    (void*)computeWorldBounds__11SphereShapeCFR9NxBounds3, (void*)computeLocalSphere__11SphereShapeCFR8NxSphere,
    (void*)getShape__11SphereShapeFv, (void*)getShape__11SphereShapeCFv, (void*)__opR5Shape__11SphereShapeFv, 0,
};
