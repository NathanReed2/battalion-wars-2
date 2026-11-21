// CompoundShape.cpp: the compound shape.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// copy with the end bound first, through its own pointer
template <class T>
static inline void copyBack(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

template <class T>
static inline void destroy(T* first, T* last)
{
    while (first != last) {
        first->~T();
        first++;
    }
}

// append's form with the size and capacity through NxArray's members
template <class T, class A>
static inline void growSized(NxArray<T, A>& array, u32 capacity)
{
    if (array.capacity() < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyBack(block, array.mEnd, array.mBegin);
        destroy(array.mBegin, array.mEnd);
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = block + capacity;
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void appendSized(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        growSized(array, (array.size() + 1) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // Joint: the shape base's destructor

extern "C" Shape* __ct__5ShapeFRC11NvShapeDescP5SceneUi(void* self, const NvShapeDesc* desc,
                                                                         Scene* scene, u32 id); // Joint

// the SDK's defaults (NxWheelShapeDesc.h's NxTireFunctionDesc); its table
// follows the five floats (the floats are a base's); the constructor sets the defaults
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

// IceMaths::OBB's destructor

// ---- the compound shape's methods ----

extern "C" void poseChangeNotify__5ShapeFb(Shape* self, int flag);                        // Joint
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);   // Joint
extern "C" void setActorPublicFlags__5ShapeFUi(Shape* self, int flags);    // Joint
extern "C" void setActorGroup__5ShapeFUs(Shape* self, u16 group);          // Joint
extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self);               // Joint
extern "C" int sceneRemoveShapeFromBroadPhase(Scene* scene, Shape* shape);                     // Joint: the scene's shape removal
extern "C" void sceneAddSubShape(Scene* scene, Shape* shape, int dynamic);       // Joint: the broad phase's addition
extern "C" void addShape__13CompoundShapeFR5Shape(CompoundShapeCore* self, Shape& shape);

typedef NxArray<Shape*> CompoundChildren;
typedef NxArray<NxShapeInterface*> CompoundShapes;
extern "C" void PxSphereMerge(NxSphere* out, NxSphere* a, NxSphere* b); // Observable.cpp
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
extern "C" void shapeGetWorldCapsule(void*);
extern "C" void shapeSetCapsuleFlags(void*);
extern "C" void shapeSetHeight(void*);
extern "C" void shapeSetRadius(void*);
extern "C" int shapeIsPageInstanceMapped(void*);
extern "C" int shapeMapPageInstance(void*);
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
extern "C" int shapeGetCapsuleFlags(void*);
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
extern "C" f32 shapeGetHeight(void*);
extern "C" f32 shapeGetRadius(void*);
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
extern "C" int shapeGetNxActor(Shape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLateralTireForceFunction(const Shape* self);
extern "C" NxTireFunctionDesc shapeGetWheelLongitudalTireForceFunction(const Shape* self);
extern "C" void getWorldBounds__5ShapeCFR9NxBounds3(Shape* self, NxBounds3* bounds);
extern "C" CompoundShapeCore* __ct__13CompoundShapeFRC11NvShapeDescP5SceneUi(CompoundShapeCore* self, const NvShapeDesc* desc, Scene* scene, u32 id);
extern "C" CompoundShapeCore* __dt__13CompoundShapeFv(CompoundShapeCore* self, int flag);
extern "C" void moveToCompound__13CompoundShapeFR7NvShape(CompoundShapeCore* self, Shape* shape);
extern "C" void poseChangeNotify__13CompoundShapeFRC7NxMat34b(CompoundShapeCore* self, const NxMat34* pose, int flag);
extern "C" void poseChangeNotify__13CompoundShapeFb(CompoundShapeCore* self, int flag);
extern "C" void setActorPublicFlags__13CompoundShapeFUi(CompoundShapeCore* self, int flags);
extern "C" void setActorGroup__13CompoundShapeFUs(CompoundShapeCore* self, u16 group);
extern "C" bool compoundShapeExistsShapeWithCCDSkeleton(CompoundShapeCore* self);
extern "C" void computeWorldBounds__13CompoundShapeCFR9NxBounds3(CompoundShapeCore* self, NxBounds3* bounds);
extern "C" void computeLocalSphere__13CompoundShapeCFR8NxSphere(CompoundShapeCore* self, NxSphere* sphere);
extern "C" void computeLocalBounds__13CompoundShapeCFR9NxBounds3(CompoundShapeCore*, NxBounds3*);
extern "C" void compoundShapeVisualize(CompoundShapeCore*);
extern "C" bool raycast__13CompoundShapeCFRC5NxRayfUiR12NxRaycastHitb(CompoundShapeCore* self, NxRay* ray, u32 flags, NxRaycastHit* hit, int first, f32 maxDist);
extern "C" bool checkOverlapSphere__13CompoundShapeCFRC8NxSphere(CompoundShapeCore*, NxSphere*);
extern "C" bool checkOverlapOBB__13CompoundShapeCFRC5NxBox(CompoundShapeCore*, NxBox*);
extern "C" bool checkOverlapAABB__13CompoundShapeCFRC9NxBounds3(CompoundShapeCore*, NxBounds3*);
extern "C" bool checkOverlapCapsule__13CompoundShapeCFRC9NxCapsule(CompoundShapeCore*, NxCapsule*);
extern "C" void addShape__13CompoundShapeFR5Shape(CompoundShapeCore* self, Shape& shape);
extern "C" NxShapeInterface** getNxShapes__13CompoundShapeFv(CompoundShapeCore* self);
extern "C" Shape** getNvShapes__13CompoundShapeCFv(CompoundShapeCore* self);
extern "C" Shape** getNvShapes__13CompoundShapeFv(CompoundShapeCore* self);
extern "C" void __opR5Shape__13CompoundShapeFv(CompoundShapeCore*);
extern "C" void getShape__13CompoundShapeFv(CompoundShapeCore*);
extern "C" void getShape__13CompoundShapeCFv(CompoundShapeCore*);
extern "C" void computeWorldSphere__13CompoundShapeCFR8NxSphere(CompoundShapeCore* self, NxSphere* sphere);
extern "C" bool removeShape__13CompoundShapeFR5Shape(CompoundShapeCore* self, Shape& shape);
extern "C" u32 getNbShapes__13CompoundShapeCFv(const CompoundShapeCore* self);
extern "C" void shapeGetBoxDimensions(CapsuleShapeCore*);
extern "C" void shapeSetDimensions(CapsuleShapeCore*);

extern "C" const void* __vt__13CompoundShape[]; // the compound shape's table

// the compound shape's constructor: the shape base's, the table pointer, the two arrays empty,
// the type 9, no group (0xFFFF)
extern "C" CompoundShapeCore* __ct__13CompoundShapeFRC11NvShapeDescP5SceneUi(CompoundShapeCore* self, const NvShapeDesc* desc,
                                                                          Scene* scene, u32 id)
{
    __ct__5ShapeFRC11NvShapeDescP5SceneUi(self, desc, scene, id);
    ((const void**)self)[0] = __vt__13CompoundShape;
    self->mChildren.mBegin = 0;
    self->mChildren.mEnd = 0;
    self->mChildren.mCapacityEnd = 0;
    self->mShapes.mBegin = 0;
    self->mShapes.mEnd = 0;
    self->mShapes.mCapacityEnd = 0;
    self->mType = 9;
    self->mGroup = 0xFFFF;
    return self;
}

// the compound shape's deleting destructor (its two arrays, the shape base's, then the SDK allocator's free
// under the flag)
extern "C" CompoundShapeCore* __dt__13CompoundShapeFv(CompoundShapeCore* self, int flag)
{
    if (self) {
        self->mShapes.~CompoundShapes();
        self->mChildren.~CompoundChildren();
        __dt__5ShapeFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// a child added (out of the scene's broad phase, into the group, back into the broad phase with the
// group's body)
extern "C" void moveToCompound__13CompoundShapeFR7NvShape(CompoundShapeCore* self, Shape* shape)
{
    sceneRemoveShapeFromBroadPhase(self->mScene, shape);
    addShape__13CompoundShapeFR5Shape(self, *shape);
    shape->mCompound = (CompoundShape*)self;
    sceneAddSubShape(self->mScene, shape, self->mBody != 0);
}

// the pose change to each child, then to the group
extern "C" void poseChangeNotify__13CompoundShapeFRC7NxMat34b(CompoundShapeCore* self, const NxMat34* pose, int flag)
{
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        poseChangeNotify__5ShapeFRC7NxMat34b(*child++, pose, flag);
    }
    poseChangeNotify__5ShapeFRC7NxMat34b(self, pose, flag);
}

// the same to each child, then to the group
extern "C" void poseChangeNotify__13CompoundShapeFb(CompoundShapeCore* self, int flag)
{
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        poseChangeNotify__5ShapeFb(*child++, flag);
    }
    poseChangeNotify__5ShapeFb(self, flag);
}

extern "C" void setActorPublicFlags__13CompoundShapeFUi(CompoundShapeCore* self, int flags)
{
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        setActorPublicFlags__5ShapeFUi(*child++, flags);
    }
    setActorPublicFlags__5ShapeFUi(self, flags);
}

extern "C" void setActorGroup__13CompoundShapeFUs(CompoundShapeCore* self, u16 group)
{
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        setActorGroup__5ShapeFUs(*child++, group);
    }
    setActorGroup__5ShapeFUs(self, group);
}

// whether any child has a CCD skeleton
extern "C" bool compoundShapeExistsShapeWithCCDSkeleton(CompoundShapeCore* self)
{
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        if (getCCDSkeleton__5ShapeCFv(*child++)) {
            return true;
        }
    }
    return false;
}

// the world bounds: empty, then each child's (brought up to date first) taken
extern "C" void computeWorldBounds__13CompoundShapeCFR9NxBounds3(CompoundShapeCore* self, NxBounds3* bounds)
{
    bounds->min.x = 3.402823466e+38f;
    bounds->min.y = 3.402823466e+38f;
    bounds->min.z = 3.402823466e+38f;
    bounds->max.x = NX_MIN_REAL;
    bounds->max.y = NX_MIN_REAL;
    bounds->max.z = NX_MIN_REAL;
    Shape* shape;
    int count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        shape = *child++;
        updateWorldBounds(shape);
        NxBounds3 b = *(const NxBounds3*)&shape->mBoundsMin;
        if (bounds->min.x > b.min.x) {
            bounds->min.x = b.min.x;
        }
        if (bounds->min.y > b.min.y) {
            bounds->min.y = b.min.y;
        }
        if (bounds->min.z > b.min.z) {
            bounds->min.z = b.min.z;
        }
        if (bounds->max.x < b.max.x) {
            bounds->max.x = b.max.x;
        }
        if (bounds->max.y < b.max.y) {
            bounds->max.y = b.max.y;
        }
        if (bounds->max.z < b.max.z) {
            bounds->max.z = b.max.z;
        }
    }
}

// the children's bounding spheres merged
extern "C" void computeWorldSphere__13CompoundShapeCFR8NxSphere(CompoundShapeCore* self, NxSphere* sphere)
{
    u32 count = self->getNbShapes();
    u32 total = count;
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        NxSphere childSphere;
        (*child++)->computeWorldSphere(&childSphere);
        if (count + 1 == total) {
            *sphere = childSphere;
        } else {
            PxSphereMerge(sphere, sphere, &childSphere);
        }
    }
}

// the local bounding sphere: each child's, its centre moved by the child's local pose, merged
extern "C" void computeLocalSphere__13CompoundShapeCFR8NxSphere(CompoundShapeCore* self, NxSphere* sphere)
{
    u32 count = self->getNbShapes();
    u32 total = count;
    Shape** child = self->mChildren.mBegin;
    while (count--) {
        Shape* shape = *child++;
        NxSphere childSphere;
        shape->computeLocalSphere(&childSphere);
        shape->mLocalPose.multiply(childSphere.center, childSphere.center);
        if (count + 1 == total) {
            *sphere = childSphere;
        } else {
            PxSphereMerge(sphere, sphere, &childSphere);
        }
    }
}

extern "C" void computeLocalBounds__13CompoundShapeCFR9NxBounds3(CompoundShapeCore*, NxBounds3*) {}
extern "C" void compoundShapeVisualize(CompoundShapeCore*) {}

// raycast: the ray against each child: the hit nearest the ray's origin kept; whether any child was hit
extern "C" bool raycast__13CompoundShapeCFRC5NxRayfUiR12NxRaycastHitb(CompoundShapeCore* self, NxRay* ray, u32 flags, NxRaycastHit* hit, int first, f32 maxDist)
{
    u32 count = self->getNbShapes();
    Shape** child = self->mChildren.mBegin;
    f32 best = 3.402823466e+38f;
    Shape* nearest = 0;
    while (count--) {
        Shape* shape = *child++;
        NxRaycastHit childHit;
        if (shape->raycast(ray, maxDist, flags, &childHit, first)) {
            f32 impactX = childHit.worldImpact.x;
            f32 impactY = childHit.worldImpact.y;
            NxVec3 d;
            d.x = impactX - ray->origin.x;
            d.y = impactY - ray->origin.y;
            d.z = childHit.worldImpact.z - ray->origin.z;
            f32 distSq = d.x * d.x + d.y * d.y + d.z * d.z;
            if (distSq < best) {
                best = distSq;
                nearest = shape;
                *hit = childHit;
            }
        }
    }
    return nearest != 0;
}

// no overlap of the group itself
extern "C" bool checkOverlapSphere__13CompoundShapeCFRC8NxSphere(CompoundShapeCore*, NxSphere*)
{
    return false;
}

extern "C" bool checkOverlapOBB__13CompoundShapeCFRC5NxBox(CompoundShapeCore*, NxBox*)
{
    return false;
}

extern "C" bool checkOverlapAABB__13CompoundShapeCFRC9NxBounds3(CompoundShapeCore*, NxBounds3*)
{
    return false;
}

extern "C" bool checkOverlapCapsule__13CompoundShapeCFRC9NxCapsule(CompoundShapeCore*, NxCapsule*)
{
    return false;
}

// a child added: the shape and its interface appended, its compound flag set
extern "C" void addShape__13CompoundShapeFR5Shape(CompoundShapeCore* self, Shape& shape)
{
    appendSized(self->mChildren, &shape);
    appendSized(self->mShapes, shape.getNxShape());
    shape.mUpdateFlags |= 1;
}

// a child removed (the last one moved into its place in both arrays); false when it is not a child
extern "C" bool removeShape__13CompoundShapeFR5Shape(CompoundShapeCore* self, Shape& shape)
{
    u32 count = self->getNbShapes();
    Shape** children = self->mChildren.mBegin;
    u32 i;
    for (i = 0; i < count; i++) {
        if (children[i] == &shape) {
            break;
        }
    }
    if (i == count) {
        return false;
    }
    if (i != self->mChildren.size() - 1) {
        self->mChildren[i] = self->mChildren.back();
        self->mShapes[i] = self->mShapes.back();
    }
    self->mChildren.popBack();
    self->mShapes.popBack();
    shape.mUpdateFlags &= ~1;
    self->sizeChangeNotify();
    return true;
}

// the children's world bounds
extern "C" NxShapeInterface** getNxShapes__13CompoundShapeFv(CompoundShapeCore* self)
{
    return self->mShapes.mBegin;
}

// the children
extern "C" Shape** getNvShapes__13CompoundShapeCFv(CompoundShapeCore* self)
{
    return self->mChildren.mBegin;
}

extern "C" Shape** getNvShapes__13CompoundShapeFv(CompoundShapeCore* self)
{
    return self->mChildren.mBegin;
}

// empty methods
extern "C" void __opR5Shape__13CompoundShapeFv(CompoundShapeCore*) {}
extern "C" void getShape__13CompoundShapeFv(CompoundShapeCore*) {}
extern "C" void getShape__13CompoundShapeCFv(CompoundShapeCore*) {}

extern "C" const void* __vt__13CompoundShape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__13CompoundShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, (void*)computeWorldSphere__13CompoundShapeCFR8NxSphere,
    (void*)setMaterial__5ShapeFUs, (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ,
    (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ, (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi,
    (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf, (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup,
    (void*)shapeGetGroup, (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__13CompoundShapeFUi, (void*)setActorGroup__13CompoundShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3, (void*)raycast__13CompoundShapeCFRC5NxRayfUiR12NxRaycastHitb,
    (void*)checkOverlapSphere__13CompoundShapeCFRC8NxSphere, (void*)checkOverlapOBB__13CompoundShapeCFRC5NxBox, (void*)checkOverlapAABB__13CompoundShapeCFRC9NxBounds3, (void*)checkOverlapCapsule__13CompoundShapeCFRC9NxCapsule,
    (void*)setCCDSkeleton__5ShapeFP13NvCCDSkeleton, (void*)getCCDSkeleton__5ShapeCFv, (void*)shapeSetDimensions,
    (void*)shapeGetBoxDimensions, (void*)shapeSetRadius, (void*)shapeSetHeight, (void*)shapeGetRadius, (void*)shapeGetHeight,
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
    (void*)shapeGetNormalAtShapePoint, (void*)shapeGetSmoothNormalAtShapePoint, (void*)getNvShapes__13CompoundShapeCFv, (void*)getNvShapes__13CompoundShapeFv,
    (void*)getNbShapes__13CompoundShapeCFv, (void*)moveToCompound__13CompoundShapeFR7NvShape, (void*)__dt__13CompoundShapeFv, (void*)compoundShapeVisualize,
    (void*)poseChangeNotify__13CompoundShapeFb, (void*)poseChangeNotify__13CompoundShapeFRC7NxMat34b, (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv,
    (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv, (void*)getAbsPose__5ShapeCFv,
    (void*)getPreviousAbsPose__5ShapeCFv, (void*)computeLocalBounds__13CompoundShapeCFR9NxBounds3, (void*)computeWorldBounds__13CompoundShapeCFR9NxBounds3, (void*)computeLocalSphere__13CompoundShapeCFR8NxSphere,
    (void*)getShape__13CompoundShapeFv, (void*)getShape__13CompoundShapeCFv, (void*)__opR5Shape__13CompoundShapeFv, 0,
};
