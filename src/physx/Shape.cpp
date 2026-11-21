// Shape.cpp: the shape base: the pruning callbacks, construction, release, the group, the shape-to-actor pose, the CCD
// skeleton, the broad phase updates.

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

// ---- the shape base's members ----

extern "C" int compoundShapeExistsShapeWithCCDSkeleton(CompoundShape* compound); // whether another of the compound's shapes keeps a CCD skeleton
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* pose, int flag);

// The shape description as the constructor reads it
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

// The pruning callbacks (the shape's bounds / sphere)
extern void* gPrunableUserMatrixCallback;
extern void* gPrunableUserSphereCallback;
extern void* gPrunableUserAABBCallback;
extern "C" void __ct__Q26Opcode8PrunableFv(void* self); // Opcode::Prunable::Prunable
extern "C" void* __vt__5Shape[]; // the shape base's table (the destructor below stores it by hand)

// The rotation of a unit quaternion
static inline void shapeRotation(NxMat33& rotation, const NxQuat& q)
{
    f32 x = q.x;
    f32 y = q.y;
    f32 z = q.z;
    f32 w = q.w;
    rotation.m[0][0] = 1.0f - 2.0f * (y * y) - 2.0f * (z * z);
    rotation.m[0][1] = 2.0f * (x * y) - 2.0f * (w * z);
    rotation.m[0][2] = 2.0f * (x * z) + 2.0f * (w * y);
    rotation.m[1][0] = 2.0f * (x * y) + 2.0f * (w * z);
    rotation.m[1][1] = 1.0f - 2.0f * (x * x) - 2.0f * (z * z);
    rotation.m[1][2] = 2.0f * (y * z) - 2.0f * (w * x);
    rotation.m[2][0] = 2.0f * (x * z) - 2.0f * (w * y);
    rotation.m[2][1] = 2.0f * (y * z) + 2.0f * (w * x);
    rotation.m[2][2] = 1.0f - 2.0f * (x * x) - 2.0f * (y * y);
}

// The identity pose, the translation zeroed first (NxMat34(true)'s order) or after
static inline void shapeIdentityT(NxMat34& m)
{
    m.translation.x = m.translation.y = m.translation.z = 0.0f;
    m.rotation.m[0][0] = 1.0f;
    m.rotation.m[0][1] = 0.0f;
    m.rotation.m[0][2] = 0.0f;
    m.rotation.m[1][0] = 0.0f;
    m.rotation.m[1][1] = 1.0f;
    m.rotation.m[1][2] = 0.0f;
    m.rotation.m[2][0] = 0.0f;
    m.rotation.m[2][1] = 0.0f;
    m.rotation.m[2][2] = 1.0f;
}

static inline void shapeIdentityR(NxMat34& m)
{
    m.rotation.m[0][0] = 1.0f;
    m.rotation.m[0][1] = 0.0f;
    m.rotation.m[0][2] = 0.0f;
    m.rotation.m[1][0] = 0.0f;
    m.rotation.m[1][1] = 1.0f;
    m.rotation.m[1][2] = 0.0f;
    m.rotation.m[2][0] = 0.0f;
    m.rotation.m[2][1] = 0.0f;
    m.rotation.m[2][2] = 1.0f;
    m.translation.x = m.translation.y = m.translation.z = 0.0f;
}

#include "physx/OpcodePruner.h"

extern "C" void removeActor__10BroadPhaseFR5Shape(BroadPhase* object, Shape* shape); // Articulation

extern "C" void sceneRemoveShapeReferences(Scene* self, Shape* shape);

// The sphere shape's members
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag); // the shape base's destructor

// The base's members that call the compound, the scene and the body
extern "C" void removeShape__13CompoundShapeFR5Shape(CompoundShape* compound, Shape& shape);
extern "C" void setShape__4BodyFP5Shape(Body* self, Shape* shape);
extern "C" int sceneRemoveShapeFromBroadPhase(Scene* scene, Shape* shape); // the scene's shape removal

// The broad phase's view the shape base adds itself to: an ICE container of shapes.
struct BroadPhaseShapes {
  u8 pad_00[0x6C];
  IceCore::ContainerSizeT mDirtyShapes;
};

// The rotation of a unit quaternion (NxMat33::fromQuat)
static inline void fromQuat(NxMat33& m, const NxQuat& q)
{
    const f32 w = q.w;
    const f32 x = q.x;
    const f32 y = q.y;
    const f32 z = q.z;
    m.m[0][0] = 1.0f - y * y * 2.0f - z * z * 2.0f;
    m.m[0][1] = x * y * 2.0f - w * z * 2.0f;
    m.m[0][2] = x * z * 2.0f + w * y * 2.0f;
    m.m[1][0] = x * y * 2.0f + w * z * 2.0f;
    m.m[1][1] = 1.0f - x * x * 2.0f - z * z * 2.0f;
    m.m[1][2] = y * z * 2.0f - w * x * 2.0f;
    m.m[2][0] = x * z * 2.0f - w * y * 2.0f;
    m.m[2][1] = y * z * 2.0f + w * x * 2.0f;
    m.m[2][2] = 1.0f - x * x * 2.0f - y * y * 2.0f;
}
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" void shapeRemoveFromScene(Shape* shape);

// ---- the scene's queries on the broad phase's pruning engine: the overlaps, the cull, the ray casts ----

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

extern "C" void shapeSetGroupNonvirtual(Shape* self, u32 group);
extern "C" bool shapeCheckOverlapSphere(Shape*, NxSphere*);
extern "C" bool shapeCheckOverlapAABB(Shape*, NxBounds3*);
extern "C" bool shapeCheckOverlapOBB(Shape*, NxBox*);
extern "C" bool shapeCheckOverlapCapsule(Shape*, NxCapsule*);

// the pruning objects' user callbacks (their user data is the shape): the world bounds,
// the local sphere, no matrix
extern "C" void gAABBCallback(void* user, NxBounds3& box)
{
    ((Shape*)user)->computeWorldBounds(&box);
}

extern "C" void gSphereCallback(void* user, NxSphere& sphere)
{
    ((Shape*)user)->computeWorldSphere(&sphere);
}

extern "C" void* gMatrixCallback(void*)
{
    return 0;
}

// the shape base's constructor:
// the three identity poses, the bounds emptied, the pruning object (its user data the shape), the description's
// members, the group, the local pose, the pruning callbacks; the actor told it has a shape (bit 0x100)
Shape::Shape(const NvShapeDesc& shapeDesc, Scene* scene, unsigned int id)
{
    const CoreShapeDesc& desc = (const CoreShapeDesc&)shapeDesc;
    Shape* self = this;
    self->mCompound = desc.compound;
    self->mPrevPoseStamp = 0;
    shapeIdentityT(self->mAbsPose);
    shapeIdentityT(self->mPreviousAbsPose);
    shapeIdentityT(self->mLocalPose);
    self->mNpShape = desc.npShape;
    self->mNxShape = desc.nxShape;
    self->mActorInterface = desc.actorInterface;
    self->mBoundsMin.x = 3.402823466e+38f;
    self->mBoundsMin.y = 3.402823466e+38f;
    self->mBoundsMin.z = 3.402823466e+38f;
    self->mBoundsMax.x = NX_MIN_REAL;
    self->mBoundsMax.y = NX_MIN_REAL;
    self->mBoundsMax.z = NX_MIN_REAL;
    self->mBroadPhase = 0;
    __ct__Q26Opcode8PrunableFv(self->mPrunable);
    self->mBody = desc.actor;
    self->mScene = scene;
    self->mType = 0x7FFFFFFF;
    self->mId = id;
    self->mGroup = 0;
    self->mActorGroup = desc.actorGroup;
    self->mMaterialIndex = desc.materialIndex;
    self->mUpdateFlags = 0xE;
    self->mShapeFlags = desc.shapeFlags;
    self->mSkinWidth = desc.skinWidth;
    self->mCCDSkeleton = desc.ccdSkeleton;
    shapeSetGroupNonvirtual(self, desc.group);
    self->mGroupsMask = desc.groupsMask;
    gPrunableUserAABBCallback = (void*)gAABBCallback;
    gPrunableUserSphereCallback = (void*)gSphereCallback;
    gPrunableUserMatrixCallback = (void*)gMatrixCallback;
    *(Shape**)self->mPrunable = self;
    shapeIdentityR(self->mAbsPose);
    self->mLocalPose.translation = desc.position;
    shapeRotation(self->mLocalPose.rotation, desc.orientation);
    shapeIdentityR(self->mPreviousAbsPose);
    self->mPrevPoseStamp = scene->mTimeStamp - 1;
    if (self->mBody && self->mCCDSkeleton) {
        self->mBody->mInternalFlags |= 0x100;
    }
}

// the shape base's destructor: its table back, the scene told, the shape out of the
// scene's queue and broad phase and its id returned, the pruning object destroyed; the SDK's allocator's free
// under the flag
extern "C" Shape* __dt__5ShapeFv(Shape* self, int flag)
{
    if (self) {
        *(void**)self = __vt__5Shape;
        self->mScene->mInternalFlags |= 2;
        shapeRemoveFromScene(self);
        sceneRemoveShapeReferences(self->mScene, self);
        ((Opcode::Prunable*)self->mPrunable)->Opcode::Prunable::~Prunable();
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// the CCD skeleton cleared, the shape out of its compound or its scene and body, then deleted
extern "C" void shapeRelease(Shape* self)
{
    self->setCCDSkeleton(0);
    if (self->mCompound) {
        removeShape__13CompoundShapeFR5Shape(self->mCompound, *self);
    } else {
        sceneRemoveShapeFromBroadPhase(self->mScene, self);
        if (self->mBody) {
            setShape__4BodyFP5Shape(self->mBody, 0);
        }
    }
    delete self;
}

// the shape out of the scene's queue and its broad phase, under the scene's lock
extern "C" void shapeRemoveFromScene(Shape* self)
{
    self->mScene->lockQueries();
    while (self->mScene->mDirtyShapes.Delete((unsigned long)self)) {
    }
    if (self->mBroadPhase) {
        removeActor__10BroadPhaseFR5Shape((BroadPhase*)self->mBroadPhase, self);
        self->mBroadPhase = 0;
    }
    self->mScene->unlockQueries();
}

// the collision group (below 32) and its mask bit
extern "C" void shapeSetGroupNonvirtual(Shape* self, u32 group)
{
    if (group >= 32) {
        PxReportError(1, "Shape.cpp", 207, 0, "group ID must be < 32!");
    } else {
        self->mGroup = group;
    }
    *(u32*)&self->mPrunable[0x24] = 1 << self->mGroup;
}

// the local position
extern "C" void shapeGetShape2ActorP(NxVec3* result, Shape* self)
{
    *result = self->mLocalPose.translation;
}

// the local orientation as a quaternion
extern "C" void shapeGetShape2ActorQ(NxQuat* result, Shape* self)
{
    nxMatToQuat(*result, self->mLocalPose.rotation);
}

// the local position, then the world pose (the actor's, else the identity)
extern "C" void shapeSetShape2ActorP(Shape* self, const NxVec3* position)
{
    self->mLocalPose.translation = *position;
    NxMat34 identity;
    if (self->mBody) {
        NxMat34 pose = self->mBody->getGlobalPose();
        self->setAbsPose(&pose, 1);
    } else {
        identity.translation.z = 0.0f;
        identity.translation.y = 0.0f;
        identity.translation.x = 0.0f;
        identity.rotation.m[0][0] = 1.0f;
        identity.rotation.m[0][1] = 0.0f;
        identity.rotation.m[0][2] = 0.0f;
        identity.rotation.m[1][0] = 0.0f;
        identity.rotation.m[1][1] = 1.0f;
        identity.rotation.m[1][2] = 0.0f;
        identity.rotation.m[2][0] = 0.0f;
        identity.rotation.m[2][1] = 0.0f;
        identity.rotation.m[2][2] = 1.0f;
        self->setAbsPose(&identity, 1);
    }
}

// the local orientation, then the world pose (the actor's, else the identity)
extern "C" void shapeSetShape2ActorQ(Shape* self, const NxQuat* orientation)
{
    fromQuat(self->mLocalPose.rotation, *orientation);
    NxMat34 identity;
    if (self->mBody) {
        NxMat34 pose = self->mBody->getGlobalPose();
        self->setAbsPose(&pose, 1);
    } else {
        identity.rotation.m[0][0] = 1.0f;
        identity.translation.z = 0.0f;
        identity.translation.y = 0.0f;
        identity.translation.x = 0.0f;
        identity.rotation.m[0][1] = 0.0f;
        identity.rotation.m[0][2] = 0.0f;
        identity.rotation.m[1][0] = 0.0f;
        identity.rotation.m[1][1] = 1.0f;
        identity.rotation.m[1][2] = 0.0f;
        identity.rotation.m[2][0] = 0.0f;
        identity.rotation.m[2][1] = 0.0f;
        identity.rotation.m[2][2] = 1.0f;
        self->setAbsPose(&identity, 1);
    }
}

// the local pose (orientation and position), then the world pose (the actor's, else the identity)
extern "C" void shapeSetShape2ActorPQ(Shape* self, const NxVec3* position, const NxQuat* orientation)
{
    self->mLocalPose.translation = *position;
    fromQuat(self->mLocalPose.rotation, *orientation);
    NxMat34 identity;
    if (self->mBody) {
        NxMat34 pose = self->mBody->getGlobalPose();
        self->setAbsPose(&pose, 1);
    } else {
        identity.rotation.m[0][0] = 1.0f;
        identity.translation.z = 0.0f;
        identity.translation.y = 0.0f;
        identity.translation.x = 0.0f;
        identity.rotation.m[0][1] = 0.0f;
        identity.rotation.m[0][2] = 0.0f;
        identity.rotation.m[1][0] = 0.0f;
        identity.rotation.m[1][1] = 1.0f;
        identity.rotation.m[1][2] = 0.0f;
        identity.rotation.m[2][0] = 0.0f;
        identity.rotation.m[2][1] = 0.0f;
        identity.rotation.m[2][2] = 1.0f;
        self->setAbsPose(&identity, 1);
    }
}

// the CCD skeleton (the actor's flag 0x100 kept while one of its shapes has one),
// the material, the skin width
extern "C" void setCCDSkeleton__5ShapeFP13NvCCDSkeleton(Shape* self, int skeleton)
{
    Body* actor = self->mBody;
    self->mCCDSkeleton = skeleton;
    if (actor) {
        if (skeleton) {
            actor->mInternalFlags |= 0x100;
        } else if (!self->mCompound || !compoundShapeExistsShapeWithCCDSkeleton(self->mCompound)) {
            self->mBody->mInternalFlags &= ~0x100;
        }
    }
}

extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self)
{
    return self->mCCDSkeleton;
}

extern "C" void setMaterial__5ShapeFUs(Shape* self, u16 material)
{
    self->mMaterialIndex = material;
}

extern "C" void setSkinWidth__5ShapeFf(Shape* self, f32 width)
{
    self->mSkinWidth = width;
}

// a size change passed to the compound holding the shape, else the world pose refreshed and the actor's CCD radius
void Shape::sizeChangeNotify()
{
    if (mBody) {
        if (mCompound) {
            reinterpret_cast<Shape*>(mCompound)->sizeChangeNotify(); // the compound derives from the shape base (CompoundShape.h)
        } else {
            poseChangeNotify(1);
            NxSphere sphere;
            computeWorldSphere(&sphere);
            mBody->updateCCDRadius(&sphere);
        }
    }
}

// the shape queued once in its broad phase's list and in the scene's
extern "C" void updateBroadPhase__5ShapeFv(Shape* self)
{
    if (!(self->mUpdateFlags & 2)) {
        BroadPhaseShapes* broadPhase = (BroadPhaseShapes*)self->mBroadPhase;
        self->mUpdateFlags |= 2;
        if (broadPhase) {
            broadPhase->mDirtyShapes.Add((unsigned long)self);
        }
    }
    self->mUpdateFlags |= 8;
    reinterpret_cast<IceCore::ContainerSizeT*>(&self->mScene->mDirtyShapes)->Add((unsigned long)self); // ICE's container
}

// the world pose from the actor's
extern "C" void poseChangeNotify__5ShapeFb(Shape* self, int flag)
{
    NxMat34 pose = self->mBody->getGlobalPose();
    poseChangeNotify__5ShapeFRC7NxMat34b(self, &pose, flag);
}

// the world pose from the actor's (times the local pose); the previous pose kept once per scene step
// or reset; then the broad phase told when asked
extern "C" void poseChangeNotify__5ShapeFRC7NxMat34b(Shape* self, const NxMat34* actorPose, int notify)
{
    if (notify) {
        u32 step = self->mScene->mTimeStamp;
        if (step != (u32)self->mPrevPoseStamp) {
            self->mPreviousAbsPose = self->mAbsPose;
            self->mPrevPoseStamp = step;
        }
    }
    self->mAbsPose.multiply(*actorPose, self->mLocalPose);
    if (self->mUpdateFlags & 4) {
        self->mUpdateFlags &= ~4;
        self->mPreviousAbsPose = self->mAbsPose;
    }
    if (notify) {
        updateBroadPhase__5ShapeFv(self);
    }
}

// the actor's public flags
extern "C" void setActorPublicFlags__5ShapeFUi(Shape* self, int flags)
{
    self->mActorPublicFlags = flags;
}

extern "C" void setActorGroup__5ShapeFUs(Shape* self, u16 group)
{
    self->mActorGroup = group;
}

extern "C" void visualize__5ShapeCFRQ212NxFoundation15DebugRenderable(Shape*) {}

extern "C" Body* getNvBody__5ShapeCFv(const Shape* self)
{
    return self->mBody;
}

extern "C" void* __vt__5Shape[] = {
    0, 0, (void*)shapeRelease, (void*)getType__5ShapeCFv, (void*)getNvBody__5ShapeCFv, (void*)shapeGetNpShape,
    (void*)getNxShapes__5ShapeFv, (void*)getNxShape__5ShapeFv, (void*)shapeGetNxActor, 0, (void*)setMaterial__5ShapeFUs,
    (void*)getMaterial__5ShapeCFv, (void*)shapeGetShape2ActorP, (void*)shapeGetShape2ActorQ, (void*)shapeSetShape2ActorP, (void*)shapeSetShape2ActorQ,
    (void*)shapeSetShape2ActorPQ, (void*)setFlags__5ShapeFUi, (void*)getFlags__5ShapeCFv, (void*)setSkinWidth__5ShapeFf,
    (void*)getSkinWidth__5ShapeCFv, (void*)shapeSetGroup, (void*)shapeGetGroup,
    (void*)setGroupsMask__5ShapeFRC12NxGroupsMask, (void*)getGroupsMask__5ShapeCFv,
    (void*)setActorPublicFlags__5ShapeFUi, (void*)setActorGroup__5ShapeFUs, (void*)shapeGetID, (void*)getWorldBounds__5ShapeCFR9NxBounds3, 0,
    (void*)shapeCheckOverlapSphere, (void*)shapeCheckOverlapOBB, (void*)shapeCheckOverlapAABB, (void*)shapeCheckOverlapCapsule,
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
    (void*)shapeGetNormalAtShapePoint, (void*)shapeGetSmoothNormalAtShapePoint, (void*)shapeGetNvShapesConst, (void*)shapeGetNvShapes, (void*)shapeGetNbShapes,
    (void*)shapeMoveToCompound, (void*)__dt__5ShapeFv, (void*)visualize__5ShapeCFRQ212NxFoundation15DebugRenderable, (void*)poseChangeNotify__5ShapeFb, (void*)poseChangeNotify__5ShapeFRC7NxMat34b,
    (void*)getFlag__5ShapeCF11NxShapeFlag, (void*)getCollisionGroup__5ShapeCFv, (void*)getActorPublicFlags__5ShapeCFv, (void*)isTrigger__5ShapeCFv,
    (void*)getAbsPose__5ShapeCFv, (void*)getPreviousAbsPose__5ShapeCFv, 0, 0, 0,
};
