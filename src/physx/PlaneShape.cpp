// PlaneShape.cpp: the plane shape: its equation, bounds, ray cast and overlap tests.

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

extern "C" void PxNormalToTangents(const NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable

// ICE's bits of a float
#define IR(x) ((udword&)(x))
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);

// The sphere shape's members as C symbols, as the shape base's
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // the shape base's destructor

struct NvShapeDesc; // the shape record (NvShapeDesc.h, below)
#include "physx/NxRaycastHit.h"

// ---- ICE Container's out of line inlines, the plane shape's members, the point-in-plane / point-on-line /
// prismatic joint cores' small members and Np thunks, the pulley core's motor ----

#include "physx/PlaneShape.h"

// The plane's axis: 0 / 1 / 2 for a normal along +-x / y / z, else 3
static inline void setPlaneAxis(PlaneShape* self)
{
    udword z = IR(self->mPlane.normal.z) & 0x7FFFFFFF;
    udword y = IR(self->mPlane.normal.y) & 0x7FFFFFFF;
    udword x = IR(self->mPlane.normal.x) & 0x7FFFFFFF;
    if (x == 0x3F800000 && y == 0 && z == 0) {
        self->mAxis = 0;
    } else if (x == 0 && y == 0x3F800000 && z == 0) {
        self->mAxis = 1;
    } else if (x == 0 && y == 0 && z == 0x3F800000) {
        self->mAxis = 2;
    } else {
        self->mAxis = 3;
    }
}

#include "physx/NvShapeDesc.h"

extern "C" Shape* __ct__5ShapeFRC11NvShapeDescP5SceneUi(void* self, const NvShapeDesc* desc,
                                                                         Scene* scene, u32 id);
extern "C" const void* __vt__10PlaneShape[]; // the plane shape's table

extern "C" int rayPlaneIntersect(NxRay* ray, NxPlane* plane, f32* t, NxVec3* hit); // Observable.cpp: a ray against a plane

extern "C" bool intersectPlaneBox__FRC7NxPlaneRC5NxBox(const NxPlane* plane, const NxBox* box);         // Articulation.cpp: plane against box
extern "C" bool intersectPlaneCapsule__FRC9NxCapsuleRC7NxPlane(const NxCapsule* capsule, const NxPlane* plane); // Articulation.cpp: capsule against plane

// The shapes' constructors, each (memory, record, scene, id)
extern "C" Shape* __ct__10PlaneShapeFRC11NvShapeDescP5SceneUi(PlaneShape* self, const NvShapeDesc* desc, Scene* scene, u32 id);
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

// the plane shape's constructor: the shape base's, the plane from the description
// (normal, distance), the type 0, the axis and the tangents
extern "C" Shape* __ct__10PlaneShapeFRC11NvShapeDescP5SceneUi(PlaneShape* self, const NvShapeDesc* desc, Scene* scene, u32 id)
{
    __ct__5ShapeFRC11NvShapeDescP5SceneUi(self, desc, scene, id);
    *(const void***)self = __vt__10PlaneShape;
    self->mType = 0;
    NxVec3 normal = *(const NxVec3*)&desc->paramX;
    f32 distance = desc->paramW;
    self->mPlane.normal = normal;
    self->mPlane.distance = distance;
    setPlaneAxis(self);
    PxNormalToTangents(&self->mPlane.normal, &self->mTangent0, &self->mTangent1);
    return self;
}

// the shape base's destructor, the SDK's allocator's free under the flag
extern "C" PlaneShape* __dt__10PlaneShapeFv(PlaneShape* self, int flag)
{
    if (self) {
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// the plane set, its axis and tangents, then the size change
extern "C" void setPlaneEquation__10PlaneShapeFRC7NxPlane(PlaneShape* self, const NxPlane* plane)
{
    self->mPlane.normal.x = plane->normal.x;
    self->mPlane.normal.y = plane->normal.y;
    self->mPlane.normal.z = plane->normal.z;
    self->mPlane.distance = plane->distance;
    setPlaneAxis(self);
    PxNormalToTangents(&self->mPlane.normal, &self->mTangent0, &self->mTangent1);
    self->sizeChangeNotify();
}

// the world bounds, a 1e6 box cut at the plane when it is axis aligned
extern "C" void computeWorldBounds__10PlaneShapeCFR9NxBounds3(PlaneShape* self, NxBounds3* bounds)
{
    NxVec3 minimum(-1000000.0f, -1000000.0f, -1000000.0f);
    NxVec3 maximum(1000000.0f, 1000000.0f, 1000000.0f);
    udword x = IR(self->mPlane.normal.x) & 0x7FFFFFFF;
    udword y = IR(self->mPlane.normal.y) & 0x7FFFFFFF;
    udword z = IR(self->mPlane.normal.z) & 0x7FFFFFFF;
    if (x == 0x3F800000 && y == 0 && z == 0) {
        if (self->mPlane.normal.x > 0.0f) {
            maximum.x = -self->mPlane.distance;
        } else {
            minimum.x = self->mPlane.distance;
        }
    } else if (x == 0 && y == 0x3F800000 && z == 0) {
        if (self->mPlane.normal.y > 0.0f) {
            maximum.y = -self->mPlane.distance;
        } else {
            minimum.y = self->mPlane.distance;
        }
    } else if (x == 0 && y == 0 && z == 0x3F800000) {
        if (self->mPlane.normal.z > 0.0f) {
            maximum.z = -self->mPlane.distance;
        } else {
            minimum.z = self->mPlane.distance;
        }
    }
    bounds->min = minimum;
    bounds->max = maximum;
}

// the bounding sphere, everything (radius FLT_MAX)
extern "C" void computeWorldSphere__10PlaneShapeCFR8NxSphere(PlaneShape*, NxSphere* sphere)
{
    sphere->center.x = sphere->center.y = sphere->center.z = 0.0f;
    sphere->radius = 3.402823466e+38f;
}

extern "C" void computeLocalSphere__10PlaneShapeCFR8NxSphere(PlaneShape*, NxSphere* sphere)
{
    sphere->center.x = sphere->center.y = sphere->center.z = 0.0f;
    sphere->radius = 3.402823466e+38f;
}

// the local bounds, recomputed when the shape's flag 8 says they are stale
extern "C" void computeLocalBounds__10PlaneShapeCFR9NxBounds3(PlaneShape* self, NxBounds3* bounds)
{
    if (self->mUpdateFlags & 8) {
        self->mUpdateFlags &= ~8;
        self->computeWorldBounds((NxBounds3*)&self->mBoundsMin);
    }
    bounds->min.x = self->mBoundsMin.x;
    bounds->min.y = self->mBoundsMin.y;
    bounds->min.z = self->mBoundsMin.z;
    bounds->max.x = self->mBoundsMax.x;
    bounds->max.y = self->mBoundsMax.y;
    bounds->max.z = self->mBoundsMax.z;
}

extern "C" void visualize__10PlaneShapeCFRQ212NxFoundation15DebugRenderable(PlaneShape*) {}

// the ray cast: a ray against the plane's front, within maxDist; the hit has the shape, the point, the
// distance and on request the normal and the material
extern "C" bool raycast__10PlaneShapeCFRC5NxRayfUiR12NxRaycastHitb(PlaneShape* self, const NxRay* worldRay, f32 maxDist, u32 hintFlags, void* result, int firstHit)
{
    bool back = worldRay->direction.x * self->mPlane.normal.x + worldRay->direction.y * self->mPlane.normal.y +
                    worldRay->direction.z * self->mPlane.normal.z >=
                0.0f;
    if (back) {
        return false;
    }
    NxRaycastHit& hit = *(NxRaycastHit*)result;
    f32 t;
    if (!rayPlaneIntersect((NxRay*)worldRay, &self->mPlane, &t, &hit.worldImpact)) {
        return false;
    }
    if (t <= 0.0f) {
        return false;
    }
    if (t > maxDist) {
        return false;
    }
    hit.distance = t;
    hit.shape = self->mNxShape;
    hit.faceID = 0;
    hit.internalFaceID = 0;
    hit.u = 0.0f;
    hit.v = 0.0f;
    hit.flags = 0x13;
    if (hintFlags & 4) {
        hit.worldNormal.x = self->mPlane.normal.x;
        hit.worldNormal.y = self->mPlane.normal.y;
        hit.worldNormal.z = self->mPlane.normal.z;
        hit.flags |= 4;
    }
    if (hintFlags & 0x80) {
        hit.flags |= 0x80;
        hit.materialIndex = self->mMaterialIndex;
    }
    return true;
}

// a sphere touching the plane's back (normal . c + d - r <= 0)
extern "C" bool checkOverlapSphere__10PlaneShapeCFRC8NxSphere(const PlaneShape* self, const NxSphere* sphere)
{
    return sphere->center.x * self->mPlane.normal.x + sphere->center.y * self->mPlane.normal.y +
               sphere->center.z * self->mPlane.normal.z + self->mPlane.distance - sphere->radius <=
           0.0f;
}

// the box and capsule tests
extern "C" bool checkOverlapOBB__10PlaneShapeCFRC5NxBox(const PlaneShape* self, const NxBox* box)
{
    return intersectPlaneBox__FRC7NxPlaneRC5NxBox(&self->mPlane, box);
}

// the bounds as an axis-aligned box against the plane
extern "C" bool checkOverlapAABB__10PlaneShapeCFRC9NxBounds3(const PlaneShape* self, const NxBounds3* bounds)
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
    return intersectPlaneBox__FRC7NxPlaneRC5NxBox(&self->mPlane, &box);
}

extern "C" bool checkOverlapCapsule__10PlaneShapeCFRC9NxCapsule(const PlaneShape* self, const NxCapsule* capsule)
{
    return intersectPlaneCapsule__FRC9NxCapsuleRC7NxPlane(capsule, &self->mPlane);
}

// the plane by value
extern "C" void getPlaneEquation__10PlaneShapeCFv(NxPlane* plane, PlaneShape* self)
{
    plane->normal.x = self->mPlane.normal.x;
    plane->normal.y = self->mPlane.normal.y;
    plane->normal.z = self->mPlane.normal.z;
    plane->distance = self->mPlane.distance;
}

// empty members
extern "C" void __opR5Shape__10PlaneShapeFv(PlaneShape*) {}
extern "C" void getShape__10PlaneShapeFv(PlaneShape*) {}
extern "C" void getShape__10PlaneShapeCFv(PlaneShape*) {}

// the plane shape's vtable
extern "C" const void* __vt__10PlaneShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__10PlaneShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3,
    (void*)raycast__10PlaneShapeCFRC5NxRayfUiR12NxRaycastHitb, (void*)checkOverlapSphere__10PlaneShapeCFRC8NxSphere, (void*)checkOverlapOBB__10PlaneShapeCFRC5NxBox, (void*)checkOverlapAABB__10PlaneShapeCFRC9NxBounds3,
    (void*)checkOverlapCapsule__10PlaneShapeCFRC9NxCapsule, (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton,
    (void*)getCCDSkeleton__5ShapeCFv, (void*)shapeSetDimensions, (void*)shapeGetBoxDimensions, (void*)shapeSetRadius, (void*)shapeSetHeight,
    (void*)shapeGetRadius, (void*)shapeGetHeight, (void*)shapeGetCapsuleFlags, (void*)shapeSetCapsuleFlags, (void*)shapeGetWorldCapsule,
    (void*)getPlaneEquation__10PlaneShapeCFv, (void*)setPlaneEquation__10PlaneShapeFRC7NxPlane, (void*)shapeSetWheelRadius, (void*)shapeGetWheelRadius,
    (void*)shapeSetWheelSuspensionTravel, (void*)shapeGetWheelSuspensionTravel, (void*)shapeSetWheelInverseMass, (void*)shapeGetWheelInverseMass, (void*)shapeSetWheelFlags,
    (void*)shapeGetWheelFlags, (void*)shapeSetWheelMotorTorque, (void*)shapeGetWheelMotorTorque, (void*)shapeSetWheelBrakeTorque, (void*)shapeGetWheelBrakeTorque,
    (void*)shapeSetWheelSteerAngle, (void*)shapeGetWheelSteerAngle, (void*)shapeSetWheelSuspension, (void*)shapeGetWheelSuspension, (void*)shapeSetWheelLongitudalTireForceFunction,
    (void*)shapeGetWheelLongitudalTireForceFunction, (void*)shapeSetWheelLateralTireForceFunction, (void*)shapeGetWheelLateralTireForceFunction, (void*)shapeSetWheelLngImpulse, (void*)shapeGetWheelLngImpulse,
    (void*)shapeSetWheelAxleSpeed, (void*)shapeGetWheelAxleSpeed, (void*)shapeGetContact, (void*)shapeGetNvConvexMesh, (void*)shapeGetNvConvexMeshConst,
    (void*)shapeSetConvexMesh, (void*)shapeGetConvexMesh, (void*)shapeGetNvTriangleMesh, (void*)shapeGetNvTriangleMeshConst, (void*)shapeSetTriangleMesh,
    (void*)shapeGetTriangleMesh, (void*)shapeMapPageInstance, (void*)shapeUnmapPageInstance, (void*)shapeIsPageInstanceMapped, (void*)shapeGetMeshFlags,
    (void*)shapeSetMeshFlags, (void*)shapeGetTriangle, (void*)shapeOverlapAABBTriangles, (void*)shapeOverlapAABBTrianglesAsync, (void*)shapeGetScale,
    (void*)shapeSetScale, (void*)shapeGetNvHeightField, (void*)shapeGetNvHeightFieldConst, (void*)shapeSetHeightField, (void*)shapeGetHeightField,
    (void*)shapeGetHeightScale, (void*)shapeSetHeightScale, (void*)shapeGetRowScale, (void*)shapeSetRowScale, (void*)shapeGetColumnScale,
    (void*)shapeSetColumnScale, (void*)shapeGetMaterialIndexHighBits, (void*)shapeSetMaterialIndexHighBits, (void*)shapeGetHoleMaterial, (void*)shapeSetHoleMaterial,
    (void*)shapeIsShapePointOnHeightField, (void*)shapeGetHeightAtShapePoint, (void*)shapeGetMaterialAtShapePoint, (void*)shapeGetNormalAtShapePoint, (void*)shapeGetSmoothNormalAtShapePoint,
    (void*)shapeGetNvShapesConst, (void*)shapeGetNvShapes, (void*)shapeGetNbShapes, (void*)shapeMoveToCompound, (void*)__dt__10PlaneShapeFv,
    (void*)visualize__10PlaneShapeCFRQ212NxFoundation15DebugRenderable, (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b, (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv,
    (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv, (void*)getAbsPose__5ShapeCFv,
    (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__10PlaneShapeCFR9NxBounds3, (void*)computeWorldBounds__10PlaneShapeCFR9NxBounds3, (void*)computeLocalSphere__10PlaneShapeCFR8NxSphere,
    (void*)getShape__10PlaneShapeFv, (void*)getShape__10PlaneShapeCFv, (void*)__opR5Shape__10PlaneShapeFv, 0,
};
