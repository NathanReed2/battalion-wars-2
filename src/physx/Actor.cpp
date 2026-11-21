// Actor.cpp: the core actor's constructor and descriptor loading, the error reporter, the matrix helpers, the
// mass-property accumulator and the utility library's bodies.

#include "physx/NxQuatOps.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxVec3.h"
#include "physx/FoundationSDK.h"
#include "physx/NxUtilLibInterface.h"
#include "physx/Scene.h"
#include "physx/Actor.h"
#include "physx/Shape.h"
#include "physx/BodyState.h"
#include "physx/NvShapeDesc.h"
#include "physx/NxMatInline.h"
#include "physx/NpShapeDesc.h"
#include "physx/NpPlaneShape.h"
#include "physx/NpSphereShape.h"
#include "physx/NpBoxShape.h"
#include "physx/NpCapsuleShape.h"
#include "physx/NpHeightFieldShape.h"
#include "physx/NpHeightField.h"
#include "physx/NpScene.h"
#include "physx/MSLFabs.h"
#include "physx/NpPhysicsSDK.h"
#include "physx/NpActor.h"
#include "physx/Body.h"
#include "physx/NxActorDesc.h"
#include "physx/CoreBodyDesc.h"
#include "MSL/internal/va_list.h"

// a vector component, read through an inline
static inline f32 yOf(const NxVec3& v) { return v.y; }

// MSL's va_start (stdarg.h is not on the physx include path)
#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_end(ap) ((void)0)

extern NxFoundation::FoundationSDK* gPxFoundationSDK; // Box
extern const f32 gRayTriMinusEpsilon;      // -1e-6

extern "C" void* getNewActorId__7NpSceneFv(void* scene);                                                                                         // NpScene

// Observable
extern "C" bool PxBoxBoxOverlap(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);
extern "C" void PxLinePlaneIntersect(NxVec3*, NxVec3*, NpPlane*, f32*, NxVec3*);
extern "C" bool rayPlaneIntersect(NpRay*, NpPlane*, f32*, NxVec3*);
extern "C" bool PxRaySphereIntersect(const NxVec3*, const NxVec3*, f32, const NxVec3*, f32, f32*, NxVec3*);
extern "C" u32 PxRayCapsuleIntersect(NxVec3*, NxVec3*, NpCapsule*, f32*);

// The mass properties of a body: inertia tensor, centre of mass, mass. Roles from the box and sphere formulas
// and from scaling the tensor and the mass but not the centre.
// Also used by NpBoxShape, NpCapsuleShape, NpHeightFieldShape and NpScene.
struct InertiaTensorComputer {
    InertiaTensorComputer(int zero);
    ~InertiaTensorComputer();

  NxMat33 mInertia;
  NxVec3 mCenter;
  f32 mMass;
    f32 getMass() const { return mMass; } // the SDK's inline
};

// this unit, defined below
extern "C" void rotate(InertiaTensorComputer* self, const NxMat33* rotation);
extern "C" void PxTranslateMassProperties(InertiaTensorComputer* self, const NxVec3* offset);
extern "C" void PxAddMassProperties(InertiaTensorComputer* self, const InertiaTensorComputer* other);

// A sphere (the SDK's NxSphere): centre, radius
class NpSphere {
public:
  NxVec3 center;
  f32 radius;
};

extern "C" double sqrt(double); // MSL

// Integer view of a float member.
#define FLOAT_BITS(x) (*(int*)&(x))

// Product of the non-zero components (a zero component is skipped, not multiplied in).
static inline f32 nonZeroProduct(NxVec3* sides) {
    f32 product = 1.0f;
    if (FLOAT_BITS(sides->x)) {
        product *= sides->x;
    }
    if (FLOAT_BITS(sides->y)) {
        product *= sides->y;
    }
    if (FLOAT_BITS(sides->z)) {
        product *= sides->z;
    }
    return product;
}

Actor::Actor(NvScene* scene) {
    mpNpActor = 0;
    mpScene = scene;
    mpBody = 0;
    mpShape = 0;
    mForcedToSleepStamp = -1;
    mContactReportFlags = 0;
    mActor2World.translation.z = 0.0f;
    mActor2World.translation.y = 0.0f;
    mActor2World.translation.x = 0.0f;
    mActor2World.rotation.m[0][0] = 1.0f;
    mActor2World.rotation.m[0][1] = 0.0f;
    mActor2World.rotation.m[0][2] = 0.0f;
    mActor2World.rotation.m[1][0] = 0.0f;
    mActor2World.rotation.m[1][1] = 1.0f;
    mActor2World.rotation.m[1][2] = 0.0f;
    mActor2World.rotation.m[2][0] = 0.0f;
    mActor2World.rotation.m[2][1] = 0.0f;
    mActor2World.rotation.m[2][2] = 1.0f;
    mActorId = getNewActorId__7NpSceneFv(scene->getNxScene());
}

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // below
extern "C" NxMat33 PxCopyMat33(const InertiaTensorComputer* self); // below
extern "C" void PxScaleMat33(NxMat33* dst, const NxMat33& src, f32 scale); // below

extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // Observable: name table store
extern "C" void freeActorId(void* scene, void* id); // NpScene

Actor::~Actor()
{
    setName__12NpPhysicsSDKFPCvPCc(this, 0);
    freeActorId(mpScene->getNxScene(), mActorId);
    if (mpShape) {
        if (mpShape->getShapeType() == 9) {
            int n = mpShape->getNbShapes();
            Shape** shapes = mpShape->getNvShapes();
            while (n--) {
                delete (*shapes)->getNpShape();
                (*shapes)->release();
                shapes++;
            }
        } else {
            delete mpShape->getNpShape();
        }
        mpShape->release();
    }
    if (mpBody) {
        mpBody->release();
    }
}

extern "C" void* memset(void* dst, int c, u32 n);
extern "C" NxMat34 actorGetGlobalPose(Actor* actor);   // below
extern "C" f32 PxFastSqrt(f32 x);                                  // IceContainer: the square root
extern NpPhysicsSDK* gNpPhysicsSDK;                                   // NpPhysicsSDK.cpp: the SDK object

// NxVec3::isZero: the three words against 0
static inline bool isZero(const NxVec3& v)
{
    if (*(const u32*)&v.x != 0 || *(const u32*)&v.y != 0 || *(const u32*)&v.z != 0) {
        return false;
    }
    return true;
}

// The shapes of a descriptor: one is the actor's shape; several go into a compound made first (as createShape's)
#define CREATE_SHAPES_FROM_DESCS(shapes, count)                                                                        \
    if (count > 1) {                                                                                                   \
        NvShapeDesc record;                                                                                         \
        memset(&record, 0, sizeof(record));                                                                            \
        record.shapeType = 9;                                                                                             \
        record.body = mpBody;                                                                                        \
        record.actorInterface = mpNpActor;                                                                                        \
        record.compound = 0;                                                                                             \
        record.nxShape = 0;                                                                                             \
        record.npShape = 0;                                                                                             \
        record.actorGroup = mGroup;                                                                                        \
        record.actorFlags = mPublicFlags;                                                                                        \
        record.localPosition.z = 0.0f;                                                                                        \
        record.localPosition.y = 0.0f;                                                                                        \
        record.localPosition.x = 0.0f;                                                                                        \
        record.localOrientation.x = 0.0f;                                                                                        \
        record.localOrientation.y = 0.0f;                                                                                        \
        record.localOrientation.z = 0.0f;                                                                                        \
        record.localOrientation.w = 1.0f;                                                                                        \
        record.shapeGroup = 0;                                                                                             \
        record.materialIndex = 0;                                                                                             \
        record.shapeFlags = 8;                                                                                             \
        record.skinWidth = 0.0f;                                                                                          \
        record.groupsMask.bits3 = 0;                                                                                      \
        record.groupsMask.bits2 = 0;                                                                                      \
        record.groupsMask.bits1 = 0;                                                                                      \
        record.groupsMask.bits0 = 0;                                                                                      \
        mpShape = mpScene->createShape(&record);                                                                              \
        while (count--) {                                                                                              \
            if (!createShapeFromDesc(*shapes++)) {                                                                     \
                return 0;                                                                                              \
            }                                                                                                          \
        }                                                                                                              \
    } else if (count == 1) {                                                                                           \
        mpShape = createShapeFromDesc(shapes[0]);                                                                       \
        if (!mpShape) {                                                                                                 \
            return 0;                                                                                                  \
        }                                                                                                              \
    }

extern "C" void PxReciprocalVec3(NxVec3* dst, const NxVec3& src); // below
extern "C" void scaleDensity(InertiaTensorComputer* self, f32 scale); // below
extern "C" void PxCenterMassProperties(InertiaTensorComputer* self); // below

// PxReciprocalVec3 by value
static inline NxVec3 reciprocal(const NxVec3& v)
{
    NxVec3 r;
    PxReciprocalVec3(&r, v);
    return r;
}

// The SDK's NxMath::sqr
static inline f32 sqr(f32 a)
{
    return a * a;
}

// loads the actor from its descriptor: the hardware scene's limits (one shape of a supported type), the
// pose, density, group, flags, user data and name; with a body descriptor the body the scene makes from its record;
// the shapes; without a mass frame the body's mass from the shapes. Returns 0 when a limit or a shape fails.
int Actor::loadDesc(const NxActorDesc* desc)
{
    if (mpScene->getSimType() == 1 && mpScene->getHwSceneType() == 0 && gNpPhysicsSDK->getHWVersion()) {
        u32 count = desc->shapes.mEnd - desc->shapes.mBegin;
        if (count > 1) {
            PxReportError(2, "Actor.cpp", 110, 0, "HW RB compounds not supported. createActor returns NULL.");
            return 0;
        }
        if (count == 0) {
            PxReportError(2, "Actor.cpp", 115, 0, "HW RB bodies without shapes not supported. createActor returns NULL.");
            return 0;
        }
        int type = desc->shapes.mBegin[0]->type;
        if (type != 2 && type != 1 && type != 3 && type != 5 && type != 0 && type != 6) {
            PxReportError(2, "Actor.cpp", 123, 0, "HW does not support specified shape. createActor returns NULL.");
            return 0;
        }
        if (desc->body && (type == 6 || type == 0)) {
            PxReportError(2, "Actor.cpp", 129, 0, "HW bodies cannot be meshes or planes. createActor returns NULL.");
            return 0;
        }
    }
    mActor2World = desc->globalPose;
    mDensity = desc->density;
    mGroup = desc->group;
    setPublicFlags_API(desc->flags);
    mpNpActor->NxActor::userData = desc->userData;
    setName__12NpPhysicsSDKFPCvPCc(this, desc->name);
    if (desc->body) {
        CoreBodyDesc record;
        NxMat34 pose = actorGetGlobalPose(this);
        nxMatToQuat(record.orientation, pose.rotation);
        record.position = pose.translation;
        record.linearVelocity = desc->body->linearVelocity;
        record.angularVelocity = desc->body->angularVelocity;
        record.wakeUpCounter = desc->body->wakeUpCounter;
        record.linearDamping = desc->body->linearDamping;
        record.angularDamping = desc->body->angularDamping;
        record.CCDMotionThreshold = desc->body->CCDMotionThreshold;
        if (desc->body->sleepLinearVelocity > 0.0f) {
            record.sleepLinVelSq = sqr(desc->body->sleepLinearVelocity);
        } else {
            record.sleepLinVelSq = gNpPhysicsSDK->getParameter(2);
        }
        if (desc->body->sleepAngularVelocity > 0.0f) {
            record.sleepAngVelSq = sqr(desc->body->sleepAngularVelocity);
        } else {
            record.sleepAngVelSq = gNpPhysicsSDK->getParameter(3);
        }
        if (desc->body->maxAngularVelocity > 0.0f) {
            record.maxAngVelSq = sqr(desc->body->maxAngularVelocity);
        } else {
            record.maxAngVelSq = gNpPhysicsSDK->getParameter(7);
            record.maxAngVelSq *= record.maxAngVelSq;
        }
        record.solverIterationCount = desc->body->solverIterationCount;
        record.flags = desc->body->flags;
        if (isZero(desc->body->massSpaceInertia)) {
            record.massPosition.z = 0.0f;
            record.massPosition.y = 0.0f;
            record.massPosition.x = 0.0f;
            record.massOrientation.x = 0.0f;
            record.massOrientation.y = 0.0f;
            record.massOrientation.z = 0.0f;
            record.massOrientation.w = 1.0f;
            record.inverseMass = 1.0f;
            record.inverseInertia.x = 1.0f;
            record.inverseInertia.y = 1.0f;
            record.inverseInertia.z = 1.0f;
        } else {
            record.massPosition = desc->body->massLocalPose.translation;
            nxMatToQuat(record.massOrientation, desc->body->massLocalPose.rotation);
            record.inverseMass = 1.0f / desc->body->mass;
            record.inverseInertia = reciprocal(desc->body->massSpaceInertia);
        }
        mpBody = mpScene->createBody(&record, 0);
    }
    switch (desc->type) {
    case 1: {
        u32 count = desc->shapes.mEnd - desc->shapes.mBegin;
        NpShapeDesc** shapes = desc->shapes.mBegin;
        CREATE_SHAPES_FROM_DESCS(shapes, count)
        break;
    }
    case 2: {
        u32 count = desc->shapes.mEnd - desc->shapes.mBegin;
        NpShapeDesc** shapes = desc->shapes.mBegin;
        CREATE_SHAPES_FROM_DESCS(shapes, count)
        break;
    }
    }
    if (desc->body && isZero(desc->body->massSpaceInertia)) {
        NxVec3 diagInertia;
        NxQuat orientation;
        f32 mass = desc->body->mass;
        NxMat34 massLocalPose(true);
        massLocalPose.translation = mpBody->getCMassLocalPosition();
        updateMassFromShapes(mDensity, &mass, &massLocalPose, &diagInertia, desc->flags & 4);
        mpBody->setInverseMass(1.0f / mass);
        mpBody->setInverseInertia(reciprocal(diagInertia));
        nxMatToQuat(orientation, massLocalPose.rotation);
        mpBody->setCMassLocalPose(&massLocalPose.translation, &orientation);
    }
    setPublicFlags_API(mPublicFlags);
    return 1;
}

// the island's error reporter: severity, __FILE__, line, a flag the output stream may set, message and its
// arguments go to the foundation object; 33 callers.
extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    gPxFoundationSDK->errorImpl(code, file, line, pFlag, fmt, args);
    va_end(args);
    return 0;
}

// the number of shapes (a compound's count, else one, none without a shape)
u32 Actor::getNbShapes()
{
    if (mpShape) {
        if (mpShape->getShapeType() == 9) {
            return mpShape->getNbShapes();
        }
        return 1;
    }
    return 0;
}

// the shape array (a compound's, else the shape member itself)
Shape** Actor::getShapes()
{
    if (mpShape) {
        if (mpShape->getShapeType() == 9) {
            return mpShape->getNvShapes();
        }
        return &mpShape;
    }
    return 0;
}

NxShapeInterface** Actor::getNxShapes() const
{
    if (mpShape) {
        return mpShape->getNxShapes();
    }
    return 0;
}

extern const char* kReentryCheckMessage; // NpPhysicsSDK.cpp: the reentry message
extern u32 gPxReentryFlag;         // NpPhysicsSDK.cpp: the reentry flag

// adds a shape made from a descriptor; the actor's second shape first turns the shape member into
// a compound holding the first one
Shape* Actor::createShape(NpShapeDesc* desc)
{
    if (gPxReentryFlag) {
        PxReportError(2, "Actor.cpp", 586, 0, (char*)kReentryCheckMessage);
        return 0;
    }
    gPxReentryFlag = 1;
    Shape* shape;
    if (mpShape) {
        if (mpShape->getShapeType() == 9) {
            shape = createShapeFromDesc(desc);
        } else {
            Shape* first = mpShape;
            NvShapeDesc record;
            memset(&record, 0, sizeof(record));
            record.shapeType = 9;
            record.body = mpBody;
            record.actorInterface = mpNpActor;
            record.compound = 0;
            record.nxShape = 0;
            record.npShape = 0;
            record.actorGroup = mGroup;
            record.actorFlags = mPublicFlags;
            record.localPosition.z = 0.0f;
            record.localPosition.y = 0.0f;
            record.localPosition.x = 0.0f;
            record.localOrientation.x = 0.0f;
            record.localOrientation.y = 0.0f;
            record.localOrientation.z = 0.0f;
            record.localOrientation.w = 1.0f;
            record.shapeGroup = 0;
            record.materialIndex = 0;
            record.shapeFlags = 8;
            record.skinWidth = 0.0f;
            record.groupsMask.bits3 = 0;
            record.groupsMask.bits2 = 0;
            record.groupsMask.bits1 = 0;
            record.groupsMask.bits0 = 0;
            mpShape = mpScene->createShape(&record);
            mpShape->moveToCompound(first);
            shape = createShapeFromDesc(desc);
        }
    } else {
        shape = createShapeFromDesc(desc);
        mpShape = shape;
    }
    setPublicFlags_API(mPublicFlags);
    gPxReentryFlag = 0;
    return shape;
}

// releases a shape (its interface object, then the core shape); the compound goes with its last shape
void Actor::releaseShape(Shape* shape)
{
    if (gPxReentryFlag) {
        PxReportError(2, "Actor.cpp", 650, 0, (char*)kReentryCheckMessage);
        return;
    }
    gPxReentryFlag = 1;
    if (mpShape) {
        if (mpShape->getShapeType() == 9) {
            mpShape->getNbShapes();
            delete shape->getNpShape();
            shape->release();
            if (mpShape->getNbShapes() == 0) {
                mpShape->release();
                mpShape = 0;
            }
        } else {
            delete shape->getNpShape();
            shape->release();
            mpShape = 0;
        }
    }
    gPxReentryFlag = 0;
}

void Actor::setPublicFlags_API(u32 flags)
{
    mPublicFlags = flags;
    if (mpShape) {
        mpShape->setActorPublicFlags(flags);
    }
}

extern "C" bool diagonalizeInertiaTensor(NxMat33* m, NxVec3* eigenvalues, NxMat33* eigenvectors); // Observable

// the actor's mass properties from its shapes (each but the trigger shapes, flags & 7, at its density or
// mass): 1 when a shape has none, 2 for no mass; else the centre (moved to massLocalPose's, or stored there) and the
// diagonalised tensor at the density, or at the total mass
// The masses through getMass.
int Actor::updateMassFromShapes(f32 density, f32* totalMass, NxMat34* massLocalPose, NxVec3* diagInertia,
                                int keepCenter)
{
    InertiaTensorComputer total(1);
    Shape** shapes = getShapes();
    u32 n = getNbShapes();
    while (n--) {
        if (!((*shapes)->getFlags() & 7)) {
            NpShapeCoreView* geometry = (*shapes)->getNpShape();
            InertiaTensorComputer it(1);
            if (!geometry->addTensorContribution(&it)) {
                return 1;
            }
            if (geometry->mMass <= 0.0f) {
                scaleDensity(&it, geometry->mDensity);
            } else {
                scaleDensity(&it, geometry->mMass / it.getMass());
            }
            PxAddMassProperties(&total, &it);
        }
        shapes++;
    }
    if (total.mMass <= 0.0f) {
        return 2;
    }
    if (keepCenter) {
        NxVec3 offset(-massLocalPose->translation.x, -massLocalPose->translation.y, -massLocalPose->translation.z);
        PxTranslateMassProperties(&total, &offset);
    } else {
        NxVec3 center = total.mCenter;
        massLocalPose->translation = center;
        PxCenterMassProperties(&total);
    }
    if (density > 0.0f) {
        if (*totalMass > 0.0f) {
            NxMat33 copy = PxCopyMat33(&total);
            NxMat33 scaled;
            PxScaleMat33(&scaled, copy, density);
            diagonalizeInertiaTensor(&scaled, diagInertia, &massLocalPose->rotation);
        } else {
            *totalMass = density * total.mMass;
            NxMat33 copy = PxCopyMat33(&total);
            NxMat33 scaled;
            PxScaleMat33(&scaled, copy, density);
            diagonalizeInertiaTensor(&scaled, diagInertia, &massLocalPose->rotation);
        }
    } else {
        f32 scale = *totalMass / total.getMass();
        NxMat33 copy = PxCopyMat33(&total);
        NxMat33 scaled;
        PxScaleMat33(&scaled, copy, scale);
        diagonalizeInertiaTensor(&scaled, diagInertia, &massLocalPose->rotation);
    }
    return 0;
}

// The rest of a new shape after its constructor: the core shape the scene makes from the record, the actor, the
// descriptor; the scene's pair of words when it loads, else neither stays
#define CREATE_NP_SHAPE(np, setCore)                                                                                   \
    Shape* core = mpScene->createShape(&record);                                                                     \
    if (!core) {                                                                                                       \
        delete np;                                                                                                     \
        break;                                                                                                         \
    }                                                                                                                  \
    np->setCore(core);                                                                                                 \
    np->setActor(mpNpActor);                                                                                              \
    if (!np->loadDesc(desc)) {                                                                                         \
        delete np;                                                                                                     \
        core->release();                                                                                                 \
        core = 0;                                                                                                      \
    } else {                                                                                                           \
        np->NpShape::mApiLock = mpScene->getNxScene()->ReadWriteMutex::mApiLock;                                                  \
        np->NpShape::mWriteLock = mpScene->getNxScene()->ReadWriteMutex::mWriteLock;                                                  \
    }                                                                                                                  \
    shape = core;

extern "C" {

// the accumulated inertia tensor, by value
NxMat33 PxCopyMat33(const InertiaTensorComputer* self) {
    return self->mInertia;
}

// matrix times scalar
void PxScaleMat33(NxMat33* dst, const NxMat33& src, f32 scale) {
    f32 m22, m21, m20, m12, m11, m10, m02, m01, m00;
    m00 = src.m[0][0] * scale;
    m01 = src.m[0][1] * scale;
    m02 = src.m[0][2] * scale;
    m10 = src.m[1][0] * scale;
    m11 = src.m[1][1] * scale;
    m12 = src.m[1][2] * scale;
    m20 = src.m[2][0] * scale;
    m21 = src.m[2][1] * scale;
    m22 = src.m[2][2] * scale;
    dst->m[0][0] = m00;
    dst->m[0][1] = m01;
    dst->m[0][2] = m02;
    dst->m[1][0] = m10;
    dst->m[1][1] = m11;
    dst->m[1][2] = m12;
    dst->m[2][0] = m20;
    dst->m[2][1] = m21;
    dst->m[2][2] = m22;
}

}

// a shape of the actor from a descriptor: the core shape record (the pose relative to the body, or the
// world pose without one), then the shape object of the descriptor's type and its core shape
Shape* Actor::createShapeFromDesc(const NpShapeDesc* desc)
{
    Shape* shape = 0;
    NvShapeDesc record;
    memset(&record, 0, sizeof(record));
    record.shapeType = desc->type;
    record.body = mpBody;
    record.actorInterface = mpNpActor;
    record.compound = mpShape;
    if (mpBody) {
        record.localPosition = desc->localPose.translation;
        NxQuat orientation;
        nxMatToQuat(orientation, desc->localPose.rotation);
        record.localOrientation.x = orientation.x;
        record.localOrientation.y = orientation.y;
        record.localOrientation.z = orientation.z;
        record.localOrientation.w = orientation.w;
    } else {
        NxMat34 pose = PxMultiplyMat34(mActor2World, desc->localPose);
        record.localPosition = pose.translation;
        NxQuat orientation;
        nxMatToQuat(orientation, pose.rotation);
        record.localOrientation.x = orientation.x;
        record.localOrientation.y = orientation.y;
        record.localOrientation.z = orientation.z;
        record.localOrientation.w = orientation.w;
    }
    record.shapeGroup = desc->group;
    record.actorGroup = mGroup;
    record.materialIndex = desc->materialIndex;
    record.shapeFlags = desc->shapeFlags;
    record.actorFlags = mPublicFlags;
    f32 skinWidth;
    if (desc->skinWidth == -1.0f) {
        skinWidth = gNpPhysicsSDK->getParameter(1);
    } else {
        skinWidth = desc->skinWidth;
    }
    record.skinWidth = skinWidth;
    NxCCDSkeleton* skeleton = 0;
    if (desc->ccdSkeleton) {
        skeleton = desc->ccdSkeleton;
        record.ccdSkeleton = skeleton->mCore;
    }
    record.groupsMask = desc->groupsMask;
    switch (desc->type) {
    case 0: {
        NpPlaneShape* np = new (0x2F) NpPlaneShape;
        if (!np) {
            break;
        }
        record.nxShape = np;
        record.npShape = static_cast<NpShape*>(np);
        record.paramX = desc->paramX;
        record.paramY = desc->paramY;
        record.paramZ = desc->paramZ;
        record.paramW = -desc->paramW;
        CREATE_NP_SHAPE(np, setNvShape)
        break;
    }
    case 1: {
        NpSphereShape* np = new (0x30) NpSphereShape;
        if (!np) {
            break;
        }
        record.nxShape = np;
        record.npShape = static_cast<NpShape*>(np);
        record.paramX = desc->paramX;
        CREATE_NP_SHAPE(np, setNvShape)
        break;
    }
    case 2: {
        NpBoxShape* np = new (0x31) NpBoxShape;
        if (!np) {
            break;
        }
        record.nxShape = np;
        record.npShape = static_cast<NpShape*>(np);
        record.paramX = desc->paramX;
        record.paramY = desc->paramY;
        record.paramZ = desc->paramZ;
        CREATE_NP_SHAPE(np, setNvShape)
        break;
    }
    case 3: {
        NpCapsuleShape* np = new (0x32) NpCapsuleShape;
        if (!np) {
            break;
        }
        record.nxShape = np;
        record.npShape = static_cast<NpShape*>(np);
        record.capsuleFlags = desc->capsuleFlags;
        record.paramY = desc->paramY;
        record.paramX = desc->paramX;
        CREATE_NP_SHAPE(np, setNvShape)
        break;
    }
    case 7: {
        NpHeightFieldShape* np = new (0x35) NpHeightFieldShape;
        if (!np) {
            break;
        }
        record.nxShape = np;
        record.npShape = static_cast<NpShape*>(np);
        NpHeightField* field = desc->heightField;
        HeightField* heightField = field->mCoreHeightField;
        field->mInstanceCount++;
        record.heightField = heightField;
        record.paramY = desc->paramY;
        record.paramZ = desc->paramZ;
        record.paramW = desc->paramW;
        record.materialIndexHighBits = desc->materialIndexHighBits;
        record.holeMaterial = desc->holeMaterial;
        record.meshFlags = desc->meshFlags;
        CREATE_NP_SHAPE(np, setNvShape)
        break;
    }
    }
    if (shape && skeleton) {
        skeleton->mUseCount++;
    }
    return shape;
}

// the product of two poses (a * b, the SDK's NxMat34::operator*: an identity, then NxMat34::multiply)
extern "C" NxMat34 PxMultiplyMat34(const NxMat34& a, const NxMat34& b)
{
    NxMat34 result(true);
    result.multiply(a, b);
    return result;
}

void Actor::setGroup_API(u16 group)
{
    mGroup = group;
    if (mpShape) {
        mpShape->setActorGroup(group);
    }
}

// the actor's pose: its body's orientation and position, or the stored pose without a body
extern "C" NxMat34 actorGetGlobalPose(Actor* actor)
{
    if (actor->mpBody) {
        NxMat33 rotation;
        nxQuatToMat(rotation, actor->mpBody->getActorOrientation());
        return NxMat34(rotation, actor->mpBody->getActorPosition());
    }
    return actor->mActor2World;
}

// Component-wise product (the SDK's NxVec3::arrayMultiply: each member set in turn)
static inline NxVec3 vecMultiply(const NxVec3& a, const NxVec3& b)
{
    NxVec3 r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    r.z = a.z * b.z;
    return r;
}

// the body's kinetic energy: (|v|^2 / its inverse mass + w . (I w)) / 2, I the reciprocal of its mass-space
// inverse inertia
extern "C" f32 actorComputeKineticEnergy(Actor* actor)
{
    NxVec3 linear = actor->mpBody->getLinVel();
    NxVec3 angular = actor->mpBody->getAngVel();
    f32 energy = linear.x * linear.x + linear.y * linear.y + linear.z * linear.z;
    energy /= actor->mpBody->getInverseMass();
    energy += nxDot(vecMultiply(reciprocal(actor->mpBody->getInverseInertia()), angular), angular);
    return 0.5f * energy;
}

// a + b
static inline NxVec3 vecAddZyxDeclYxz(const NxVec3& a, const NxVec3& b)
{
    f32 y, x, z;
    z = a.z + b.z;
    y = a.y + b.y;
    x = a.x + b.x;
    return NxVec3(x, y, z);
}

// v * s
static inline NxVec3 vecScaleOrdered(const NxVec3& a, f32 s)
{
    f32 x = a.x * s;
    f32 y = a.y * s;
    f32 z = a.z * s;
    return NxVec3(x, y, z);
}

// v turned by a unit quaternion
static inline NxVec3 quatRot(const NxQuat& q, const NxVec3& v)
{
    NxVec3 qv(q.x, q.y, q.z);
    return nxVecScaled(nxVecPlus(nxVecPlus(nxVecScaled(v, q.w * q.w - 0.5f), nxVecScaled(nxCross(qv, v), q.w)), nxVecScaled(qv, nxDot(qv, v))),
                    2.0f);
}

// a point of the body's frame in world space (its orientation, then its position)
extern "C" NxVec3 actorLocalPointToGlobal(Actor* actor, const NxVec3& local)
{
    return nxVecPlus(quatRot(actor->mpBody->getActorOrientation(), local), actor->mpBody->getActorPosition());
}

// a direction of the body's frame in world space
extern "C" NxVec3 actorLocalVectorToGlobal(Actor* actor, const NxVec3& local)
{
    return quatRot(actor->mpBody->getActorOrientation(), local);
}

extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // below: the product

// the orientation of the body's mass frame in world space (its orientation times the mass frame's local one)
extern "C" NxMat33 actorGetGlobalMassOrientation(Actor* actor)
{
    NxMat33 orientation;
    nxQuatToMat(orientation, actor->mpBody->getActorOrientation());
    NxMat33 massOrientation;
    nxQuatToMat(massOrientation, actor->mpBody->getCMassLocalOrientation());
    return multiply(orientation, massOrientation);
}

// the matrix product first * second (the SDK's NxMat33::operator*: multiply into a named result)
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second)
{
    NxMat33 result;
    result.multiply(first, second);
    return result;
}

// the pose of the body's mass frame in world space (its pose times the mass frame's local pose)
extern "C" NxMat34 actorGetGlobalMassPose(Actor* actor)
{
    NxMat34 pose(true);
    nxQuatToMatXyzw(pose.rotation, actor->mpBody->getActorOrientation());
    pose.translation = actor->mpBody->getActorPosition();
    NxMat34 massPose(true);
    massPose.translation = actor->mpBody->getCMassLocalPosition();
    nxQuatToMatXyzw(massPose.rotation, actor->mpBody->getCMassLocalOrientation());
    return PxMultiplyMat34(pose, massPose);
}

// a - b
static inline NxVec3 vecSubYzxDeclXyz(const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    y = a.y - b.y;
    z = a.z - b.z;
    x = a.x - b.x;
    return NxVec3(x, y, z);
}

// a - b
static inline NxVec3 vecSubOrdered(const NxVec3& a, const NxVec3& b)
{
    f32 x = a.x - b.x;
    f32 y = a.y - b.y;
    f32 z = a.z - b.z;
    return NxVec3(x, y, z);
}

// moves the body so that its mass frame has the world pose massPose
extern "C" void actorSetGlobalMassPose(Actor* actor, const NxMat34* massPose)
{
    NxMat34 pose(true);
    NxMat34 massLocal(true);
    massLocal.translation = actor->mpBody->getCMassLocalPosition();
    nxQuatToMatXyzw(massLocal.rotation, actor->mpBody->getCMassLocalOrientation());
    pose.multiplyInverseRTRight(*massPose, massLocal);
    NxQuat orientation;
    nxMatToQuat(orientation, pose.rotation);
    actor->mpBody->setActorPose(&pose.translation, &orientation);
}

// component-wise reciprocal
extern "C" void PxReciprocalVec3(NxVec3* dst, const NxVec3& src) {
    f32 z = 1.0f / src.z;
    f32 y = 1.0f / src.y;
    f32 x = 1.0f / src.x;
    dst->z = z;
    dst->y = y;
    dst->x = x;
}

// moves the actor's shapes with it to pose (before the stored pose changes): each
// shape keeps its pose in the actor's frame (local; global is its world pose)
extern "C" void actorMoveShapes(Actor* actor, const NxMat34* pose)
{
    NxMat34 local(true);
    NxMat34 global(true);
    Shape* shape = actor->mpShape;
    if (shape) {
        if (shape->getShapeType() == 9) {
            int n = shape->getNbShapes();
            Shape** shapes = shape->getNvShapes();
            while (n--) {
                NxVec3 position = (*shapes)->getLocalPosition();
                global.translation = position;
                NxQuat rotation = (*shapes)->getLocalOrientation();
                nxQuatToMatXyzw(global.rotation, rotation);
                nxMultiplyInverseRTLeft(local, actor->getActor2World(), global);
                NxMat34 moved = PxMultiplyMat34(*pose, local);
                NxQuat orientation;
                nxMatToQuat(orientation, moved.rotation);
                (*shapes)->setLocalPose(&moved.translation, &orientation);
                shapes++;
            }
        } else {
            NxVec3 position = shape->getLocalPosition();
            global.translation = position;
            NxQuat rotation = shape->getLocalOrientation();
            nxQuatToMatXyzw(global.rotation, rotation);
            nxMultiplyInverseRTLeft(local, actor->getActor2World(), global);
            NxMat34 moved = PxMultiplyMat34(*pose, local);
            NxQuat orientation;
            nxMatToQuat(orientation, moved.rotation);
            shape->setLocalPose(&moved.translation, &orientation);
        }
    }
}

// unless the actor is held asleep, raises the body's wake counter to at least 0.4
void Actor::wakeUp()
{
    if (!isForcedToSleep()) {
        if (mpBody->getSleepTimer() < 0.39999998f) {
            mpBody->setSleepTimer(0.39999998f);
        }
    }
}

// holds the actor asleep (the scene's current step) or releases it (the step before)
extern "C" void actorSetForcedToSleep(Actor* actor, int asleep)
{
    u32 step = actor->mpScene->getNxScene()->mSimulationCount;
    actor->mForcedToSleepStamp = asleep ? step : step - 1;
}

// the scene's current step
static inline u32 sceneStep(NpScene* scene)
{
    return scene->mSimulationCount;
}

// whether the actor is held asleep (its stamp is the scene's current step)
int Actor::isForcedToSleep()
{
    return sceneStep(mpScene->getNxScene()) == mForcedToSleepStamp;
}

extern "C" {

// the utility library's mass and inertia functions
f32 NpComputeSphereMass(f32 radius, f32 density) {
    return density * (radius * (4.1887903f * radius * radius));
}

f32 NpComputeSphereDensity(f32 radius, f32 mass) {
    return mass / (radius * (4.1887903f * radius * radius));
}

f32 PxBoxMassFromDensity(NxVec3* sides, f32 density) {
    f32 volume = nonZeroProduct(sides);
    return density * volume;
}

f32 PxBoxDensityFromMass(NxVec3* sides, f32 mass) {
    f32 volume = nonZeroProduct(sides);
    return mass / volume;
}

f32 PxEllipsoidMassFromDensity(NxVec3* semiAxes, f32 density) {
    f32 volume = nonZeroProduct(semiAxes);
    return density * (4.1887903f * volume);
}

f32 PxEllipsoidDensityFromMass(NxVec3* semiAxes, f32 mass) {
    f32 volume = nonZeroProduct(semiAxes);
    return mass / (4.1887903f * volume);
}

f32 NpComputeCylinderMass(f32 radius, f32 halfHeight, f32 density) {
    return density * ((2.0f * halfHeight) * (radius * (3.1415927f * radius)));
}

f32 NpComputeCylinderDensity(f32 radius, f32 halfHeight, f32 mass) {
    return mass / ((2.0f * halfHeight) * (radius * (3.1415927f * radius)));
}

f32 NpComputeConeMass(f32 radius, f32 height, f32 density) {
    f32 base = radius * (3.1415927f * radius);
    f64 absHeight = __fabs(height);
    f32 h = absHeight;
    return density * (base * h / 3.0f);
}

f32 NpComputeConeDensity(f32 radius, f32 height, f32 mass) {
    f32 base = radius * (3.1415927f * radius);
    f64 absHeight = __fabs(height);
    f32 h = absHeight;
    return mass / (base * h / 3.0f);
}

// inertia tensor diagonal of a box of mass `mass` and side lengths x, y, z
void NpComputeBoxInertiaTensor(NxVec3* out, f32 mass, f32 x, f32 y, f32 z) {
    f32 k = mass / 12.0f;
    out->x = k * (y * y + z * z);
    out->y = k * (x * x + z * z);
    out->z = k * (x * x + y * y);
}

// inertia tensor diagonal of a sphere (solid 0.4 m r^2, thinShell 2/3 m r^2)
void NpComputeSphereInertiaTensor(NxVec3* out, int thinShell, f32 mass, f32 radius) {
    out->x = radius * (mass * radius);
    if (thinShell) {
        out->x *= 0.6666667f;
    } else {
        out->x *= 0.4f;
    }
    out->y = out->x;
    out->z = out->x;
}

// the mass-property accumulator
void PxClearMassProperties(InertiaTensorComputer* self);

}

InertiaTensorComputer::InertiaTensorComputer(int zero) {
    if (zero) {
        PxClearMassProperties(this);
    }
}

InertiaTensorComputer::~InertiaTensorComputer() {
}

extern "C" {

// everything zero
void PxClearMassProperties(InertiaTensorComputer* self) {
    self->mMass = 0.0f;
    self->mInertia.m[0][0] = 0.0f;
    self->mInertia.m[0][1] = 0.0f;
    self->mInertia.m[0][2] = 0.0f;
    self->mInertia.m[1][0] = 0.0f;
    self->mInertia.m[1][1] = 0.0f;
    self->mInertia.m[1][2] = 0.0f;
    self->mInertia.m[2][0] = 0.0f;
    self->mInertia.m[2][1] = 0.0f;
    self->mInertia.m[2][2] = 0.0f;
    self->mCenter.z = 0.0f;
    self->mCenter.y = 0.0f;
    self->mCenter.x = 0.0f;
}

// diagonal tensor, centre at the origin
void PxSetDiagonalMassProperties(InertiaTensorComputer* self, f32 mass, NxVec3* diagonal) {
    f32 z;
    f32 y;
    f32 zero;
    f32 x;
    zero = 0.0f;
    x = diagonal->x;
    y = diagonal->y;
    z = diagonal->z;
    self->mMass = mass;
    self->mInertia.m[0][0] = x;
    self->mInertia.m[0][1] = zero;
    self->mInertia.m[0][2] = zero;
    self->mInertia.m[1][0] = zero;
    self->mInertia.m[1][1] = y;
    self->mInertia.m[1][2] = zero;
    self->mInertia.m[2][0] = zero;
    self->mInertia.m[2][1] = zero;
    self->mInertia.m[2][2] = z;
    self->mCenter.z = zero;
    self->mCenter.y = zero;
    self->mCenter.x = zero;
}

// box of unit density from its half side lengths
// The SDK's setDiagonal(mass, NxVec3(y2 + z2, z2 + x2, x2 + y2) * k)
void PxBoxMassProperties(InertiaTensorComputer* self, NxVec3* halfSides) {
    f32 volume = nonZeroProduct(halfSides);
    volume = 8.0f * volume;
    f32 xx = halfSides->x * halfSides->x;
    f32 yy = halfSides->y * halfSides->y;
    f32 k = 0.33333334f * volume;
    f32 zz = halfSides->z * halfSides->z;
    NxVec3 diagonal = vecScaleOrdered(NxVec3(yy + zz, zz + xx, xx + yy), k);
    PxSetDiagonalMassProperties(self, volume, &diagonal);
}

// turns the properties by rotation: the tensor to R I R^T, the centre to R c
void rotate(InertiaTensorComputer* self, const NxMat33* rotation) {
    NxMat33 product = multiply(*rotation, self->mInertia);
    self->mInertia.multiplyTransposeRight(product, *rotation);
    rotation->multiply(self->mCenter, self->mCenter);
}

// Whether a vector is zero, by the words of its components (the SDK's NxVec3::isZero)
static inline bool isZeroVec(const NxVec3& v) {
    if (FLOAT_BITS(v.x) || FLOAT_BITS(v.y) || FLOAT_BITS(v.z)) {
        return false;
    }
    return true;
}

// The cross-product matrix of v (the SDK's NxMat33::star): m w = v x w
static inline void star(NxMat33& m, const NxVec3& v) {
    m.m[0][0] = 0.0f;
    m.m[0][1] = -v.z;
    m.m[0][2] = v.y;
    m.m[1][0] = v.z;
    m.m[1][1] = 0.0f;
    m.m[1][2] = -v.x;
    m.m[2][0] = -v.y;
    m.m[2][1] = v.x;
    m.m[2][2] = 0.0f;
}

// a += b (the SDK's NxMat33::operator+=)
static inline void addMat33(NxMat33& a, const NxMat33& b) {
    a.m[0][0] += b.m[0][0];
    a.m[0][1] += b.m[0][1];
    a.m[0][2] += b.m[0][2];
    a.m[1][0] += b.m[1][0];
    a.m[1][1] += b.m[1][1];
    a.m[1][2] += b.m[1][2];
    a.m[2][0] += b.m[2][0];
    a.m[2][1] += b.m[2][1];
    a.m[2][2] += b.m[2][2];
}

void PxSubtractMat33(NxMat33* dst, const NxMat33* a, const NxMat33* b); // below

// moves the properties by offset (the parallel axis theorem): the tensor gains m (c* c* - (c + t)* (c + t)*)
void PxTranslateMassProperties(InertiaTensorComputer* self, const NxVec3* offset) {
    if (!isZeroVec(*offset)) {
        NxMat33 t1;
        NxMat33 t2;
        star(t1, self->mCenter);
        NxVec3 sum = vecAddZyxDeclYxz(self->mCenter, *offset);
        if (isZeroVec(sum)) {
            NxMat33 square = multiply(t1, t1);
            NxMat33 scaled;
            PxScaleMat33(&scaled, square, self->mMass);
            addMat33(self->mInertia, scaled);
        } else {
            star(t2, sum);
            NxMat33 square1 = multiply(t1, t1);
            NxMat33 square2 = multiply(t2, t2);
            NxMat33 difference;
            PxSubtractMat33(&difference, &square1, &square2);
            NxMat33 scaled;
            PxScaleMat33(&scaled, difference, self->mMass);
            addMat33(self->mInertia, scaled);
        }
        self->mCenter.x += offset->x;
        self->mCenter.y += offset->y;
        self->mCenter.z += offset->z;
    }
}

// matrix difference
void PxSubtractMat33(NxMat33* dst, const NxMat33* a, const NxMat33* b) {
    f32 m22;
    f32 m21;
    f32 m20;
    f32 m12;
    f32 m11;
    f32 m10;
    f32 m02;
    f32 m01;
    f32 m00;
    m00 = a->m[0][0] - b->m[0][0];
    m01 = a->m[0][1] - b->m[0][1];
    m02 = a->m[0][2] - b->m[0][2];
    m10 = a->m[1][0] - b->m[1][0];
    m11 = a->m[1][1] - b->m[1][1];
    m12 = a->m[1][2] - b->m[1][2];
    m20 = a->m[2][0] - b->m[2][0];
    m21 = a->m[2][1] - b->m[2][1];
    m22 = a->m[2][2] - b->m[2][2];
    dst->m[0][0] = m00;
    dst->m[0][1] = m01;
    dst->m[0][2] = m02;
    dst->m[1][0] = m10;
    dst->m[1][1] = m11;
    dst->m[1][2] = m12;
    dst->m[2][0] = m20;
    dst->m[2][1] = m21;
    dst->m[2][2] = m22;
}

// place the properties by a pose (rotate, then move)
void PxApplyPoseToMassProperties(InertiaTensorComputer* self, NxMat34* pose) {
    rotate(self, &pose->rotation);
    PxTranslateMassProperties(self, &pose->translation);
}

void PxBoxMassPropertiesAtPose(InertiaTensorComputer* self, NxVec3* halfSides, NxMat34* pose) {
    PxBoxMassProperties(self, halfSides);
    if (pose) {
        PxApplyPoseToMassProperties(self, pose);
    }
}

// scale tensor and mass (not the centre)
void scaleDensity(InertiaTensorComputer* self, f32 scale) {
    self->mInertia.m[0][0] = self->mInertia.m[0][0] * scale;
    self->mInertia.m[0][1] = self->mInertia.m[0][1] * scale;
    self->mInertia.m[0][2] = self->mInertia.m[0][2] * scale;
    self->mInertia.m[1][0] = self->mInertia.m[1][0] * scale;
    self->mInertia.m[1][1] = self->mInertia.m[1][1] * scale;
    self->mInertia.m[1][2] = self->mInertia.m[1][2] * scale;
    self->mInertia.m[2][0] = self->mInertia.m[2][0] * scale;
    self->mInertia.m[2][1] = self->mInertia.m[2][1] * scale;
    self->mInertia.m[2][2] = self->mInertia.m[2][2] * scale;
    self->mMass = self->mMass * scale;
}

// v / f (the SDK's NxVec3::operator/: one reciprocal, three products)
static inline NxVec3 vecDiv(const NxVec3& v, f32 f) {
    f = 1.0f / f;
    return NxVec3(v.x * f, v.y * f, v.z * f);
}

// adds other's properties: the centre at the mass-weighted mean, the masses, the tensors (the SDK's
// InertiaTensorComputer::add)
void PxAddMassProperties(InertiaTensorComputer* self, const InertiaTensorComputer* other) {
    f32 totalMass = self->mMass + other->mMass;
    self->mCenter = vecDiv(nxVecPlus(nxVecScaled(self->mCenter, self->mMass), nxVecScaled(other->mCenter, other->mMass)), totalMass);
    self->mMass = totalMass;
    self->mInertia.m[0][0] += other->mInertia.m[0][0];
    self->mInertia.m[0][1] += other->mInertia.m[0][1];
    self->mInertia.m[0][2] += other->mInertia.m[0][2];
    self->mInertia.m[1][0] += other->mInertia.m[1][0];
    self->mInertia.m[1][1] += other->mInertia.m[1][1];
    self->mInertia.m[1][2] += other->mInertia.m[1][2];
    self->mInertia.m[2][0] += other->mInertia.m[2][0];
    self->mInertia.m[2][1] += other->mInertia.m[2][1];
    self->mInertia.m[2][2] += other->mInertia.m[2][2];
}

// adds a box of the given density and pose to `out`
void PxAddBoxMassProperties(InertiaTensorComputer* out, f32 density, NxVec3* halfSides, NxMat34* pose) {
    InertiaTensorComputer box(0);
    PxBoxMassPropertiesAtPose(&box, halfSides, pose);
    if (density != 1.0f) {
        scaleDensity(&box, density);
    }
    PxAddMassProperties(out, &box);
}

// move the centre to the origin
void PxCenterMassProperties(InertiaTensorComputer* self) {
    NxVec3 offset;
    f32 z = -self->mCenter.z;
    f32 y = -self->mCenter.y;
    f32 x = -self->mCenter.x;
    offset.x = x;
    offset.y = y;
    offset.z = z;
    PxTranslateMassProperties(self, &offset);
}

// sphere of unit density
void setSphere(InertiaTensorComputer* self, f32 radius) {
    f32 volume = radius * (4.1887903f * radius * radius);
    f32 inertia = 0.4f * (radius * (volume * radius));
    NxVec3 diagonal;
    diagonal.x = inertia;
    diagonal.y = inertia;
    diagonal.z = inertia;
    PxSetDiagonalMassProperties(self, volume, &diagonal);
}

void PxSphereMassPropertiesAtPose(InertiaTensorComputer* self, f32 radius, NxMat34* pose) {
    setSphere(self, radius);
    if (pose) {
        PxApplyPoseToMassProperties(self, pose);
    }
}

// adds a sphere of the given density and pose to `out`
void PxAddSphereMassProperties(InertiaTensorComputer* out, f32 density, f32 radius, NxMat34* pose) {
    InertiaTensorComputer sphere(0);
    PxSphereMassPropertiesAtPose(&sphere, radius, pose);
    if (density != 1.0f) {
        scaleDensity(&sphere, density);
    }
    PxAddMassProperties(out, &sphere);
}

// cylinder of unit density along axis 0 / 1 / 2 (x / y / z)
void setCylinder(InertiaTensorComputer* self, f32 radius, f32 halfHeight, int axis) {
    f32 volume = (2.0f * halfHeight) * (radius * (3.1415927f * radius));
    f32 axial = volume * (radius * radius);
    axial *= 0.5f;
    f32 perpendicular = volume * ((3.0f * radius) * radius + (4.0f * halfHeight) * halfHeight) / 12.0f;
    switch (axis) {
    case 0: {
        NxVec3 diagonal;
        diagonal.x = axial;
        diagonal.y = perpendicular;
        diagonal.z = perpendicular;
        PxSetDiagonalMassProperties(self, volume, &diagonal);
        break;
    }
    case 1: {
        NxVec3 diagonal;
        diagonal.x = perpendicular;
        diagonal.y = axial;
        diagonal.z = perpendicular;
        PxSetDiagonalMassProperties(self, volume, &diagonal);
        break;
    }
    default: {
        NxVec3 diagonal;
        diagonal.x = perpendicular;
        diagonal.y = perpendicular;
        diagonal.z = axial;
        PxSetDiagonalMassProperties(self, volume, &diagonal);
        break;
    }
    }
}

void PxCylinderMassPropertiesAtPose(InertiaTensorComputer* self, f32 radius, f32 halfHeight, int axis, NxMat34* pose) {
    setCylinder(self, radius, halfHeight, axis);
    if (pose) {
        PxApplyPoseToMassProperties(self, pose);
    }
}

// adds a cylinder of the given density and pose to `out`
void PxAddCylinderMassProperties(InertiaTensorComputer* out, f32 density, f32 radius, f32 halfHeight, int axis, NxMat34* pose) {
    InertiaTensorComputer cylinder(0);
    PxCylinderMassPropertiesAtPose(&cylinder, radius, halfHeight, axis, pose);
    if (density != 1.0f) {
        scaleDensity(&cylinder, density);
    }
    PxAddMassProperties(out, &cylinder);
}

// utility library functions that forward to a larger function
bool NpBoxBoxIntersect(NxVec3* a, NxVec3* b, NxMat33* c, NxVec3* d, NxVec3* e, NxMat33* f, int g) {
    return PxBoxBoxOverlap(a, b, c, d, e, f, g);
}

// the separating axis of two oriented boxes (half sizes, centre, rotation of 0, then of 1; the rotation columns
// are the axes; the SDK's NxSeparatingAxis): the separations along the 3 + 3 face axes and, when fullTest is set, the 9
// edge cross products; 0 when none separates (overlap), else 1 + the index of the largest
// The axes as the columns of each rotation; every test is ra, rb, t with the half sizes read through operator[].
u32 PxSeparatingAxis(const NxVec3* extents0, const NxVec3* center0, const NxMat33* rotation0, const NxVec3* extents1,
                const NxVec3* center1, const NxMat33* rotation1, int fullTest) {
    NxVec3 axis0[3];
    NxVec3 axis1[3];
    axis0[0].x = rotation0->m[0][0];
    axis0[0].y = rotation0->m[1][0];
    axis0[0].z = rotation0->m[2][0];
    axis0[1].x = rotation0->m[0][1];
    axis0[1].y = rotation0->m[1][1];
    axis0[1].z = rotation0->m[2][1];
    axis0[2].x = rotation0->m[0][2];
    axis0[2].y = rotation0->m[1][2];
    axis0[2].z = rotation0->m[2][2];
    axis1[0].x = rotation1->m[0][0];
    axis1[0].y = rotation1->m[1][0];
    axis1[0].z = rotation1->m[2][0];
    axis1[1].x = rotation1->m[0][1];
    axis1[1].y = rotation1->m[1][1];
    axis1[1].z = rotation1->m[2][1];
    axis1[2].x = rotation1->m[0][2];
    axis1[2].y = rotation1->m[1][2];
    axis1[2].z = rotation1->m[2][2];
    f32 R[3][3];
    f32 separation[15];
    NxVec3 d = nxVecMinus(*center1, *center0);
    NxVec3 tA(nxDot(d, axis0[0]), nxDot(d, axis0[1]), nxDot(d, axis0[2]));
    for (NxU32 i = 0; i < 3; i++) {
        for (NxU32 j = 0; j < 3; j++) {
            R[i][j] = nxDot(axis0[i], axis1[j]);
        }
    }
    f32* sep = separation;
    f32 ra;
    f32 rb;
    f32 t;
    for (NxU32 i = 0; i < 3; i++) {
        ra = (*extents0)[i];
        rb = (*extents1)[0] * NxMath::abs(R[i][0]) + (*extents1)[1] * NxMath::abs(R[i][1]) + (*extents1)[2] * NxMath::abs(R[i][2]);
        t = NxMath::abs(tA[i]);
        *sep++ = t - ra - rb;
    }
    for (NxU32 j = 0; j < 3; j++) {
        ra = (*extents0)[0] * NxMath::abs(R[0][j]) + (*extents0)[1] * NxMath::abs(R[1][j]) + (*extents0)[2] * NxMath::abs(R[2][j]);
        rb = (*extents1)[j];
        t = NxMath::abs(R[0][j] * tA[0] + R[1][j] * tA[1] + R[2][j] * tA[2]);
        *sep++ = t - ra - rb;
    }
    if (fullTest) {
        ra = (*extents0)[1] * NxMath::abs(R[2][0]) + (*extents0)[2] * NxMath::abs(R[1][0]);
        rb = (*extents1)[1] * NxMath::abs(R[0][2]) + (*extents1)[2] * NxMath::abs(R[0][1]);
        t = NxMath::abs(R[1][0] * tA.z - R[2][0] * tA.y);
        sep[0] = t - ra - rb;
        ra = (*extents0)[1] * NxMath::abs(R[2][1]) + (*extents0)[2] * NxMath::abs(R[1][1]);
        rb = (*extents1)[0] * NxMath::abs(R[0][2]) + (*extents1)[2] * NxMath::abs(R[0][0]);
        t = NxMath::abs(R[1][1] * tA.z - R[2][1] * tA.y);
        sep[1] = t - ra - rb;
        ra = (*extents0)[1] * NxMath::abs(R[2][2]) + (*extents0)[2] * NxMath::abs(R[1][2]);
        rb = (*extents1)[0] * NxMath::abs(R[0][1]) + (*extents1)[1] * NxMath::abs(R[0][0]);
        t = NxMath::abs(R[1][2] * tA.z - R[2][2] * tA.y);
        sep[2] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[2][0]) + (*extents0)[2] * NxMath::abs(R[0][0]);
        rb = (*extents1)[1] * NxMath::abs(R[1][2]) + (*extents1)[2] * NxMath::abs(R[1][1]);
        t = NxMath::abs(R[2][0] * tA.x - R[0][0] * tA.z);
        sep[3] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[2][1]) + (*extents0)[2] * NxMath::abs(R[0][1]);
        rb = (*extents1)[0] * NxMath::abs(R[1][2]) + (*extents1)[2] * NxMath::abs(R[1][0]);
        t = NxMath::abs(R[2][1] * tA.x - R[0][1] * tA.z);
        sep[4] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[2][2]) + (*extents0)[2] * NxMath::abs(R[0][2]);
        rb = (*extents1)[0] * NxMath::abs(R[1][1]) + (*extents1)[1] * NxMath::abs(R[1][0]);
        t = NxMath::abs(R[2][2] * tA.x - R[0][2] * tA.z);
        sep[5] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[1][0]) + (*extents0)[1] * NxMath::abs(R[0][0]);
        rb = (*extents1)[1] * NxMath::abs(R[2][2]) + (*extents1)[2] * NxMath::abs(R[2][1]);
        t = NxMath::abs(R[0][0] * tA.y - R[1][0] * tA.x);
        sep[6] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[1][1]) + (*extents0)[1] * NxMath::abs(R[0][1]);
        rb = (*extents1)[0] * NxMath::abs(R[2][2]) + (*extents1)[2] * NxMath::abs(R[2][0]);
        t = NxMath::abs(R[0][1] * tA.y - R[1][1] * tA.x);
        sep[7] = t - ra - rb;
        ra = (*extents0)[0] * NxMath::abs(R[1][2]) + (*extents0)[1] * NxMath::abs(R[0][2]);
        rb = (*extents1)[0] * NxMath::abs(R[2][1]) + (*extents1)[1] * NxMath::abs(R[2][0]);
        t = NxMath::abs(R[0][2] * tA.y - R[1][2] * tA.x);
        sep[8] = t - ra - rb;
    }
    f32 largest = NX_MIN_REAL;
    int k;
    int axis = -1;
    for (k = 0; k < 15; k++) {
        if (separation[k] > largest) {
            largest = separation[k];
            axis = k;
        }
    }
    if (largest < 0.0f) {
        return 0;
    }
    return axis + 1;
}

void NpSegmentPlaneIntersect(NxVec3* a, NxVec3* b, NpPlane* plane, f32* t, NxVec3* hit) {
    PxLinePlaneIntersect(a, b, plane, t, hit);
}

bool NpRayPlaneIntersect(NpRay* ray, NpPlane* plane, f32* t, NxVec3* hit) {
    return rayPlaneIntersect(ray, plane, t, hit);
}

bool NpRaySphereIntersect(NxVec3* a, NxVec3* b, NxVec3* c, f32* t, NxVec3* hit, f32 f1, f32 f2) {
    return PxRaySphereIntersect(a, b, f1, c, f2, t, hit);
}

// a - b
static inline NxVec3 vecSubZyx(const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z - b.z;
    y = a.y - b.y;
    x = a.x - b.x;
    return NxVec3(x, y, z);
}

// a ray (orig, dir) against the triangle vert0 vert1 vert2 (the SDK's NxRayTriIntersect, Moller-Trumbore): on a
// hit *t along the ray and the barycentric *u, *v; cull refuses the triangles facing away (a negative determinant)
bool PxRayTriIntersect(const NxVec3* orig, const NxVec3* dir, const NxVec3* vert0, const NxVec3* vert1,
                       const NxVec3* vert2, f32* t, f32* u, f32* v, bool cull) {
    NxVec3 edge1 = vecSubZyx(*vert1, *vert0);
    NxVec3 edge2 = nxVecMinus(*vert2, *vert0);
    NxVec3 pvec = nxCross(*dir, edge2);
    f32 det = nxDot(edge1, pvec);
    if (cull) {
        if (det < 0.000001f) {
            return false;
        }
        NxVec3 tvec = nxVecMinus(*orig, *vert0);
        *u = nxDot(tvec, pvec);
        if (FLOAT_BITS(*u) & 0x80000000 || *u > det) {
            return false;
        }
        NxVec3 qvec = nxCross(tvec, edge1);
        *v = nxDot(*dir, qvec);
        if (FLOAT_BITS(*v) & 0x80000000 || *u + *v > det) {
            return false;
        }
        *t = nxDot(edge2, qvec);
        f32 inverse = 1.0f / det;
        *t *= inverse;
        *u *= inverse;
        *v *= inverse;
    } else {
        if (det > gRayTriMinusEpsilon && det < 0.000001f) {
            return false;
        }
        f32 inverse = 1.0f / det;
        NxVec3 tvec = nxVecMinus(*orig, *vert0);
        *u = inverse * nxDot(tvec, pvec);
        if (FLOAT_BITS(*u) & 0x80000000 || *u > 1.0f) {
            return false;
        }
        NxVec3 qvec = nxCross(tvec, edge1);
        *v = inverse * nxDot(*dir, qvec);
        if (FLOAT_BITS(*v) & 0x80000000 || *u + *v > 1.0f) {
            return false;
        }
        *t = inverse * nxDot(edge2, qvec);
    }
    return true;
}

u32 NpRayCapsuleIntersect(NxVec3* a, NxVec3* b, NpCapsule* capsule, f32* t) {
    return PxRayCapsuleIntersect(a, b, capsule, t);
}

// The roots r1, r2 of a x^2 + b x + c (the SDK's quadratic formula); false without real roots
static inline bool quadraticRoots(f32 a, f32 b, f32 c, f32& r1, f32& r2) {
    f32 q = b * b - 4.0f * a * c;
    if (q >= 0.0f) {
        f32 root = (f32)sqrt(q);
        f32 d = 1.0f / (2.0f * a);
        r1 = (-b + root) * d;
        r2 = (-b - root) * d;
        return true;
    }
    return false;
}

// Gomez's sphere sweep (SphereSphereSweep: radii, start and end centres; the [0, 1] test inside)
static inline bool sphereSphereSweep(f32 ra, const NxVec3& A0, const NxVec3& A1, f32 rb, const NxVec3& B0, const NxVec3& B1,
                                     f32& u0, f32& u1) {
    NxVec3 va = nxVecMinus(A1, A0);
    NxVec3 vb = nxVecMinus(B1, B0);
    NxVec3 AB = nxVecMinus(B0, A0);
    NxVec3 vab = nxVecMinus(vb, va);
    f32 rab = ra + rb;
    f32 a = nxDot(vab, vab);
    f32 b = 2.0f * nxDot(vab, AB);
    f32 c = nxDot(AB, AB) - rab * rab;
    if (nxDot(AB, AB) <= rab * rab) {
        return true;
    }
    if (quadraticRoots(a, b, c, u0, u1)) {
        if (u0 > u1) {
            f32 swap = u0;
            u0 = u1;
            u1 = swap;
        }
        if (u1 < 0.0f || u0 > 1.0f) {
            return false;
        }
        return true;
    }
    return false;
}

// whether two spheres moving by velocity0 / velocity1 over the step touch (the SDK's NxSweptSpheresIntersect):
// now, or at a time in [0, 1] (the roots of |ab + t vab| = r0 + r1)
bool PxSweptSpheresIntersect(NpSphere* sphere0, NxVec3* velocity0, NpSphere* sphere1, NxVec3* velocity1) {
    f32 u0;
    f32 u1;
    return sphereSphereSweep(sphere0->radius, sphere0->center, nxVecPlus(sphere0->center, *velocity0), sphere1->radius,
                             sphere1->center, nxVecPlus(sphere1->center, *velocity1), u0, u1);
}

} // extern "C"
