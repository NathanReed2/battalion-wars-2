// CapsuleShape.cpp: the capsule shape.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // the shape base's destructor

extern "C" Shape* __ct__5ShapeFRC11NvShapeDescP5SceneUi(void* self, const NvShapeDesc* desc,
                                                                         Scene* scene, u32 id);
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);

// the SDK's tire function defaults (NxTireFunctionDesc); its table follows the five floats, so the floats are
// a base's; the constructor sets the defaults
struct NxTireFunctionDescData {
  f32 extremumSlip;
  f32 extremumValue;
  f32 asymptoteSlip;
  f32 asymptoteValue;
  f32 stiffnessFactor;
};

class NxTireFunctionDesc : public NxTireFunctionDescData {
public:
    NxTireFunctionDesc() { setToDefault(); }
    virtual void setToDefault();
    virtual bool isValid() const;
};

// The SDK's NxSegment::computePoint(pt, t) into a point
static inline void segComputePointInto(const NxSegment& segment, NxVec3& point, f32 t)
{
    point = nxVecPlus(segment.start, nxScaledBy(t, nxVecMinus(segment.end, segment.start)));
}

// ---- the compound shape's members (CompoundShape.h is not included here, see above) ----

extern "C" void poseChangeNotify__5ShapeFb(Shape* self, int flag);                        // Shape.cpp
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);   // Shape.cpp
extern "C" void setActorPublicFlags__5ShapeFUi(Shape* self, int flags);    // Shape.cpp
extern "C" void setActorGroup__5ShapeFUs(Shape* self, u16 group);          // Shape.cpp
extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self);               // Shape.cpp

// the world capsule (the world segment, the radius; NxCapsule is an NxSegment in the SDK)
static inline void capsuleWorldCapsule(CapsuleShapeCore* shape, NxCapsule* capsule)
{
    capsuleWorldSegment(shape, (NxSegment*)capsule);
    capsule->radius = shape->mRadius;
}

extern "C" u32 PxRayCapsuleIntersect(const NxVec3* origin, const NxVec3* direction, const NxCapsule* capsule, f32* t);
extern "C" void shapeRelease();
extern "C" void shapeGetShape2ActorP();
extern "C" void shapeGetShape2ActorQ();
extern "C" void shapeSetShape2ActorP();
extern "C" void shapeSetShape2ActorQ();
extern "C" void shapeSetShape2ActorPQ();
extern "C" void getNvBody__5ShapeCFv();
extern "C" void setCCDSkeleton__5ShapeFP13NvCCDSkeleton();
extern "C" void setMaterial__5ShapeFUs();
extern "C" void setSkinWidth__5ShapeFf();

extern "C" void shapeUnmapPageInstance(void*);
extern "C" void shapeMoveToCompound(void*);
extern "C" void shapeSetHoleMaterial(void*);
extern "C" void shapeSetMaterialIndexHighBits(void*);
extern "C" void shapeSetColumnScale(void*);
extern "C" void shapeSetRowScale(void*);
extern "C" void shapeSetHeightScale(void*);
extern "C" void shapeSetHeightField(void*);
extern "C" void shapeSetScale(void*);
extern "C" void shapeSetMeshFlags(void*);
extern "C" void shapeSetTriangleMesh(void*);
extern "C" void shapeSetConvexMesh(void*);
extern "C" void shapeSetWheelAxleSpeed(void*);
extern "C" void shapeSetWheelLngImpulse(void*);
extern "C" void shapeSetWheelLateralTireForceFunction(void*);
extern "C" void shapeSetWheelLongitudalTireForceFunction(void*);
extern "C" void shapeSetWheelSuspension(void*);
extern "C" void shapeSetWheelSteerAngle(void*);
extern "C" void shapeSetWheelBrakeTorque(void*);
extern "C" void shapeSetWheelMotorTorque(void*);
extern "C" void shapeSetWheelFlags(void*);
extern "C" void shapeSetWheelInverseMass(void*);
extern "C" void shapeSetWheelSuspensionTravel(void*);
extern "C" void shapeSetWheelRadius(void*);
extern "C" void shapeSetPlaneEquation(void*);
extern "C" void shapeGetPlaneEquation(void*);
extern "C" int shapeIsPageInstanceMapped(void*);
extern "C" int shapeMapPageInstance(void*);
extern "C" int shapeGetNbShapes(void*);
extern "C" int shapeGetNvShapesConst(void*);
extern "C" int shapeGetNvShapes(void*);
extern "C" int shapeGetMaterialAtShapePoint(void*);
extern "C" int shapeIsShapePointOnHeightField(void*);
extern "C" int shapeGetHoleMaterial(void*);
extern "C" int shapeGetMaterialIndexHighBits(void*);
extern "C" int shapeGetHeightField(void*);
extern "C" int shapeGetNvHeightField(void*);
extern "C" int shapeGetNvHeightFieldConst(void*);
extern "C" int shapeOverlapAABBTrianglesAsync(void*);
extern "C" int shapeOverlapAABBTriangles(void*);
extern "C" int shapeGetTriangle(void*);
extern "C" int shapeGetMeshFlags(void*);
extern "C" int shapeGetTriangleMesh(void*);
extern "C" int shapeGetNvTriangleMesh(void*);
extern "C" int shapeGetNvTriangleMeshConst(void*);
extern "C" int shapeGetConvexMesh(void*);
extern "C" int shapeGetNvConvexMesh(void*);
extern "C" int shapeGetNvConvexMeshConst(void*);
extern "C" int shapeGetContact(void*);
extern "C" int shapeGetWheelFlags(void*);
extern "C" f32 shapeGetHeightAtShapePoint(void*);
extern "C" f32 shapeGetColumnScale(void*);
extern "C" f32 shapeGetRowScale(void*);
extern "C" f32 shapeGetHeightScale(void*);
extern "C" f32 shapeGetScale(void*);
extern "C" f32 shapeGetWheelAxleSpeed(void*);
extern "C" f32 shapeGetWheelLngImpulse(void*);
extern "C" f32 shapeGetWheelSteerAngle(void*);
extern "C" f32 shapeGetWheelBrakeTorque(void*);
extern "C" f32 shapeGetWheelMotorTorque(void*);
extern "C" f32 shapeGetWheelInverseMass(void*);
extern "C" f32 shapeGetWheelSuspensionTravel(void*);
extern "C" f32 shapeGetWheelRadius(void*);
extern "C" void shapeGetSmoothNormalAtShapePoint(NxVec3* v);
extern "C" void shapeGetNormalAtShapePoint(NxVec3* v);
extern "C" void shapeGetWheelSuspension(NxVec3* v);
extern "C" const NxMat34* getPreviousAbsPose__5ShapeCFv(const Shape* self);
extern "C" const NxMat34* getAbsPose__5ShapeCFv(const Shape* self);
extern "C" bool isTrigger__5ShapeCFv(const Shape* self);
extern "C" u32 getFlags__5ShapeCFv(const Shape* self);
extern "C" int getActorPublicFlags__5ShapeCFv(const Shape* self);
extern "C" void getGroupsMask__5ShapeCFv(NxGroupsMask* mask, Shape* self);
extern "C" u16 shapeGetGroup(const Shape* self);
extern "C" u16 getCollisionGroup__5ShapeCFv(const Shape* self);
extern "C" f32 getSkinWidth__5ShapeCFv(const Shape* self);
extern "C" u16 getMaterial__5ShapeCFv(const Shape* self);
extern "C" bool getFlag__5ShapeCF11NxShapeFlag(const Shape* self, u32 flag);
extern "C" int getType__5ShapeCFv(const Shape* self);
extern "C" int shapeGetID(const Shape* self);
extern "C" int getNxShape__5ShapeFv(Shape* self);
extern "C" int shapeGetNpShape(Shape* self);
extern "C" void setFlags__5ShapeFUi(Shape* self, u32 flags);
extern "C" void setGroupsMask__5ShapeFRC12NxGroupsMask(Shape* self, const NxGroupsMask& mask);
extern "C" void shapeSetGroup(Shape* self);
extern "C" int* getNxShapes__5ShapeFv(Shape* self);
extern "C" int shapeGetNxActor(Shape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLateralTireForceFunction(const Shape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLongitudalTireForceFunction(const Shape* self);
extern "C" void getWorldBounds__5ShapeCFR9NxBounds3(Shape* self, NxBounds3* bounds);
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);
extern "C" void setRadius__12CapsuleShapeFf(CapsuleShapeCore* self, f32 radius);
extern "C" void setHeight__12CapsuleShapeFf(CapsuleShapeCore* self, f32 height);
extern "C" u32 getCapsuleFlags__12CapsuleShapeCFv(const CapsuleShapeCore* self);
extern "C" f32 getHeight__12CapsuleShapeCFv(const CapsuleShapeCore* self);
extern "C" f32 capsuleShapeGetRadius(const CapsuleShapeCore* self);
extern "C" void setCapsuleFlags__12CapsuleShapeFUi(CapsuleShapeCore* self, u32 flags);
extern "C" void computeWorldSphere__12CapsuleShapeCFR8NxSphere(CapsuleShapeCore* self, NxSphere* sphere);
extern "C" void computeLocalSphere__12CapsuleShapeCFR8NxSphere(CapsuleShapeCore* self, NxSphere* sphere);
extern "C" void computeLocalBounds__12CapsuleShapeCFR9NxBounds3(const CapsuleShapeCore* self, NxBounds3* bounds);
extern "C" void capsuleShapeVisualize(CapsuleShapeCore*);
extern "C" void shapeGetBoxDimensions(CapsuleShapeCore*);
extern "C" void shapeSetDimensions(CapsuleShapeCore*);
extern "C" void __opR5Shape__12CapsuleShapeFv(CapsuleShapeCore*);
extern "C" void getShape__12CapsuleShapeFv(CapsuleShapeCore*);
extern "C" void getShape__12CapsuleShapeCFv(CapsuleShapeCore*);
extern "C" CapsuleShape* __ct__12CapsuleShapeFRC11NvShapeDescP5SceneUi(CapsuleShape* self, const NvShapeDesc* desc, Scene* scene, u32 id);
extern "C" CapsuleShapeCore* __dt__12CapsuleShapeFv(CapsuleShapeCore* self, int flag);
extern "C" void computeWorldBounds__12CapsuleShapeCFR9NxBounds3(CapsuleShapeCore* self, NxBounds3* bounds);
extern "C" bool raycast__12CapsuleShapeCFRC5NxRayfUiR12NxRaycastHitb(CapsuleShapeCore* self, const NxRay* worldRay, u32 hintFlags, NxRaycastHit* hit, int, f32 maxDist);
extern "C" void getWorldCapsule__12CapsuleShapeCFR9NxCapsule(CapsuleShapeCore* self, NxCapsule* capsule);
extern "C" bool checkOverlapCapsule__12CapsuleShapeCFRC9NxCapsule(CapsuleShapeCore* self, const NxCapsule* other);
extern "C" bool checkOverlapAABB__12CapsuleShapeCFRC9NxBounds3(CapsuleShapeCore* self, const NxBounds3* bounds);
extern "C" bool checkOverlapSphere__12CapsuleShapeCFRC8NxSphere(CapsuleShapeCore* self, const NxSphere* sphere);
extern "C" bool checkOverlapOBB__12CapsuleShapeCFRC5NxBox(CapsuleShapeCore* self, const NxBox* box);

// ---- the capsule shape's destructor and world capsule, NxSegment's destructor ----

extern "C" const void* __vt__12CapsuleShape[]; // the capsule shape's table

// the capsule shape's constructor (CapsuleShape): the shape base's, the table pointer, the radius, half the
// height and the flags word from the description, the type 3
extern "C" CapsuleShape* __ct__12CapsuleShapeFRC11NvShapeDescP5SceneUi(CapsuleShape* self, const NvShapeDesc* desc,
                                                                        Scene* scene, u32 id)
{
    __ct__5ShapeFRC11NvShapeDescP5SceneUi(self, desc, scene, id);
    ((const void**)self)[0] = __vt__12CapsuleShape;
    self->mRadius = desc->paramX;
    self->mHalfHeight = 0.5f * desc->paramY;
    self->mCapsuleFlags = desc->capsuleFlags;
    self->mType = 3;
    return self;
}

// the capsule shape's deleting destructor (the shape base's, then the SDK allocator's free under the flag)
extern "C" CapsuleShapeCore* __dt__12CapsuleShapeFv(CapsuleShapeCore* self, int flag)
{
    if (self) {
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// the capsule shape's radius, half height (stored), flags
extern "C" void setRadius__12CapsuleShapeFf(CapsuleShapeCore* self, f32 radius)
{
    self->mRadius = radius;
    self->sizeChangeNotify();
}

extern "C" void setHeight__12CapsuleShapeFf(CapsuleShapeCore* self, f32 height)
{
    self->mHalfHeight = 0.5f * height;
    self->sizeChangeNotify();
}

// the world bounds: the bounds of the spheres at the world segment's two ends
extern "C" void computeWorldBounds__12CapsuleShapeCFR9NxBounds3(CapsuleShapeCore* self, NxBounds3* bounds)
{
    NxSegment segment;
    capsuleWorldSegment(self, &segment);
    bounds->setCenterExtents(segment.start, NxVec3(self->mRadius, self->mRadius, self->mRadius));
    NxBounds3 other;
    other.setCenterExtents(segment.end, NxVec3(self->mRadius, self->mRadius, self->mRadius));
    if (bounds->min.x > other.min.x) {
        bounds->min.x = other.min.x;
    }
    if (bounds->min.y > other.min.y) {
        bounds->min.y = other.min.y;
    }
    if (bounds->min.z > other.min.z) {
        bounds->min.z = other.min.z;
    }
    if (bounds->max.x < other.max.x) {
        bounds->max.x = other.max.x;
    }
    if (bounds->max.y < other.max.y) {
        bounds->max.y = other.max.y;
    }
    if (bounds->max.z < other.max.z) {
        bounds->max.z = other.max.z;
    }
}

// the bounding sphere in the world (the pose's translation) and in the shape's space
extern "C" void computeWorldSphere__12CapsuleShapeCFR8NxSphere(CapsuleShapeCore* self, NxSphere* sphere)
{
    sphere->center = self->mAbsPose.translation;
    sphere->radius = self->mRadius + self->mHalfHeight;
}

extern "C" void computeLocalSphere__12CapsuleShapeCFR8NxSphere(CapsuleShapeCore* self, NxSphere* sphere)
{
    sphere->center.x = sphere->center.y = sphere->center.z = 0.0f;
    sphere->radius = self->mRadius + self->mHalfHeight;
}

// the bounds in the shape's space (the segment along y)
extern "C" void computeLocalBounds__12CapsuleShapeCFR9NxBounds3(const CapsuleShapeCore* self, NxBounds3* bounds)
{
    bounds->set(-self->mRadius, -self->mHalfHeight - self->mRadius, -self->mRadius, self->mRadius,
                self->mHalfHeight + self->mRadius, self->mRadius);
}

// the capsule shape's empty slots
extern "C" void capsuleShapeVisualize(CapsuleShapeCore*) {}

// the ray against the capsule: the world capsule, the nearer of the ray's entries (none behind the
// origin or beyond maxDist), the hit (the shape, the impact, the distance; the normal from the segment's closest point
// and the material on request)
extern "C" bool raycast__12CapsuleShapeCFRC5NxRayfUiR12NxRaycastHitb(CapsuleShapeCore* self, const NxRay* worldRay, u32 hintFlags, NxRaycastHit* hit, int,
                            f32 maxDist)
{
    NxCapsule capsule;
    capsuleWorldSegment(self, (NxSegment*)&capsule);
    capsule.radius = self->mRadius;
    f32 t[2];
    u32 count = PxRayCapsuleIntersect(&worldRay->origin, &worldRay->direction, &capsule, t);
    if (!count) {
        return false;
    }
    f32 distance;
    if (count == 0) {
        return false;
    } else if (count == 1) {
        distance = t[0];
    } else {
        distance = t[0] < t[1] ? t[0] : t[1];
    }
    if (distance < 0.0f || distance > maxDist) {
        return false;
    }
    hit->worldImpact = nxVecPlus(worldRay->origin, nxVecScaled(worldRay->direction, distance));
    hit->distance = distance;
    hit->shape = self->mNxShape;
    hit->faceID = 0;
    hit->internalFaceID = 0;
    hit->u = 0.0f;
    hit->v = 0.0f;
    hit->flags = 0x13;
    if (hintFlags & 4) {
        hit->flags |= 4;
        f32 s;
        PxSegmentPointDistanceSq((const NxSegment*)&capsule, &hit->worldImpact, &s);
        segComputePointInto(*(const NxSegment*)&capsule, hit->worldNormal, s);
        hit->worldNormal = nxVecMinus(hit->worldImpact, hit->worldNormal);
        f32 m = PxFastSqrt(hit->worldNormal.x * hit->worldNormal.x + hit->worldNormal.y * hit->worldNormal.y +
                            hit->worldNormal.z * hit->worldNormal.z);
        if (m) {
            const f32 il = 1.0f / m;
            hit->worldNormal.x *= il;
            hit->worldNormal.y *= il;
            hit->worldNormal.z *= il;
        }
    }
    if (hintFlags & 0x80) {
        hit->flags |= 0x80;
        hit->materialIndex = self->mMaterialIndex;
    }
    return true;
}

// a sphere / a box against the capsule shape
extern "C" bool checkOverlapSphere__12CapsuleShapeCFRC8NxSphere(CapsuleShapeCore* self, const NxSphere* sphere)
{
    NxCapsule capsule;
    capsuleWorldCapsule(self, &capsule);
    return intersectSphereCapsule(*sphere, capsule);
}

extern "C" bool checkOverlapOBB__12CapsuleShapeCFRC5NxBox(CapsuleShapeCore* self, const NxBox* box)
{
    NxCapsule capsule;
    capsuleWorldCapsule(self, &capsule);
    return intersectBoxCapsule(*box, capsule);
}

// an axis-aligned box against the capsule shape (the bounds' centre and extents, the identity)
extern "C" bool checkOverlapAABB__12CapsuleShapeCFRC9NxBounds3(CapsuleShapeCore* self, const NxBounds3* bounds)
{
    NxCapsule capsule;
    capsuleWorldCapsule(self, &capsule);
    NxBox box;
    // NxBounds3::getCenter / getExtents (HeightFieldShape.cpp's inlines)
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
    return intersectBoxCapsule(box, capsule);
}

// the capsule shape against a capsule
extern "C" bool checkOverlapCapsule__12CapsuleShapeCFRC9NxCapsule(CapsuleShapeCore* self, const NxCapsule* other)
{
    NxCapsule capsule;
    capsuleWorldCapsule(self, &capsule);
    return intersectCapsuleCapsule(capsule, *other);
}
extern "C" void shapeGetBoxDimensions(CapsuleShapeCore*) {}
extern "C" void shapeSetDimensions(CapsuleShapeCore*) {}

// the capsule shape's world capsule
extern "C" void getWorldCapsule__12CapsuleShapeCFR9NxCapsule(CapsuleShapeCore* self, NxCapsule* capsule)
{
    capsuleWorldCapsule(self, capsule);
}

extern "C" u32 getCapsuleFlags__12CapsuleShapeCFv(const CapsuleShapeCore* self)
{
    return self->mFlags;
}

extern "C" f32 getHeight__12CapsuleShapeCFv(const CapsuleShapeCore* self)
{
    return 2.0f * self->mHalfHeight;
}

extern "C" f32 capsuleShapeGetRadius(const CapsuleShapeCore* self)
{
    return self->mRadius;
}

extern "C" void setCapsuleFlags__12CapsuleShapeFUi(CapsuleShapeCore* self, u32 flags)
{
    self->mFlags = flags;
}
extern "C" void __opR5Shape__12CapsuleShapeFv(CapsuleShapeCore*) {}
extern "C" void getShape__12CapsuleShapeFv(CapsuleShapeCore*) {}
extern "C" void getShape__12CapsuleShapeCFv(CapsuleShapeCore*) {}

extern "C" const void* __vt__12CapsuleShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__12CapsuleShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3,
    (void*)raycast__12CapsuleShapeCFRC5NxRayfUiR12NxRaycastHitb, (void*)checkOverlapSphere__12CapsuleShapeCFRC8NxSphere, (void*)checkOverlapOBB__12CapsuleShapeCFRC5NxBox, (void*)checkOverlapAABB__12CapsuleShapeCFRC9NxBounds3, (void*)checkOverlapCapsule__12CapsuleShapeCFRC9NxCapsule,
    (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton, (void*)getCCDSkeleton__5ShapeCFv, (void*)shapeSetDimensions,
    (void*)shapeGetBoxDimensions, (void*)setRadius__12CapsuleShapeFf, (void*)setHeight__12CapsuleShapeFf, (void*)capsuleShapeGetRadius,
    (void*)getHeight__12CapsuleShapeCFv, (void*)getCapsuleFlags__12CapsuleShapeCFv,
    (void*)setCapsuleFlags__12CapsuleShapeFUi, (void*)getWorldCapsule__12CapsuleShapeCFR9NxCapsule, (void*)shapeGetPlaneEquation, (void*)shapeSetPlaneEquation,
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
    (void*)shapeMoveToCompound, (void*)__dt__12CapsuleShapeFv, (void*)capsuleShapeVisualize, (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b,
    (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv, (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv,
    (void*)getAbsPose__5ShapeCFv, (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__12CapsuleShapeCFR9NxBounds3, (void*)computeWorldBounds__12CapsuleShapeCFR9NxBounds3,
    (void*)computeLocalSphere__12CapsuleShapeCFR8NxSphere, (void*)getShape__12CapsuleShapeFv, (void*)getShape__12CapsuleShapeCFv, (void*)__opR5Shape__12CapsuleShapeFv, 0,
};
