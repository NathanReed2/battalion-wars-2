// NpScene: the scene, its statistics and its worker threads.

#include "physx/NxQuatOps.h"
#include "physx/Joint.h"
#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxPlane.h"
#include "physx/NxRay.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpActor.h"
#include "physx/NpInternalThread.h"
#include "physx/NpShapeDesc.h"
#include "physx/NpJointDesc.h"
#include "physx/NxSceneDesc.h"
#include "physx/NxActorDesc.h"
#include "physx/NpMaterial.h"
#include "physx/NpPhysicsSDK.h"
#include "physx/NpPlaneShape.h"
#include "physx/NpRevoluteJoint.h"
#include "physx/NpD6Joint.h"
#include "physx/NvJointD6Desc.h"
#include "physx/NvJointRevoluteDesc.h"
#include "physx/NxMatInline.h"
#include "physx/NpScene.h"
#include "physx/NxShapeDesc.h"
#include "physx/NxCCDSkeleton.h"
#include "physx/NpSphereShape.h"
#include "physx/PhysicsThread.h"
#include "physx/BodyState.h"
#include "physx/Material.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "physx/NpSceneStats.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(const void* key);              // NpPhysicsSDK.cpp: name table lookup
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name);   // Observable: name table store

// Shape base (embedded in each shape), NpScene
extern "C" void setLocalPose__7NpShapeFRC7NxMat34(NpShape&, const NxMat34&);
extern "C" void setLocalPosition__7NpShapeFRC6NxVec3(NpShape&, NxVec3&);
extern "C" void setLocalOrientation__7NpShapeFRC7NxMat33(NpShape&, const NxMat33&);
extern "C" void setGlobalPose__7NpShapeFRC7NxMat34(NpShape&, const NxMat34&);
extern "C" void setGlobalPosition__7NpShapeFRC6NxVec3(NpShape&, const NxVec3&);
extern "C" void setGlobalOrientation__7NpShapeFRC7NxMat33(NpShape&, const NxMat33&);
extern "C" NxMat34 getLocalPose__7NpShapeCFv(const NpShape&);
extern "C" NxVec3 getLocalPosition__7NpShapeCFv(const NpShape&);
extern "C" NxMat33 getLocalOrientation__7NpShapeCFv(const NpShape&);
extern "C" NxMat34 getGlobalPose__7NpShapeCFv(const NpShape&); // below
extern "C" NxVec3 getGlobalPosition__7NpShapeCFv(const NpShape&); // below
extern "C" NxMat33 getGlobalOrientation__7NpShapeCFv(const NpShape&); // below
extern "C" void setCCDSkeleton(NpShape&, NxCCDSkeleton*);
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape&, NpShapeDesc&, u32 id);          // the common fields into a description
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape&, const NpShapeDesc*, u32* id);    // the common fields from a description
extern "C" NxMat34 npActorGetActor2World_API(NpActor* actor); // NpActor: the actor's pose
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product

// Joint base (embedded in each joint), NpJoint
extern "C" void getGlobalAxis__7NpJointCFR6NxVec3(const NpJoint&, NxVec3* result);
extern "C" void getGlobalAnchor__7NpJointCFR6NxVec3(NpJoint&, NxVec3* result);
extern "C" void setGlobalAnchor__7NpJointFRC6NxVec3(NpJoint&, const NxVec3&);
extern "C" void npJointSetGlobalAxis(NpJoint&, const NxVec3&);
extern "C" void setBreakable__7NpJointFff(NpJoint&, f32, f32);
extern "C" int addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(NpJoint&, NxVec3&, NxVec3&);
extern "C" NxScene* getNpScene__7NpJointFv(NpJoint&);
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC19NvJointRevoluteDesc(NpJoint&, const NpJointDesc&, NvJointDesc&, const void* typed); // the description load
extern "C" void saveToDesc__7NpJointFR11NxJointDescPv(NpJoint&, NpJointDesc&, u32 user);                            // the description save

// The array's size and capacity through accessors (NxArray size() / capacity())
template <class T, class A>
static inline u32 sizeOf(const NxArray<T, A>& array)
{
    return array.mEnd - array.mBegin;
}

template <class T, class A>
static inline u32 capacityOf(const NxArray<T, A>& array)
{
    return array.mBegin == 0 ? 0 : (u32)(array.mCapacityEnd - array.mBegin);
}

// The growth's other form (freeActorId): the copy with the end bound first, through its own pointer
// (as Joint's copyEndFirst / reserveB / pushBackB)
template <class T>
static inline void copyEndFirst(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

template <class T, class A>
static inline void reserveB(NxArray<T, A>& array, u32 capacity)
{
    if (capacityOf(array) < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyEndFirst(block, array.mEnd, array.mBegin);
        for (T* element = array.mBegin; element != array.mEnd; element++) {
            element->~T();
        }
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = block + capacity;
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void pushBackB(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        reserveB(array, (sizeOf(array) + 1) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}

// Counters of the scene: three (current, peak) pairs

NpSceneStats::NpSceneStats(NpScene* owner)
{
    mNumActors = 0;
    mMaxActors = 0;
    mNumBodies = 0;
    mMaxBodies = 0;
    mNumJoints = 0;
    mMaxJoints = 0;
    mScene = owner;
}

NpSceneStats::~NpSceneStats()
{
}

// The scene statistics record; readOut copies the counters into it
class NxSceneStats {
public:
  u8 pad_00[0x28];
  u32 numActors;
  u32 maxActors;
  u32 numDynamicActors;
  u32 maxDynamicActors;
  u8 pad_38[0x10];
  u32 numJoints;
  u32 maxJoints;
};

extern "C" void readOut(const NpSceneStats* counters, NxSceneStats* record)
{
    record->numActors = counters->mNumActors;
    record->maxActors = counters->mMaxActors;
    record->numDynamicActors = counters->mNumBodies;
    record->maxDynamicActors = counters->mMaxBodies;
    record->numJoints = counters->mNumJoints;
    record->maxJoints = counters->mMaxJoints;
}

extern "C" void incActors(NpSceneStats* counters)
{
    u32 count = counters->mNumActors + 1;
    counters->mNumActors = count;
    if (count > counters->mMaxActors) {
        counters->mMaxActors = count;
    }
}

extern "C" void decActors(NpSceneStats* counters)
{
    counters->mNumActors = counters->mNumActors - 1;
}

extern "C" void incBodies(NpSceneStats* counters)
{
    u32 count = counters->mNumBodies + 1;
    counters->mNumBodies = count;
    if (count > counters->mMaxBodies) {
        counters->mMaxBodies = count;
    }
}

extern "C" void npSceneStatsDecBodies(NpSceneStats* counters)
{
    counters->mNumBodies = counters->mNumBodies - 1;
}

extern "C" void incJoints(NpSceneStats* counters)
{
    u32 count = counters->mNumJoints + 1;
    counters->mNumJoints = count;
    if (count > counters->mMaxJoints) {
        counters->mMaxJoints = count;
    }
}

extern "C" void decJoints(NpSceneStats* counters)
{
    counters->mNumJoints = counters->mNumJoints - 1;
}

// The scene's two lock objects (the API lock the methods take, and a second): 4 bytes of the allocator's type 0x1F,
// built by the empty constructor (which returns the object)
extern "C" u32 __ct__7NxMutexFv(void* block); // NxMutex::NxMutex
static inline u32 newLock()
{
    u32 block = (u32)gPxAllocator->malloc(4, 0x1F);
    if (block) {
        block = __ct__7NxMutexFv((void*)block);
    }
    return block;
}

NpScene::NpScene()
    : mStats(this), mJointIterator(0), mEffectorIterator(0), mInternalWord0(0), mInternalWord1(0), mInternalWord2(0), mInternalWord3(0), mInternalWord4(0), mInternalWord5(0), mCoreScene(0),
      mPhysicsThread(0), mbSimulating(0), mMaterialCount(1), mSimulationCount(0), mNumSubSteps(0), mAccumulatedTime(0.0f), mSubStepRemainder(0.0f), mNbActorsUsed(0), mNbBodiesUsed(0), mNbJointsUsed(0),
      mNbContactPairs(0)
{
    mDesc.maxTimestep = 0.1f;
    mDesc.maxIter = 10;
    mDesc.timeStepMethod = 0;
    mDesc.userNotify = 0;
    mbHasLimits = 0;
    ReadWriteMutex::mApiLock = newLock();
    ReadWriteMutex::mWriteLock = newLock();
}

inline void NpScene::operator delete(void* block)
{
    gPxAllocator->free(block);
}

extern "C" void destroyInternalThreads__7NpSceneFv(NpScene* scene);           // NpScene, below: the workers
extern "C" void destroySceneThread(NpScene* scene);    // NpScene, below

// the joints of the core's two lists, the actors and the materials are deleted (each material's core material
// released first), then the core scene, the worker thread, the locks and the contact pages
NpScene::~NpScene()
{
    destroyInternalThreads__7NpSceneFv(this);
    if (mCoreScene) {
        NvJoint* next;
        NvJoint* joint = (NvJoint*)mCoreScene->getJointList();
        while (joint) {
            next = joint->getNextInScene();
            delete joint->getNpJoint();
            joint = next;
        }
        NvJoint* second = (NvJoint*)mCoreScene->getDeadJointList();
        while (second) {
            next = second->getNextInScene();
            delete second->getNpJoint();
            second = next;
        }
    }
    u32 count = mActors.size();
    NxActor** actors = mActors.mBegin;
    for (u32 i = 0; i < count; i++) {
        delete actors[i];
    }
    if (mCoreScene) {
        u32 iterator = 0;
        NxMaterial* materials[0x20];
        while ((count = mCoreScene->getMaterialArray(materials, 0x20, &iterator)) != 0) {
            for (u32 i = 0; i < count; i++) {
                NxMaterial* material = materials[i];
                mCoreScene->releaseMaterial(static_cast<NpMaterial*>(material)->mCoreMaterial);
                delete material;
                mMaterialCount--;
            }
        }
    }
    if (mCoreScene) {
        mCoreScene->release();
    }
    mCoreScene = 0;
    destroySceneThread(this);
    if (ReadWriteMutex::mApiLock) {
        delete (NxMutex*)ReadWriteMutex::mApiLock;
    }
    if (ReadWriteMutex::mWriteLock) {
        delete (NxMutex*)ReadWriteMutex::mWriteLock;
    }
    for (u32 i = 0; i < mContactPairPages.size(); i++) {
        if (mContactPairPages[i]) {
            gPxAllocator->free(mContactPairPages[i]);
            mContactPairPages[i] = 0;
        }
    }
}

// The scene's worker, the shape base, the sphere shape and the smallest Np base.

extern "C" void start__8NxThreadFv(NxThread*);        // FPU, empty: starts a worker
extern "C" void signalQuit__8NxThreadFv(NxThread*);        // FPU, empty
extern "C" bool waitForQuit__8NxThreadFv(NxThread*);        // FPU, returns true
extern "C" void reset__6NxSyncFv(u8*);                   // FPU, empty
extern "C" void set__6NxSyncFv(u8*);                   // FPU, empty
extern "C" bool wait__6NxSyncFUi(u8*, int);              // FPU, returns true
extern "C" bool quitIsSignalled__8NxThreadFv(NxThread*);        // FPU, returns true
extern "C" void quit__8NxThreadFv(NxThread*);        // FPU, empty
extern "C" void executeScene(NpScene* scene);  // NpScene, below
// takes the lock as its first argument
extern "C" bool lock__7NxMutexFv(u32 lock);
// an entry of the core scene's joint break list (next pointer first); handles each one
struct NvJointBreakEvent {
  NvJointBreakEvent* next;
  NvJoint* joint;   // a core joint
  f32 impulse;             // passed with the joint to the user notify
};
// The user notify the scene keeps (set by setUserNotify): calls its first method, and releases the joint when it
// answers true. Its class is the user's.
struct NpUserNotify {
    virtual bool onJointBreak(NxJoint*, f32) = 0;
};
extern u32 gPxReentryFlag; // NpPhysicsSDK.cpp: the reentry flag
// The core joints keep their Np joint as its NpJoint base, which follows the
// NxJoint interface (NpD6Joint / NpRevoluteJoint); converted without a null test.
static inline NxJoint* interfaceOf(NpJoint* joint)
{
    return (NxJoint*)((u8*)joint - sizeof(NxJoint));
}
extern "C" void jointBreakEventNotify(NpScene* scene, NvJointBreakEvent* entry); // NpScene, below
extern "C" void endSimulation__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler);                    // NpDefaultScheduler.cpp
extern "C" void shutdownWorkerThreads__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler);                    // NpDefaultScheduler.cpp
extern "C" void onReleaseActor__7NpSceneFR7NpActor(NpScene* scene, NxActor* actor); // NpScene, below
extern "C" void resetSimulation__18NpDefaultSchedulerFv(NpDefaultScheduler* scheduler);                     // NpDefaultScheduler.cpp
extern "C" u32 pollForWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler* scheduler, int waitType);        // NpDefaultScheduler.cpp
extern "C" u32 pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler* scheduler, int waitType);        // NpDefaultScheduler.cpp
extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp
extern NpPhysicsSDK* gNpPhysicsSDK;                 // NpPhysicsSDK.cpp: the SDK object

struct InertiaTensorComputer; // Actor.cpp: mass properties
extern "C" void PxAddSphereMassProperties(InertiaTensorComputer* out, f32 density, f32 size, const NxMat34* pose); // Actor.cpp
extern "C" int PxBuildSmoothNormals(u32, u32, NxVec3*, u32*, u16*, NxVec3*, int);                     // Observable

inline void* NpMaterial::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline void NpSphereShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

static inline void set(NxVec3& v, f32 x, f32 y, f32 z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

// The six face planes of a bounds pair: -x, +x, -y, +y, -z, +z, each with normal . (point on
// the face) as its distance; false without an output.
extern "C" bool computePlanes__7NpSceneFRC9NxBounds3P7NxPlane(const NxBounds3* bounds, NxPlane* faces)
{
    if (faces == 0) {
        return false;
    }
    NxVec3 center;
    NxVec3 extents;
    NxVec3 face0, face1, face2, face3, face4, face5;
    NxVec3 normal0, normal1, normal2, normal3, normal4, normal5;
    // NxBounds3::getCenter / getExtents (HeightFieldShape.cpp's inlines)
    center.x = bounds->min.x + bounds->max.x;
    center.y = bounds->min.y + bounds->max.y;
    center.z = bounds->min.z + bounds->max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
    extents.x = bounds->max.x - bounds->min.x;
    extents.y = bounds->max.y - bounds->min.y;
    extents.z = bounds->max.z - bounds->min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
    set(normal0, -1.0f, 0.0f, 0.0f);
    faces[0].normal = normal0;
    set(normal1, 1.0f, 0.0f, 0.0f);
    faces[1].normal = normal1;
    set(normal2, 0.0f, -1.0f, 0.0f);
    faces[2].normal = normal2;
    set(normal3, 0.0f, 1.0f, 0.0f);
    faces[3].normal = normal3;
    set(normal4, 0.0f, 0.0f, -1.0f);
    faces[4].normal = normal4;
    set(normal5, 0.0f, 0.0f, 1.0f);
    faces[5].normal = normal5;
    set(face0, center.x + extents.x, center.y, center.z);
    set(face1, center.x - extents.x, center.y, center.z);
    set(face2, center.x, center.y + extents.y, center.z);
    set(face3, center.x, center.y - extents.y, center.z);
    set(face4, center.x, center.y, center.z + extents.z);
    set(face5, center.x, center.y, center.z - extents.z);
    faces[0].distance = nxDot(faces[0].normal, face0);
    faces[1].distance = nxDot(faces[1].normal, face1);
    faces[2].distance = nxDot(faces[2].normal, face2);
    faces[3].distance = nxDot(faces[3].normal, face3);
    faces[4].distance = nxDot(faces[4].normal, face4);
    faces[5].distance = nxDot(faces[5].normal, face5);
    return true;
}

extern "C" void createSceneThread__7NpSceneFv(NpScene* scene);                        // NpScene, below: the scene thread
extern "C" void createInternalThreads__7NpSceneFUiUi(NpScene* scene, u32 count0, u32 count1); // NpScene, below: the workers

// the scene's state from its description: the copy, the limits record (the actor list reserved for its count),
// a ground plane and the six face planes of the bounds as actors of one plane shape each, the scene thread, the workers
// The descriptions' defaults are set here, not in the constructor; the face counter walks the planes.
extern "C" bool loadFromDesc__7NpSceneFRC11NxSceneDesc(NpScene* scene, const NxSceneDesc* desc)
{
    scene->mDesc = *desc;
    if (desc->limits) {
        scene->mbHasLimits = 1;
        if (desc->limits->maxNbActors) {
            scene->mActors.reserve(desc->limits->maxNbActors);
        }
        scene->mLimits = *desc->limits;
    } else {
        scene->mbHasLimits = 0;
    }
    scene->NxScene::userData = desc->userData;
    if (desc->groundPlane) {
        NxActorDesc actorDesc;
        actorDesc.setToDefault();
        NxPlaneShapeDesc planeDesc;
        actorDesc.shapes.pushBack((NpShapeDesc*)&planeDesc);
        scene->createActor(&actorDesc);
    }
    if (desc->boundsPlanes && desc->maxBounds) {
        NxPlane faces[6];
        computePlanes__7NpSceneFRC9NxBounds3P7NxPlane(desc->maxBounds, faces);
        for (NxU32 i = 0; i < 6; i++) {
            NxActorDesc actorDesc;
            actorDesc.setToDefault();
            NxPlaneShapeDesc planeDesc;
            planeDesc.plane = faces[i];
            actorDesc.shapes.pushBack((NpShapeDesc*)&planeDesc);
            scene->createActor(&actorDesc);
        }
    }
    scene->mAccumulatedTime = 0.0f;
    if (desc->flags & 4) {
        createSceneThread__7NpSceneFv(scene);
    } else {
        destroySceneThread(scene);
    }
    createInternalThreads__7NpSceneFUiUi(scene, desc->internalThreadCount, desc->backgroundThreadCount);
    return true;
}

// the scene's description (its stored copy), with the limits record when the scene has one
bool NpScene::saveToDesc(NxSceneDesc* desc)
{
    *desc = mDesc;
    if (mbHasLimits) {
        getLimits(&mLimits);
        desc->limits = &mLimits;
    }
    return true;
}

// non-virtual, for the SDK's scene creation: keeps the core scene and wraps its material 0
extern "C" void setScene__7NpSceneFP7NvScene(NpScene* scene, NvScene* core)
{
    scene->mCoreScene = core;
    Material* material = core->getMaterial(0);
    new (0x1A) NpMaterial(material, 0, scene);
}

// non-virtual: the core scene, for the SDK
extern "C" NvScene* getScene__7NpSceneFv(NpScene* scene)
{
    return scene->mCoreScene;
}

void NpScene::setGravity(const NxVec3* gravity)
{
    API_LOCK(lock, *this);
    mCoreScene->setGravity(gravity);
    mDesc.gravity.x = gravity->x;
    mDesc.gravity.y = gravity->y;
    mDesc.gravity.z = gravity->z;
}

void NpScene::getGravity(NxVec3* out)
{
    out->x = mDesc.gravity.x;
    out->y = mDesc.gravity.y;
    out->z = mDesc.gravity.z;
}

inline void* NpActor::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

extern "C" bool loadFromDesc__7NpActorFRC15NxActorDescBase(NpActor* actor, const NxActorDesc* description); // NpActor: the actor's load

// a new actor from the description, kept in the actor list with the scene's two locks; a failed load deletes
// it (the list then takes the null)
NxActor* NpScene::createActor(const NxActorDesc* desc)
{
    API_LOCK_OR(lock, *this, 0);
    NpActor* actor = new (0x19) NpActor(mCoreScene);
    if (actor) {
        if (!loadFromDesc__7NpActorFRC15NxActorDescBase(actor, desc) && actor) {
            delete actor;
            actor = 0;
        }
        mActors.pushBack((NxActor*)actor);
        actor->ReadWriteMutex::mWriteLock = ReadWriteMutex::mWriteLock;
        actor->ReadWriteMutex::mApiLock = ReadWriteMutex::mApiLock;
        incActors(&mStats);
        if (desc->body) {
            incBodies(&mStats);
        }
        return actor;
    }
    return 0;
}

// the size through sizeOf
void NpScene::releaseActor(NxActor* actor)
{
    API_LOCK(lock, *this);
    u32 count = mActors.mEnd - mActors.mBegin;
    for (u32 i = 0; i < count; i++) {
        if (mActors.mBegin[i] == actor) {
            onReleaseActor__7NpSceneFR7NpActor(this, actor);
            if (i != sizeOf(mActors) - 1) {
                mActors.mBegin[i] = mActors.mEnd[-1];
            }
            mActors.mEnd--;
            if (static_cast<NpActor*>(actor)->mCoreActor.mpBody) {
                npSceneStatsDecBodies(&mStats);
            }
            decActors(&mStats);
            delete actor;
            return;
        }
    }
    PxReportError(2, "NpScene.cpp", 656, 0, "Scene::releaseActor: double deletion detected!");
}

// three names in the string pool; no code refers to it
extern const char* const gD6JointMotionNames[3];
const char* const gD6JointMotionNames[3] = { "Locked", "Limited", "Free" };

// empty; releaseActor calls it with the actor before removing it
extern "C" void onReleaseActor__7NpSceneFR7NpActor(NpScene* scene, NxActor* actor)
{
}

// An actor's body (null: no actor, or a static one)
static inline BodyState* bodyOf(NxActor* actor)
{
    return actor ? static_cast<NpActor*>(actor)->mCoreActor.mpBody : 0;
}

inline void* NpRevoluteJoint::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline void* NpD6Joint::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

// createJoint: the core's common description (each end's body, anchor and frame: the rotation whose
// columns are the normal, axis x normal and the axis), then by the type the Np joint (revolute 1, D6 9) and the core
// joint from its own description; without a core joint the Np joint is deleted; else it loads the
// description, takes the scene's two locks and is counted.
NxJoint* NpScene::createJoint(const NpJointDesc* desc)
{
    API_LOCK_OR(lock, *this, 0);
    NvJointDesc common;
    common.type = desc->type;
    for (u32 i = 0; i < 2; i++) {
        common.body[i] = (Body*)bodyOf(desc->actor[i]);
        NxMat33 frame;
        frame.m[0][0] = desc->localNormal[i].x;
        frame.m[1][0] = desc->localNormal[i].y;
        frame.m[2][0] = desc->localNormal[i].z;
        NxVec3 binormal;   // NxVec3::cross's body
        f32 a = desc->localAxis[i].y * desc->localNormal[i].z - desc->localAxis[i].z * desc->localNormal[i].y;
        f32 b = desc->localAxis[i].z * desc->localNormal[i].x - desc->localAxis[i].x * desc->localNormal[i].z;
        f32 c = desc->localAxis[i].x * desc->localNormal[i].y - desc->localAxis[i].y * desc->localNormal[i].x;
        binormal.x = a;
        binormal.y = b;
        binormal.z = c;
        frame.m[0][1] = binormal.x;
        frame.m[1][1] = binormal.y;
        frame.m[2][1] = binormal.z;
        frame.m[0][2] = desc->localAxis[i].x;
        frame.m[1][2] = desc->localAxis[i].y;
        frame.m[2][2] = desc->localAxis[i].z;
        common.frameP[i] = desc->localAnchor[i];
        nxMatToQuat(common.frameQ[i], frame);
    }
    common.maxForce = desc->maxForce;
    common.maxTorque = desc->maxTorque;
    common.publicFlags = desc->jointFlags;
    CoreJoint* core = 0;
    NpJoint* joint = 0;
    switch (desc->type) {
    case 1: {
        NpRevoluteJoint* revolute = new (0x3E) NpRevoluteJoint(desc->userData);
        joint = revolute;
        if (joint) {
            const NpRevoluteJointDesc& d = *static_cast<const NpRevoluteJointDesc*>(desc);
            common.npJoint = joint;
            NvJointRevoluteDesc own;
            own.limit = d.limit;
            own.motor = d.motor;
            own.spring = d.spring;
            own.projectionMode = d.projectionMode;
            own.projectionDistance = d.projectionDistance;
            own.projectionAngle = d.projectionAngle;
            own.flags = d.flags;
            core = (CoreJoint*)mCoreScene->createRevoluteJoint(&common, &own);
            revolute->setNvJoint(core);
        }
        break;
    }
    case 9: {
        NpD6Joint* d6 = new (0x46) NpD6Joint(desc->userData);
        joint = d6;
        if (joint) {
            common.npJoint = joint;
            NvJointD6Desc own;
            const NpD6JointDesc& d = *static_cast<const NpD6JointDesc*>(desc);
            own.xMotion = d.xMotion;
            own.yMotion = d.yMotion;
            own.zMotion = d.zMotion;
            own.twistMotion = d.twistMotion;
            own.swing1Motion = d.swing1Motion;
            own.swing2Motion = d.swing2Motion;
            own.linearLimit = d.linearLimit;
            own.swing1Limit = d.swing1Limit;
            own.swing2Limit = d.swing2Limit;
            own.twistLimit = d.twistLimit;
            own.linearDrive[0] = d.xDrive;
            own.linearDrive[1] = d.yDrive;
            own.linearDrive[2] = d.zDrive;
            own.twistDrive = d.twistDrive;
            own.swingDrive = d.swingDrive;
            own.slerpDrive = d.slerpDrive;
            own.drivePosition = d.drivePosition;
            own.driveOrientation = d.driveOrientation;
            own.driveLinearVelocity = d.driveLinearVelocity;
            own.driveAngularVelocity = d.driveAngularVelocity;
            own.projectionMode = d.projectionMode;
            own.projectionDistance = d.projectionDistance;
            own.projectionAngle = d.projectionAngle;
            own.gearRatio = d.gearRatio;
            own.flags = d.flags;
            core = (CoreJoint*)mCoreScene->createD6Joint(&common, &own);
            d6->setNvJoint(core);
        }
        break;
    }
    }
    if (!core) {
        if (joint) {
            delete joint;
        }
        return 0;
    }
    joint->initFromDescription((void*)desc);
    joint->ReadWriteMutex::mApiLock = ReadWriteMutex::mApiLock;
    joint->ReadWriteMutex::mWriteLock = ReadWriteMutex::mWriteLock;
    resetJointIterator();
    incJoints(&mStats);
    return (NxJoint*)((u8*)joint - 0xC);
}

void NpScene::releaseJoint(NxJoint* joint)
{
    API_LOCK(lock, *this);
    NvJoint* core = (NvJoint*)joint->appData;
    mCoreScene->removeJoint(core);
    delete core->getNpJoint();
    decJoints(&mStats);
    resetJointIterator();
}

void* NpScene::createSpringAndDamperEffector()
{
    return 0;
}

void NpScene::releaseEffector()
{
}

void NpScene::setActorPairFlags(NxActor* first, NxActor* second, u32 flags)
{
    API_LOCK(lock, *this);
    Shape* core0 = static_cast<NpActor*>(first)->mCoreActor.mpShape;
    Shape* core1 = static_cast<NpActor*>(second)->mCoreActor.mpShape;
    if (core0 == 0 || core1 == 0) {
        return;
    }
    mCoreScene->setShapePairFlags(core0, core1, flags);
}

u32 NpScene::getActorPairFlags(NxActor* first, NxActor* second)
{
    Shape* core0 = static_cast<NpActor*>(first)->mCoreActor.mpShape;
    Shape* core1 = static_cast<NpActor*>(second)->mCoreActor.mpShape;
    if (core0 == 0 || core1 == 0) {
        return 0;
    }
    return mCoreScene->getShapePairFlags(core0, core1);
}

void NpScene::setShapePairFlags(NxShapeInterface* shape0, NxShapeInterface* shape1, u32 flags)
{
    API_LOCK(lock, *this);
    mCoreScene->setShapePairFlags(shape0->mNvShape, shape1->mNvShape, flags);
}

u32 NpScene::getShapePairFlags(NxShapeInterface* shape0, NxShapeInterface* shape1)
{
    return mCoreScene->getShapePairFlags(shape0->mNvShape, shape1->mNvShape);
}

u32 NpScene::getNbPairs()
{
    return mCoreScene->getNbPairs();
}

// The pair records of getPairFlagArray (NxPairFlag): the core scene fills them with its own objects; the flag
// word's top bit marks a pair of actors, whose core objects give the Np actor, else the
// core shapes give the Np shape.
class NpPairFlag {
public:
  void* object0;
  void* object1;
  u32 flags;
};
class PairFlagCoreActor {
public:
    virtual void release();
    virtual void getGlobalPosition();
    virtual void getGlobalOrientation();
    virtual void setGlobalPosition();
    virtual void setGlobalOrientation();
    virtual void setGlobalPose();
    virtual void* getNpActor();
};

u32 NpScene::getPairFlagArray(NpPairFlag* pairs, u32 size)
{
    u32 count = mCoreScene->getPairFlagArray((int)pairs, size);
    NpPairFlag* end = pairs + count;
    while (pairs != end) {
        if (pairs->flags & 0x80000000) {
            pairs->object0 = ((PairFlagCoreActor*)pairs->object0)->getNpActor();
            pairs->object1 = ((PairFlagCoreActor*)pairs->object1)->getNpActor();
        } else {
            pairs->object0 = ((Shape*)pairs->object0)->getNxShape();
            pairs->object1 = ((Shape*)pairs->object1)->getNxShape();
        }
        pairs++;
    }
    return count;
}

u32 NpScene::getNbActors() const
{
    return mActors.mEnd - mActors.mBegin;
}

NxActor** NpScene::getActors()
{
    return mActors.mBegin;
}

u32 NpScene::getNbStaticShapes()
{
    return mCoreScene->getNbStaticShapes();
}

u32 NpScene::getNbDynamicShapes()
{
    return mCoreScene->getNbDynamicShapes();
}

u32 NpScene::getTotalNbShapes()
{
    return mCoreScene->getTotalNbShapes();
}

u32 NpScene::getNbJoints()
{
    return mCoreScene->getNbJoints();
}

void NpScene::resetJointIterator()
{
    mJointIterator = mCoreScene->getJointList();
}

NxJoint* NpScene::getNextJoint()
{
    NvJoint* core = (NvJoint*)mJointIterator;
    if (core) {
        mJointIterator = core->getNextInScene();
        return core ? interfaceOf(core->getNpJoint()) : 0;
    }
    return 0;
}

u32 NpScene::getNbEffectors()
{
    return mCoreScene->getNbEffectors();
}

void NpScene::resetEffectorIterator()
{
    mEffectorIterator = mCoreScene->getEffectorList();
}

// The core scene's effector list: each object gives
// the Np effector, then the next core effector.
class NpSpringAndDamperEffector;
class NpSceneCoreEffector {
public:
    virtual void release();
    virtual void getScene();
    virtual NpSpringAndDamperEffector* getNpEffector();
    virtual NpSceneCoreEffector* getNext();
};
// The Np effector: its interface (null kept null).
struct NpEffectorHead {
  u32 vtablePointer;
};
struct NxSpringAndDamperEffector {
  u32 vtablePointer;
};
class NpSpringAndDamperEffector : public NpEffectorHead, public NxSpringAndDamperEffector {
};

void* NpScene::getNextEffector()
{
    NpSceneCoreEffector* core = (NpSceneCoreEffector*)mEffectorIterator;
    if (core) {
        mEffectorIterator = core->getNext();
        NxSpringAndDamperEffector* effector = core ? core->getNpEffector() : 0;
        return effector;
    }
    return 0;
}

void NpScene::flushStream()
{
    mCoreScene->flushStream();
}

void NpScene::setTiming(u32 a, u32 b, f32 step)
{
    API_LOCK(lock, *this);
    mDesc.maxTimestep = step;
    mDesc.maxIter = a;
    mDesc.timeStepMethod = b;
}

void NpScene::getTiming(f32* out0, u32* out1, u32* out2, u32* out3)
{
    *out0 = mDesc.maxTimestep;
    *out1 = mDesc.maxIter;
    *out2 = mDesc.timeStepMethod;
    if (out3) {
        *out3 = mNumSubSteps;
    }
}

void* NpScene::readProfileData()
{
    API_LOCK_OR(lock, *this, 0);
    return 0;
}

void NpScene::getStats(NxSceneStats* record)
{
    API_LOCK(lock, *this);
    mCoreScene->getStats(record);
    readOut(&mStats, record);
}

void NpScene::getLimits(NxSceneLimits* values)
{
    mCoreScene->getLimits(values);
}

void NpScene::setUserNotify(void* value)
{
    API_LOCK(lock, *this);
    mDesc.userNotify = value;
}

void* NpScene::getUserNotify()
{
    return mDesc.userNotify;
}

void NpScene::setUserTriggerReport(void* value)
{
    API_LOCK(lock, *this);
    mCoreScene->setUserTriggerReport(value);
    mDesc.userTriggerReport = value;
}

void* NpScene::getUserTriggerReport()
{
    return mDesc.userTriggerReport;
}

void NpScene::setUserContactReport(void* value)
{
    API_LOCK(lock, *this);
    mCoreScene->setUserContactReport(value);
    mDesc.userContactReport = value;
}

void* NpScene::getUserContactReport()
{
    return mDesc.userContactReport;
}

NxPhysicsSDKInterface* NpScene::getPhysicsSDK()
{
    return gNpPhysicsSDK;
}

int NpScene::raycastAnyBounds(NpRay* query, u32 a, u32 b, NxGroupsMask* groups, f32 limit)
{
    return mCoreScene->raycastAnyBounds(query, a, b, groups, limit);
}

int NpScene::raycastAnyShape(NpRay* query, u32 a, u32 b, NxGroupsMask* groups, f32 limit)
{
    return mCoreScene->raycastAnyShape(query, a, b, groups, limit);
}

u32 NpScene::raycastAllBounds(NpRay* query, void* data, u32 a, u32 b, u32 c, NxGroupsMask* groups, f32 limit)
{
    return mCoreScene->raycastAllBounds(query, data, a, b, c, groups, limit);
}

u32 NpScene::raycastAllShapes(NpRay* query, void* data, u32 a, u32 b, u32 c, NxGroupsMask* groups, f32 limit)
{
    return mCoreScene->raycastAllShapes(query, data, a, b, c, groups, limit);
}

NxShapeInterface* NpScene::raycastClosestBounds(NpRay* query, u32 a, NpRaycastHit* result, u32 b, u32 c, NxGroupsMask* groups, f32 limit)
{
    Shape* shape = mCoreScene->raycastClosestBounds(query, a, result, b, c, groups, limit);
    return shape ? shape->getNxShape() : 0;
}

NxShapeInterface* NpScene::raycastClosestShape(NpRay* query, u32 a, NpRaycastHit* result, u32 b, u32 c, NxGroupsMask* groups, f32 limit)
{
    Shape* shape = mCoreScene->raycastClosestShape(query, a, result, b, c, groups, limit);
    return shape ? shape->getNxShape() : 0;
}

int NpScene::overlapAABBTriangles(NxBounds3* bounds, void* data)
{
    return mCoreScene->overlapAABBTriangles(bounds, data);
}

u32 NpScene::overlapSphereShapes(NxSphere* sphere, u32 a, u32 b, NxShapeInterface** found, void* report, u32 c, NxGroupsMask* groups, bool flag)
{
    return mCoreScene->overlapSphereShapes(sphere, a, b, found, report, c, groups, flag);
}

u32 NpScene::overlapAABBShapes(NxBounds3* bounds, u32 a, u32 b, NxShapeInterface** found, void* report, u32 c, NxGroupsMask* groups, bool flag)
{
    return mCoreScene->overlapAABBShapes(bounds, a, b, found, report, c, groups, flag);
}

u32 NpScene::overlapOBBShapes(NxBox* box, u32 a, u32 b, NxShapeInterface** found, void* report, u32 c, NxGroupsMask* groups, bool flag)
{
    return mCoreScene->overlapOBBShapes(box, a, b, found, report, c, groups, flag);
}

u32 NpScene::overlapCapsuleShapes(NxCapsule* capsule, u32 a, u32 b, NxShapeInterface** found, void* report, u32 c, NxGroupsMask* groups, bool flag)
{
    return mCoreScene->overlapCapsuleShapes(capsule, a, b, found, report, c, groups, flag);
}

u32 NpScene::cullShapes(u32 count, NpPlane* planes, u32 a, u32 b, NxShapeInterface** found, void* report, u32 c, NxGroupsMask* groups)
{
    return mCoreScene->cullShapes(count, planes, a, b, found, report, c, groups);
}

bool NpScene::checkOverlapSphere(NxSphere* sphere, u32 a, u32 b, NxGroupsMask* groups)
{
    return mCoreScene->checkOverlapSphere(sphere, a, b, groups);
}

bool NpScene::checkOverlapAABB(NxBounds3* region, u32 a, u32 b, NxGroupsMask* groups)
{
    return mCoreScene->checkOverlapBounds(region, a, b, groups);
}

bool NpScene::checkOverlapOBB(NxBox* box, u32 a, u32 b, NxGroupsMask* groups)
{
    return mCoreScene->checkOverlapOBB(box, a, b, groups);
}

bool NpScene::checkOverlapCapsule(NxCapsule* capsule, u32 a, u32 b, NxGroupsMask* groups)
{
    return mCoreScene->checkOverlapCapsule(capsule, a, b, groups);
}

bool NpScene::isWritable()
{
    if (trylock__7NxMutexFv(ReadWriteMutex::mApiLock)) {
        unlock__7NxMutexFv(ReadWriteMutex::mApiLock);
        return true;
    }
    return false;
}

void NpScene::simulate(f32 step)
{
    resetPollForWork();
    mElapsedTime = step;
    mSimulationCount++;
    mbSimulating = 1;
    if (mDesc.flags & 4) {
        set__6NxSyncFv(&mStartSimulationEvent.mHandle);
    } else {
        executeScene(this);
    }
}

// the wait results are kept to their low bit (the event's wait returns 0 or 1)
bool NpScene::checkResults(u32 bits, int wait)
{
    bool requested = false;
    bool finished = true;
    if (bits & 1) {
        requested = true;
        if (wait) {
            finished = wait__6NxSyncFUi(&mSimulationDoneEvent.mHandle, -1) & 1;
        } else {
            finished = wait__6NxSyncFUi(&mSimulationDoneEvent.mHandle, 0) & 1;
        }
    }
    return requested && finished;
}

// one entry of the core scene's joint break list (called by fetchResults): the user notify gets the NxJoint and
// the entry's impulse; true releases the joint as releaseJoint does, else the core joint is told. The flag is set around it.
extern "C" void jointBreakEventNotify(NpScene* scene, NvJointBreakEvent* entry)
{
    gPxReentryFlag = 1;
    bool release;
    if (scene->mDesc.userNotify) {
        release = ((NpUserNotify*)scene->mDesc.userNotify)->onJointBreak(interfaceOf(entry->joint->getNpJoint()), entry->impulse);
    } else {
        release = false;
    }
    if (release) {
        scene->resetJointIterator();
        scene->mCoreScene->removeJoint(entry->joint);
        delete entry->joint->getNpJoint();
        decJoints(&scene->mStats);
    } else {
        entry->joint->breakJoint();
    }
    gPxReentryFlag = 0;
}

// The records reportContacts receives: 0x2C bytes each, of which it reads the first two words (both non-null: kept).
struct NvVRDContact {
  void* shape0;
  void* shape1;
  u8 contactData[0x24];
};

// One kept pair: the scene's pages hold 0x400 of them (0x2000 bytes, cleared when added).
struct sPxContactShapePair {
  void* shape0;
  void* shape1;
};

void NpScene::reportContacts(void* records, u32 count)
{
    NvVRDContact* record = (NvVRDContact*)records;
    u32 i;
    u32 slot;
    u32 page;
    for (i = 0; i < count; record++, i++) {
        if (record->shape0 && record->shape1) {
            slot = mNbContactPairs % 0x400;
            page = (mNbContactPairs - slot) / 0x400;
            if (page >= (u32)(mContactPairPages.mEnd - mContactPairPages.mBegin)) {
                void* block = gPxAllocator->malloc(0x2000, 0);
                mContactPairPages.pushBack(block);
                memset(mContactPairPages.mBegin[page], 0, 0x2000);
            }
            ((sPxContactShapePair*)mContactPairPages.mBegin[page])[slot].shape0 = record->shape0;
            ((sPxContactShapePair*)mContactPairPages.mBegin[page])[slot].shape1 = record->shape1;
            mNbContactPairs++;
        }
    }
}

// The records reportProfiling receives: 0x18 bytes each; the first word is the pointer collected in the scene's list, a non-zero second word keeps it there.
struct NxProfileZone {
  void* name;
  u32 callCount;
  u8 timings[0x10];
};

struct NpProfileData {
  u32 count;
  NxProfileZone* records;
};

// NpScene::reportProfiling (the list is an NxProfileData: count, the zones of 0x18 bytes, each its
// name first and its call count second)
void NpScene::reportProfiling(void* list)
{
    NpProfileData* records = (NpProfileData*)list;
    u32 k;
    for (u32 i = 0; i < records->count; i++) {
        u32 size = mProfileZoneNames.mEnd - mProfileZoneNames.mBegin;
        u32 index;
        for (k = 0; k < size; k++) {
            if (records->records[i].name == mProfileZoneNames.mBegin[k]) {
                index = k;
                goto searched;
            }
        }
        index = k;
    searched:
        if (index == size) {
            mProfileZoneNames.pushBack(records->records[i].name);
        }
    }
    // Drops the pointers no record names any more, or whose record's keep word is clear (the last one moves into the gap).
    for (u32 j = 0; j < (u32)(mProfileZoneNames.mEnd - mProfileZoneNames.mBegin); j++) {
        for (k = 0; k < records->count; k++) {
            if (records->records[k].name == mProfileZoneNames.mBegin[j]) {
                break;
            }
        }
        if (k == records->count || records->records[k].callCount == 0) {
            if (j != (u32)(mProfileZoneNames.mEnd - mProfileZoneNames.mBegin) - 1) {
                mProfileZoneNames.mBegin[j] = mProfileZoneNames.mEnd[-1];
            }
            mProfileZoneNames.mEnd--;
            j--;
        }
    }
}

void NpScene::reportStatistics()
{
}

bool NpScene::fetchResults(u32 bits, int wait, u32* error)
{
    if (checkResults(bits, wait)) {
        for (NvJointBreakEvent* entry = static_cast<NvJointBreakEvent*>(mCoreScene->getQueuedEvents()); entry != 0; entry = entry->next) {
            jointBreakEventNotify(this, entry);
        }
        mCoreScene->fireCallBacks();
        mCoreScene->swapBuffers(error);
        mbSimulating = 0;
        reset__6NxSyncFv(&mSimulationDoneEvent.mHandle);
        if (mDesc.customScheduler == 0) {
            endSimulation__18NpDefaultSchedulerFv(&mScheduler);
        }
        return true;
    }
    return false;
}

// One simulation step under the SDK's lock and the scene's: with fixed timing off the core steps once by the
// elapsed time; otherwise by the fixed step, as many times as the collected time holds (at most the step count),
// and the rest is kept (no more than one step).
extern "C" void executeScene(NpScene* scene)
{
    u32 sdkLock = (u32)&gNpPhysicsSDK->mMutex;
    lock__7NxMutexFv(sdkLock);
    lock__7NxMutexFv(scene->ReadWriteMutex::mApiLock);
    f32 step;
    if (scene->mDesc.timeStepMethod == 1) {
        step = scene->mElapsedTime;
        scene->mNumSubSteps = 1;
    } else {
        step = scene->mDesc.maxTimestep;
        f32 perStep = 1.0f / step;
        scene->mAccumulatedTime += scene->mElapsedTime;
        u32 count = scene->mAccumulatedTime * perStep + 1e-6f;
        if (scene->mDesc.maxIter < count) {
            count = scene->mDesc.maxIter;
        }
        scene->mNumSubSteps = count;
        scene->mAccumulatedTime -= scene->mDesc.maxTimestep * count;
        if (scene->mAccumulatedTime > scene->mDesc.maxTimestep) {
            scene->mAccumulatedTime = scene->mDesc.maxTimestep;
        }
    }
    scene->mCoreScene->setSubStepSize(step);
    scene->mCoreScene->simulate(scene->mNumSubSteps);
    unlock__7NxMutexFv(scene->ReadWriteMutex::mApiLock);
    unlock__7NxMutexFv(sdkLock);
    set__6NxSyncFv(&scene->mSimulationDoneEvent.mHandle);
}

// The material description the game passes.
// 0x34 bytes
class NpMaterialDesc : public NxMaterialDesc {
public:
  u8 pad_30[4];
};

// the core scene makes (or re-uses) the core material and its index; the Np material wraps them
NxMaterial* NpScene::createMaterial(const NpMaterialDesc* desc)
{
    API_LOCK_OR(lock, *this, 0);
    u16 index;
    NpMaterialDesc copy;
    static_cast<NxMaterialDesc&>(copy) = *desc;
    Material* material = mCoreScene->createMaterial(&copy, &index);
    if (material) {
        NpMaterial* np = new (0x1A) NpMaterial(material, index, this);
        mMaterialCount++;
        return np;
    }
    return 0;
}

void NpScene::releaseMaterial(NxMaterial* object)
{
    API_LOCK(lock, *this);
    NpMaterial* own = static_cast<NpMaterial*>(object);
    if (own->mMaterialIndex != 0) { // index 0: the scene's default material stays
        mCoreScene->releaseMaterial(own->mCoreMaterial);
        delete object;
        mMaterialCount--;
    }
}

u32 NpScene::getNbMaterials()
{
    return mMaterialCount;
}

u32 NpScene::getMaterialArray(NxMaterial** materials, u32 size, u32* iterator)
{
    return mCoreScene->getMaterialArray(materials, size, iterator);
}

u16 NpScene::getHighestMaterialIndex()
{
    return mCoreScene->getHighestMaterialIndex();
}

NxMaterial* NpScene::getMaterialFromIndex(u32 index)
{
    Material* material = mCoreScene->getMaterial(index);
    return material ? material->getNxMaterial() : 0;
}

// The pool's next index: the lowest index of the free list (the last one swapped into its place), else the next
// new index.
static inline u32 nextIndex(NpIdPool& pool)
{
    u32 index;
    u32 count = pool.mFreeIds.size();
    if (count != 0) {
        u32* entries = pool.mFreeIds.mBegin;
        index = entries[0];
        u32 lowestAt = 0;
        for (u32 i = 1; i < count; i++) {
            if (entries[i] < index) {
                index = entries[i];
                lowestAt = i;
            }
        }
        if (lowestAt != count - 1) {
            entries[lowestAt] = pool.mFreeIds.mEnd[-1];
        }
        pool.mFreeIds.mEnd--;
    } else {
        index = pool.mNextId++;
    }
    return index;
}

extern "C" u32 getNewActorId__7NpSceneFv(void* owner)
{
    return nextIndex(static_cast<NpScene*>(owner)->mActorIdPool);
}

// The growth through sizeOf / capacityOf and copyEndFirst
// gives an index back to the free list
extern "C" void freeActorId(void* owner, u32 index)
{
    pushBackB(static_cast<NpScene*>(owner)->mActorIdPool.mFreeIds, index);
}

void NpScene::setGroupCollisionFlag(u32 a, u32 b, int c)
{
    API_LOCK(lock, *this);
    mCoreScene->setGroupCollisionFlag(a, b, c);
}

bool NpScene::getGroupCollisionFlag(u32 a, u32 b)
{
    return mCoreScene->getGroupCollisionFlag(a, b);
}

u32 NpScene::getInternal()
{
    return mCoreScene->getInternal();
}

// Q's own method (Scene does not override it); out of line, it is Q's key function, so Q's table is emitted here
int NvScene::getInternal()
{
    return 0;
}

void NpScene::flushCaches()
{
    mAccumulatedTime = 0.0f;
    mCoreScene->flushCaches();
}

void NpScene::setActorGroupPairFlags(u32 a, u32 b, u32 c)
{
    API_LOCK(lock, *this);
    mCoreScene->setActorGroupPairFlags(a, b, c);
}

u32 NpScene::getActorGroupPairFlags(u32 a, u32 b)
{
    return mCoreScene->getActorGroupPairFlags(a, b);
}

void NpScene::setFilterOps(u32 a, u32 b, u32 c)
{
    API_LOCK(lock, *this);
    mCoreScene->setFilterOps(a, b, c);
}

void NpScene::setFilterBool(u32 value)
{
    API_LOCK(lock, *this);
    mCoreScene->setFilterBool(value);
}

void NpScene::setFilterConstant0(NxGroupsMask* groupBits)
{
    API_LOCK(lock, *this);
    mCoreScene->setFilterConstant0(groupBits);
}

void NpScene::setFilterConstant1(NxGroupsMask* groupBits)
{
    API_LOCK(lock, *this);
    mCoreScene->setFilterConstant1(groupBits);
}

u32 NpScene::pollForWork(int mode)
{
    if (mode != 0 && mode != 1) {
        PxReportError(1, "NpScene.cpp", 2465, 0, "pollForWork() called with an invalid wait type");
        return 0;
    }
    if (mDesc.customScheduler == 0) {
        return pollForWork__18NpDefaultSchedulerF12NxThreadWait(&mScheduler, mode);
    }
    PxReportError(1, "NpScene.cpp", 2476, 0, "pollForWork() called with a custom scheduler set");
    return 0;
}

u32 NpScene::pollForBackgroundWork(int mode)
{
    if (mode != 0 && mode != 1) {
        PxReportError(1, "NpScene.cpp", 2488, 0, "pollForBackgroundWork() called with an invalid wait type");
        return 0;
    }
    if (mDesc.customScheduler == 0) {
        return pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(&mScheduler, mode);
    }
    PxReportError(1, "NpScene.cpp", 2501, 0, "pollForBackgroundWork() called with a custom scheduler set");
    return 0;
}

void NpScene::resetPollForWork()
{
    if (mDesc.customScheduler == 0) {
        resetSimulation__18NpDefaultSchedulerFv(&mScheduler);
    }
}

void NpScene::shutdownWorkerThreads()
{
    if (mDesc.customScheduler == 0) {
        for (u32 i = 0; i < (u32)(mInternalThreads.mEnd - mInternalThreads.mBegin); i++) {
            signalQuit__8NxThreadFv(mInternalThreads.mBegin[i]);
        }
        for (u32 i = 0; i < (u32)(mBackgroundThreads.mEnd - mBackgroundThreads.mBegin); i++) {
            signalQuit__8NxThreadFv(mBackgroundThreads.mBegin[i]);
        }
        shutdownWorkerThreads__18NpDefaultSchedulerFv(&mScheduler);
    }
}

void NpScene::lockQueries()
{
    mCoreScene->lockQueries();
}

void NpScene::unlockQueries()
{
    mCoreScene->unlockQueries();
}

inline void* NpInternalThread::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline NpInternalThread::NpInternalThread(NpScene* scene, u32 index, u8 group)
    : mScene(scene)
    , mIndex(index)
    , mGroup(group)
{
}

// creates count0 workers of group 0 and count1 of group 1. Each takes the next set bit of its group's mask
// from the previous worker's (0 when none is left) as its index, joins the group's array and is started.
extern "C" void createInternalThreads__7NpSceneFUiUi(NpScene* scene, u32 count0, u32 count1)
{
    u32 bit = 0;
    for (u32 i = 0; i < count0; i++) {
        for (; bit < 32; bit++) {
            if ((scene->mDesc.threadMask >> bit) & 1) {
                break;
            }
        }
        if (bit == 32) {
            bit = 0;
        }
        NpInternalThread* worker = new (0x6B) NpInternalThread(scene, bit, 0);
        scene->mInternalThreads.pushBack(worker);
        start__8NxThreadFv(worker);
        bit++;
    }
    bit = 0;
    for (u32 i = 0; i < count1; i++) {
        for (; bit < 32; bit++) {
            if ((scene->mDesc.backgroundThreadMask >> bit) & 1) {
                break;
            }
        }
        if (bit == 32) {
            bit = 0;
        }
        NpInternalThread* worker = new (0x6B) NpInternalThread(scene, bit, 1);
        scene->mBackgroundThreads.pushBack(worker);
        start__8NxThreadFv(worker);
        bit++;
    }
}

// the worker threads shut down, then each worker of both groups waited for and deleted; the arrays are emptied.
// The destructor's first call.
extern "C" void destroyInternalThreads__7NpSceneFv(NpScene* scene)
{
    scene->shutdownWorkerThreads();
    for (u32 i = 0; i < (u32)(scene->mInternalThreads.mEnd - scene->mInternalThreads.mBegin); i++) {
        waitForQuit__8NxThreadFv(scene->mInternalThreads.mBegin[i]);
        if (scene->mInternalThreads.mBegin[i]) {
            delete scene->mInternalThreads.mBegin[i];
            scene->mInternalThreads.mBegin[i] = 0;
        }
    }
    clear(scene->mInternalThreads);
    for (u32 i = 0; i < (u32)(scene->mBackgroundThreads.mEnd - scene->mBackgroundThreads.mBegin); i++) {
        waitForQuit__8NxThreadFv(scene->mBackgroundThreads.mBegin[i]);
        if (scene->mBackgroundThreads.mBegin[i]) {
            delete scene->mBackgroundThreads.mBegin[i];
            scene->mBackgroundThreads.mBegin[i] = 0;
        }
    }
    clear(scene->mBackgroundThreads);
}

extern "C" void createSceneThread__7NpSceneFv(NpScene* scene)
{
    if (scene->mPhysicsThread == 0) {
        scene->mPhysicsThread = new (0x3C) PhysicsThread(&scene->mStartSimulationEvent.mHandle, scene);
        start__8NxThreadFv(scene->mPhysicsThread);
    }
}

extern "C" void destroySceneThread(NpScene* scene)
{
    if (scene->mPhysicsThread) {
        signalQuit__8NxThreadFv(scene->mPhysicsThread);
        set__6NxSyncFv(&scene->mStartSimulationEvent.mHandle);
        waitForQuit__8NxThreadFv(scene->mPhysicsThread);
        if (scene->mPhysicsThread) {
            if (scene->mPhysicsThread) {
                delete scene->mPhysicsThread;
                scene->mPhysicsThread = 0;
            }
        }
    }
}

