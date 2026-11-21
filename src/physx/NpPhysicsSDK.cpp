// NpPhysicsSDK.cpp: the SDK implementation, its creation function, the object-name lookup and the utility
// library (forwarders, its static object and destructor).

#include "physx/NxUserAllocator.h"
#include "physx/NxUserOutputStream.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxFoundationSDK.h"
#include "physx/NpUtilLib.h"
#include "physx/NpPhysicsSDK.h"
#include "physx/HeightField.h"
#include "physx/NpScene.h"
#include "physx/NpHeightField.h"
#include "physx/NvSceneDesc.h"
#include "physx/px_types.h"

// An entry of the table behind sPxNameEntries: compares the key with each entry's first word and returns the second.
struct sPxNameEntry {
    void* mObject;
    char* mName;
};

// The table itself
typedef NxArray<sPxNameEntry> sPxNameTable;

// read by Actor.cpp
const char* kReentryCheckMessage = "Reentry check: You may not call this API method from a callback!";

sPxNameTable* sPxNameEntries;
u32 gPxReentryFlag; // reentry flag: Actor.cpp sets it around its calls and reports kReentryCheckMessage when it is already set
NpPhysicsSDK* gNpPhysicsSDK;
NxFoundationSDK* gNpFoundationSDK;
NpUtilLib gNpUtilLib;

extern "C" NxFoundationSDK* createFoundationSDK(u32 version, NxUserOutputStream* stream, NxUserAllocator* allocator); // Box
extern "C" NvPhysicsSDK* NxCreateCoreSDK(NxFoundationSDK* foundation); // PhysicsSDK.cpp

// the bodies the utility library forwards to
extern "C" f32 PxBoxDensityFromMass(NxVec3*, f32);
extern "C" void NpComputeBoxInertiaTensor(NxVec3*, f32, f32, f32, f32);
extern "C" f32 PxBoxMassFromDensity(NxVec3*, f32);
extern "C" f32 NpComputeConeDensity(f32, f32, f32);
extern "C" f32 NpComputeConeMass(f32, f32, f32);
extern "C" f32 NpComputeCylinderDensity(f32, f32, f32);
extern "C" f32 NpComputeCylinderMass(f32, f32, f32);
extern "C" f32 PxEllipsoidDensityFromMass(NxVec3*, f32);
extern "C" f32 PxEllipsoidMassFromDensity(NxVec3*, f32);
extern "C" f32 NpComputeSphereDensity(f32, f32);
extern "C" void NpComputeSphereInertiaTensor(NxVec3*, int, f32, f32);
extern "C" f32 NpComputeSphereMass(f32, f32);
extern "C" bool NpBoxBoxIntersect(NxVec3*, NxVec3*, NxMat33*, NxVec3*, NxVec3*, NxMat33*, int);
extern "C" u32 PxSeparatingAxis(const NxVec3*, const NxVec3*, const NxMat33*, const NxVec3*, const NxVec3*, const NxMat33*, int);
extern "C" void NpSegmentPlaneIntersect(NxVec3*, NxVec3*, NpPlane*, f32*, NxVec3*);
extern "C" bool NpRayPlaneIntersect(NpRay*, NpPlane*, f32*, NxVec3*);
extern "C" bool NpRaySphereIntersect(NxVec3*, NxVec3*, NxVec3*, f32*, NxVec3*, f32, f32);
extern "C" bool PxRayTriIntersect(const NxVec3*, const NxVec3*, const NxVec3*, const NxVec3*, const NxVec3*, f32*, f32*, f32*,
                                  bool);
extern "C" u32 NpRayCapsuleIntersect(NxVec3*, NxVec3*, NpCapsule*, f32*);
extern "C" bool PxSweptSpheresIntersect(NpSphere*, NxVec3*, NpSphere*, NxVec3*);
extern "C" bool NpBuildSmoothNormals(u32, u32, NxVec3*, u32*, u16*, NxVec3*, int);
extern "C" void NpJointDesc_SetGlobalAnchor__FR11NxJointDescRC6NxVec3(NpJointDesc*, const NxVec3*);
extern "C" void NpJointDesc_SetGlobalAxis__FR11NxJointDescRC6NxVec3(NpJointDesc*, const NxVec3*);
extern "C" bool NpBoxContainsPoint__FRC5NxBoxRC6NxVec3(NpBox*, NxVec3*);
extern "C" void NpCreateBox__FR5NxBoxRC9NxBounds3RC7NxMat34(NpBox*, NxBounds3*, NxMat34*);
extern "C" bool NpComputeBoxPlanes__FRC5NxBoxP7NxPlane(NpBox*, NpPlane*);
extern "C" bool NpComputeBoxPoints__FRC5NxBoxP6NxVec3(NpBox*, NxVec3*);
extern "C" bool NpComputeBoxVertexNormals__FRC5NxBoxP6NxVec3(NpBox*, NxVec3*);
extern "C" u32* NpGetBoxEdges__Fv();
extern "C" s32* NpGetBoxEdgesAxes__Fv();
extern "C" u32* NpGetBoxTriangles__Fv();
extern "C" NxVec3* NpGetBoxLocalEdgeNormals__Fv();
extern "C" void NpComputeBoxWorldEdgeNormal__FRC5NxBoxUiR6NxVec3(NpBox*, u32, NxVec3*);
extern "C" void NpComputeCapsuleAroundBox__FRC5NxBoxR9NxCapsule(NpBox*, NpCapsule*);
extern "C" bool NpIsBoxAInsideBoxB__FRC5NxBoxRC5NxBox(NpBox*, NpBox*);
extern "C" u32* NpGetBoxQuads__Fv();
extern "C" u32* NpBoxVertexToQuad__FUi(u32);
extern "C" void NpComputeBoxAroundCapsule__FRC9NxCapsuleR5NxBox(NpCapsule*, NpBox*);
extern "C" void NpSetFPUPrecision24__Fv();
extern "C" void NpSetFPUPrecision53__Fv();
extern "C" void NpSetFPUPrecision64__Fv();
extern "C" void NpSetFPURoundingChop__Fv();
extern "C" void NpSetFPURoundingUp__Fv();
extern "C" void NpSetFPURoundingDown__Fv();
extern "C" void NpSetFPURoundingNear__Fv();
extern "C" void NpSetFPUExceptions__Fb(int);
extern "C" int NpIntChop__FRCf(f32*);
extern "C" int NpIntFloor__FRCf(f32*);
extern "C" int NpIntCeil__FRCf(f32*);
extern "C" f32 NpComputeDistanceSquared__FRC5NxRayRC6NxVec3Pf(NpRay*, NxVec3*, f32*);
extern "C" f32 NpComputeSquareDistance__FRC9NxSegmentRC6NxVec3Pf(NpSegment*, NxVec3*, f32*);
extern "C" u32 NpComputeSphere__FR8NxSphereUiPC6NxVec3(NpSphere*, u32, NxVec3*);
extern "C" bool NpFastComputeSphere__FR8NxSphereUiPC6NxVec3(NpSphere*, u32, NxVec3*);
extern "C" void NpMergeSpheres__FR8NxSphereRC8NxSphereRC8NxSphere(NpSphere*, NpSphere*, NpSphere*);
extern "C" void NpNormalToTangents__FRC6NxVec3R6NxVec3R6NxVec3(NxVec3*, NxVec3*, NxVec3*);
extern "C" bool NpDiagonalizeInertiaTensor__FRC7NxMat33R6NxVec3R7NxMat33(NxMat33*, NxVec3*, NxMat33*);
extern "C" void NpFindRotationMatrix__FRC6NxVec3RC6NxVec3R7NxMat33(NxVec3*, NxVec3*, NxMat33*);
extern "C" void NpComputeBounds__FR6NxVec3R6NxVec3UiPC6NxVec3(NxVec3*, NxVec3*, u32, NxVec3*);
extern "C" u32 NpCrc32__FPCvUi(void*, u32);
extern "C" bool NpRayAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
extern "C" u32 NpRayAABBIntersect2__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3Rf(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*, f32*);
extern "C" bool NpSegmentBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
extern "C" bool NpSegmentOBBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxMat33*);
extern "C" bool NpRayOBBIntersect__FRC5NxRayRC6NxVec3RC6NxVec3RC7NxMat33(NpRay*, NxVec3*, NxVec3*, NxMat33*);
extern "C" bool NpSegmentAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(NxVec3*, NxVec3*, NxVec3*, NxVec3*);
extern "C" bool NpTriBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(NxVec3*, NxVec3*, NxVec3*, NxVec3*, NxVec3*);
extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
extern "C" void setScene__7NpSceneFP7NvScene(NpScene* scene, NvScene* core); // NpScene.cpp: keeps the core scene
extern "C" bool loadFromDesc__7NpSceneFRC11NxSceneDesc(NpScene* scene, const NxSceneDesc* desc); // NpScene.cpp: the loader
extern "C" NvScene* getScene__7NpSceneFv(NpScene* scene); // NpScene.cpp: the core scene
extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp

inline void* NpPhysicsSDK::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline void NpPhysicsSDK::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NpPhysicsSDK::NpPhysicsSDK(void*)
{
    gNpPhysicsSDK = this;
    sPxNameEntries = 0;
    mCoreSDK = NxCreateCoreSDK(gNpFoundationSDK);
}

NpPhysicsSDK::~NpPhysicsSDK()
{
    if (sPxNameEntries) {
        delete sPxNameEntries;
        sPxNameEntries = 0;
    }
    NxScene** scenes = mScenes.mBegin;
    u32 count = mScenes.size();
    for (u32 i = 0; i < count; i++) {
        if (scenes[i]) {
            delete static_cast<NpScene*>(scenes[i]); // the scene interface's destructor is protected
            scenes[i] = 0;
        }
    }
    NxHeightFieldInterface** heightFields = mHeightFields.mBegin;
    u32 nbHeightFields = mHeightFields.size();
    for (u32 i = 0; i < nbHeightFields; i++) {
        if (heightFields[i]) {
            delete heightFields[i];
        }
    }
    mCoreSDK->release();
}

void NpPhysicsSDK::release()
{
    if (gNpPhysicsSDK) {
        delete gNpPhysicsSDK;
        gNpPhysicsSDK = 0;
        if (gNpFoundationSDK) {
            gNpFoundationSDK->release();
        }
        gNpFoundationSDK = 0;
    }
}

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

inline void* NpScene::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

inline void* NpHeightField::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

// The SDK's write lock: the lock word of every scene is taken in turn; the destructor releases those taken.
// A method whose lock is refused reports it and returns.
struct sSdkWriteLock {
    u32 mCount;
    sSdkWriteLock()
        : mCount(0)
    {
    }
    ~sSdkWriteLock()
    {
        for (u32 i = 0; i < mCount; i++) {
            unlock__7NxMutexFv(static_cast<NpScene*>(gNpPhysicsSDK->mScenes[i])->ReadWriteMutex::mApiLock);
        }
    }
};

#define SDK_WRITE_LOCK(lock, line, failed)                                                                        \
    sSdkWriteLock lock;                                                                                           \
    for (u32 i = 0; i < gNpPhysicsSDK->getNbScenesFast(); i++) {                         \
        if (!trylock__7NxMutexFv(static_cast<NpScene*>(gNpPhysicsSDK->mScenes[i])->ReadWriteMutex::mApiLock)) {                \
            PxReportError(2, "NpPhysicsSDK.cpp", line, 0,                                                         \
                          "PhysicsSDK: WriteLock is still aquired. Procedure call skipped to avoid a deadlock!"); \
            return failed;                                                                                        \
        }                                                                                                         \
        lock.mCount++;                                                                                            \
    }

bool NpPhysicsSDK::setParameter(int parameter, f32 value)
{
    SDK_WRITE_LOCK(lock, 0xBA, false);
    return mCoreSDK->setParameter((NxParameter)parameter, value);
}

f32 NpPhysicsSDK::getParameter(int parameter)
{
    return mCoreSDK->getParameter((NxParameter)parameter);
}

NxScene* NpPhysicsSDK::createScene(const NxSceneDesc* sceneDesc)
{
    SDK_WRITE_LOCK(lock, 0xD8, 0);
    NpScene* scene = new (0x37) NpScene;
    if (!scene) {
        return 0;
    }
    NvSceneDesc desc;
    desc.mGravity = sceneDesc->gravity;
    desc.mpUserTriggerReport = sceneDesc->userTriggerReport;
    desc.mpUserContactReport = sceneDesc->userContactReport;
    if (sceneDesc->maxBounds) {
        desc.mMaxBounds = *sceneDesc->maxBounds;
    }
    if (sceneDesc->limits) {
        desc.mLimits[0] = sceneDesc->limits->maxNbActors;
        desc.mLimits[1] = sceneDesc->limits->maxNbBodies;
        desc.mLimits[2] = sceneDesc->limits->maxNbStaticShapes;
        desc.mLimits[3] = sceneDesc->limits->maxNbDynamicShapes;
        desc.mLimits[4] = sceneDesc->limits->maxNbJoints;
    }
    desc.mpNpScene = scene;
    desc.mTimeStep = 0.0f;
    desc.mFlags = sceneDesc->flags;
    if (sceneDesc->customScheduler) {
        desc.mpScheduler = (void*)sceneDesc->customScheduler;
    } else {
        desc.mpScheduler = &scene->mScheduler;
    }
    NvScene* core = (NvScene*)mCoreSDK->createScene(&desc, sceneDesc->simType, 0, 0);
    if (!core) {
        delete scene;
        return 0;
    }
    setScene__7NpSceneFP7NvScene(scene, core);
    loadFromDesc__7NpSceneFRC11NxSceneDesc(scene, sceneDesc);
    NxScene* added = scene;
    mScenes.pushBack(added);
    return scene;
}

void NpPhysicsSDK::releaseScene(NxScene* scene)
{
    SDK_WRITE_LOCK(lock, 0x11D, );
    getScene__7NpSceneFv(static_cast<NpScene*>(scene));
    u32 count = mScenes.size();
    for (u32 i = 0; i < count; i++) {
        if (mScenes[i] == scene) {
            mScenes.replaceWithLast(i);
            if (lock.mCount) {
                lock.mCount--;
            }
            unlock__7NxMutexFv(static_cast<NpScene*>(scene)->ReadWriteMutex::mApiLock);
            if (scene) {
                delete static_cast<NpScene*>(scene);
            }
            return;
        }
    }
    PxReportError(2, "NpPhysicsSDK.cpp", 0x137, 0, "PhysicsSDK::releaseScene: double deletion detected!");
}

u32 NpPhysicsSDK::getNbScenes() const
{
    return mScenes.mEnd - mScenes.mBegin;
}

NxScene* NpPhysicsSDK::getScene(u32 index)
{
    return mScenes.mBegin[index];
}

NxHeightFieldInterface* NpPhysicsSDK::createHeightField(const NxHeightFieldDesc* desc)
{
    SDK_WRITE_LOCK(lock, 0x1DE, 0);
    HeightField* core = (HeightField*)mCoreSDK->createHeightField();
    if (!core) {
        return 0;
    }
    NxHeightFieldInterface* heightField = new (0x3A) NpHeightField(core);
    if (heightField) {
        core->setNpHeightField((int)heightField);
    } else {
        core->release();
        return 0;
    }
    if (!core->load((void*)desc)) {
        if (heightField) {
            delete heightField;
        }
        return 0;
    }
    mHeightFields.pushBack(heightField);
    return (NxHeightFieldInterface*)core->getNpHeightField();
}

void NpPhysicsSDK::releaseHeightField(NxHeightFieldInterface* heightField)
{
    SDK_WRITE_LOCK(lock, 0x203, );
    if (static_cast<NpHeightField*>(heightField)->mInstanceCount) {
        PxReportError(2, "NpPhysicsSDK.cpp", 0x209, 0, "PhysicsSDK::releaseHeightField: instances of this heightfield still exist!");
        return;
    }
    u32 count = mHeightFields.size();
    for (u32 i = 0; i < count; i++) {
        if (mHeightFields[i] == heightField) {
            mHeightFields.replaceWithLast(i);
            if (heightField) {
                delete heightField;
            }
            return;
        }
    }
    PxReportError(2, "NpPhysicsSDK.cpp", 0x21C, 0,
                  "PhysicsSDK::releaseHeightField: can't delete heightfield: shape instances still exist or already deleted!");
}

extern "C" char* getName(const void* object)
{
    if (sPxNameEntries == 0 || object == 0) {
        return 0;
    }
    u32 count = sizeOf(*sPxNameEntries);
    sPxNameEntry* entry = sPxNameEntries->mBegin;
    for (u32 i = 0; i != count; i++, entry++) {
        if (entry->mObject == object) {
            return entry->mName;
        }
    }
    return 0;
}

// names an object (the name table's entry replaced, removed for a null name, or appended)
extern "C" bool setName__12NpPhysicsSDKFPCvPCc(void* object, char* name)
{
    if (object == 0) {
        return false;
    }
    if (name == 0 && sPxNameEntries == 0) {
        return true;
    }
    if (sPxNameEntries == 0) {
        sPxNameEntries = new (0x1D) sPxNameTable;
    }
    sPxNameEntry* entries = sPxNameEntries->mBegin;
    u32 count = sPxNameEntries->size();
    for (u32 i = 0; i < count; i++) {
        if (entries[i].mObject == object) {
            if (name) {
                entries[i].mName = name;
            } else {
                sPxNameEntries->replaceWithLast(i);
                if (sPxNameEntries->size() == 0 && sPxNameEntries) {
                    delete sPxNameEntries;
                    sPxNameEntries = 0;
                }
            }
            return true;
        }
    }
    sPxNameTable* table = sPxNameEntries;
    sPxNameEntry added;
    added.mObject = object;
    added.mName = name;
    table->pushBack(added);
    return true;
}

NxFoundationSDK* NpPhysicsSDK::getFoundationSDK()
{
    return gNpFoundationSDK;
}

extern "C" void* PxCreatePhysicsSdk(u32 version, NxUserAllocator* allocator, NxUserOutputStream* stream, void* descriptor)
{
    if (version != 0x02040100) {
        return 0;
    }
    if (gNpFoundationSDK == 0) {
        gNpFoundationSDK = createFoundationSDK(0x02040100, stream, allocator);
        if (gNpFoundationSDK == 0) {
            return 0;
        }
    }
    if (gNpPhysicsSDK == 0) {
        new (0x3B) NpPhysicsSDK(descriptor);
    }
    return gNpPhysicsSDK;
}

u32 NpPhysicsSDK::getInternalVersion(u32* major, u32* minor, u32* build) const
{
    *major = 4;
    *minor = 2;
    *build = 0;
    return 0xF1;
}

extern "C" void* PxGetUtilityLibrary()
{
    return &gNpUtilLib;
}

NxInterfaceStats* NpPhysicsSDK::getInterface()
{
    return this;
}

int NpPhysicsSDK::getHeapSize(u32* a, u32* b)
{
    *a = 0;
    *b = 0;
    return 0;
}

u32 NpPhysicsSDK::getHWVersion()
{
    return 0;
}

// the utility library's methods, each forwarding to one function (arguments without this)
inline bool NpUtilLib::NxBuildSmoothNormals(u32 a, u32 b, NxVec3* c, u32* d, u16* e, NxVec3* f, int g)
{
    return NpBuildSmoothNormals(a, b, c, d, e, f, g);
}

inline bool NpUtilLib::NxSweptSpheresIntersect(NpSphere* a, NxVec3* b, NpSphere* c, NxVec3* d)
{
    return PxSweptSpheresIntersect(a, b, c, d);
}

inline bool NpUtilLib::NxRayTriIntersect(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxVec3* e, f32* f, f32* g, f32* h, bool i)
{
    return PxRayTriIntersect(a, b, c, d, e, f, g, h, i);
}

inline u32 NpUtilLib::NxRayCapsuleIntersect(NxVec3* a, NxVec3* b, NpCapsule* c, f32* d)
{
    return NpRayCapsuleIntersect(a, b, c, d);
}

inline bool NpUtilLib::NxRayOBBIntersect(NpRay* a, NxVec3* b, NxVec3* c, NxMat33* d)
{
    return NpRayOBBIntersect__FRC5NxRayRC6NxVec3RC6NxVec3RC7NxMat33(a, b, c, d);
}

inline bool NpUtilLib::NxSegmentAABBIntersect(int a, NxVec3* b, NxVec3* c, NxVec3* d)
{
    // the second point is passed as both first arguments; the first is not read
    return NpSegmentAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(b, b, c, d);
}

inline bool NpUtilLib::NxSegmentOBBIntersect(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxMat33* e)
{
    return NpSegmentOBBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33(a, b, c, d, e);
}

inline u32 NpUtilLib::NxRayAABBIntersect2(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxVec3* e, f32* f)
{
    return NpRayAABBIntersect2__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3Rf(a, b, c, d, e, f);
}

inline bool NpUtilLib::NxRayAABBIntersect(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxVec3* e)
{
    return NpRayAABBIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(a, b, c, d, e);
}

inline bool NpUtilLib::NxSegmentBoxIntersect(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxVec3* e)
{
    return NpSegmentBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3R6NxVec3(a, b, c, d, e);
}

inline bool NpUtilLib::NxRaySphereIntersect(NxVec3* a, NxVec3* b, NxVec3* c, f32* d, NxVec3* e, f32 f, f32 g)
{
    return NpRaySphereIntersect(a, b, c, d, e, f, g);
}

inline bool NpUtilLib::NxRayPlaneIntersect(NpRay* a, NpPlane* b, f32* c, NxVec3* d)
{
    return NpRayPlaneIntersect(a, b, c, d);
}

inline void NpUtilLib::NxSegmentPlaneIntersect(NxVec3* a, NxVec3* b, NpPlane* c, f32* d, NxVec3* e)
{
    NpSegmentPlaneIntersect(a, b, c, d, e);
}

inline u32 NpUtilLib::NxSeparatingAxis(NxVec3* a, NxVec3* b, NxMat33* c, NxVec3* d, NxVec3* e, NxMat33* f, int g)
{
    return PxSeparatingAxis(a, b, c, d, e, f, g);
}

inline bool NpUtilLib::NxTriBoxIntersect(NxVec3* a, NxVec3* b, NxVec3* c, NxVec3* d, NxVec3* e)
{
    return NpTriBoxIntersect__FRC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3RC6NxVec3(a, b, c, d, e);
}

inline bool NpUtilLib::NxBoxBoxIntersect(NxVec3* a, NxVec3* b, NxMat33* c, NxVec3* d, NxVec3* e, NxMat33* f, int g)
{
    return NpBoxBoxIntersect(a, b, c, d, e, f, g);
}

inline void NpUtilLib::NxJointDesc_SetGlobalAxis(NpJointDesc* a, const NxVec3* b)
{
    NpJointDesc_SetGlobalAxis__FR11NxJointDescRC6NxVec3(a, b);
}

inline void NpUtilLib::NxJointDesc_SetGlobalAnchor(NpJointDesc* a, const NxVec3* b)
{
    NpJointDesc_SetGlobalAnchor__FR11NxJointDescRC6NxVec3(a, b);
}

inline void NpUtilLib::NxComputeSphereInertiaTensor(NxVec3* a, int b, f32 c, f32 d)
{
    NpComputeSphereInertiaTensor(a, b, c, d);
}

inline void NpUtilLib::NxComputeBoxInertiaTensor(NxVec3* a, f32 b, f32 c, f32 d, f32 e)
{
    NpComputeBoxInertiaTensor(a, b, c, d, e);
}

inline f32 NpUtilLib::NxComputeConeDensity(f32 a, f32 b, f32 c)
{
    return NpComputeConeDensity(a, b, c);
}

inline f32 NpUtilLib::NxComputeConeMass(f32 a, f32 b, f32 c)
{
    return NpComputeConeMass(a, b, c);
}

inline f32 NpUtilLib::NxComputeCylinderDensity(f32 a, f32 b, f32 c)
{
    return NpComputeCylinderDensity(a, b, c);
}

inline f32 NpUtilLib::NxComputeCylinderMass(f32 a, f32 b, f32 c)
{
    return NpComputeCylinderMass(a, b, c);
}

inline f32 NpUtilLib::NxComputeEllipsoidDensity(NxVec3* a, f32 b)
{
    return PxEllipsoidDensityFromMass(a, b);
}

inline f32 NpUtilLib::NxComputeEllipsoidMass(NxVec3* a, f32 b)
{
    return PxEllipsoidMassFromDensity(a, b);
}

inline f32 NpUtilLib::NxComputeBoxDensity(NxVec3* a, f32 b)
{
    return PxBoxDensityFromMass(a, b);
}

inline f32 NpUtilLib::NxComputeBoxMass(NxVec3* a, f32 b)
{
    return PxBoxMassFromDensity(a, b);
}

inline f32 NpUtilLib::NxComputeSphereDensity(f32 a, f32 b)
{
    return NpComputeSphereDensity(a, b);
}

inline f32 NpUtilLib::NxComputeSphereMass(f32 a, f32 b)
{
    return NpComputeSphereMass(a, b);
}

inline u32 NpUtilLib::NxCrc32(void* a, u32 b)
{
    return NpCrc32__FPCvUi(a, b);
}

inline void NpUtilLib::NxComputeBounds(NxVec3* a, NxVec3* b, u32 c, NxVec3* d)
{
    NpComputeBounds__FR6NxVec3R6NxVec3UiPC6NxVec3(a, b, c, d);
}

inline void NpUtilLib::NxFindRotationMatrix(NxVec3* a, NxVec3* b, NxMat33* c)
{
    NpFindRotationMatrix__FRC6NxVec3RC6NxVec3R7NxMat33(a, b, c);
}

inline bool NpUtilLib::NxDiagonalizeInertiaTensor(NxMat33* a, NxVec3* b, NxMat33* c)
{
    return NpDiagonalizeInertiaTensor__FRC7NxMat33R6NxVec3R7NxMat33(a, b, c);
}

inline void NpUtilLib::NxNormalToTangents(NxVec3* a, NxVec3* b, NxVec3* c)
{
    NpNormalToTangents__FRC6NxVec3R6NxVec3R6NxVec3(a, b, c);
}

inline void NpUtilLib::NxMergeSpheres(NpSphere* a, NpSphere* b, NpSphere* c)
{
    NpMergeSpheres__FR8NxSphereRC8NxSphereRC8NxSphere(a, b, c);
}

inline bool NpUtilLib::NxFastComputeSphere(NpSphere* a, u32 b, NxVec3* c)
{
    return NpFastComputeSphere__FR8NxSphereUiPC6NxVec3(a, b, c);
}

inline u32 NpUtilLib::NxComputeSphere(NpSphere* a, u32 b, NxVec3* c)
{
    return NpComputeSphere__FR8NxSphereUiPC6NxVec3(a, b, c);
}

inline f32 NpUtilLib::NxComputeSquareDistance(NpSegment* a, NxVec3* b, f32* c)
{
    return NpComputeSquareDistance__FRC9NxSegmentRC6NxVec3Pf(a, b, c);
}

inline f32 NpUtilLib::NxComputeDistanceSquared(NpRay* a, NxVec3* b, f32* c)
{
    return NpComputeDistanceSquared__FRC5NxRayRC6NxVec3Pf(a, b, c);
}

inline int NpUtilLib::NxIntCeil(f32* a)
{
    return NpIntCeil__FRCf(a);
}

inline int NpUtilLib::NxIntFloor(f32* a)
{
    return NpIntFloor__FRCf(a);
}

inline int NpUtilLib::NxIntChop(f32* a)
{
    return NpIntChop__FRCf(a);
}

inline void NpUtilLib::NxSetFPUExceptions(int a)
{
    NpSetFPUExceptions__Fb(a);
}

inline void NpUtilLib::NxSetFPURoundingNear()
{
    NpSetFPURoundingNear__Fv();
}

inline void NpUtilLib::NxSetFPURoundingDown()
{
    NpSetFPURoundingDown__Fv();
}

inline void NpUtilLib::NxSetFPURoundingUp()
{
    NpSetFPURoundingUp__Fv();
}

inline void NpUtilLib::NxSetFPURoundingChop()
{
    NpSetFPURoundingChop__Fv();
}

inline void NpUtilLib::NxSetFPUPrecision64()
{
    NpSetFPUPrecision64__Fv();
}

inline void NpUtilLib::NxSetFPUPrecision53()
{
    NpSetFPUPrecision53__Fv();
}

inline void NpUtilLib::NxSetFPUPrecision24()
{
    NpSetFPUPrecision24__Fv();
}

inline void NpUtilLib::NxComputeBoxAroundCapsule(NpCapsule* a, NpBox* b)
{
    NpComputeBoxAroundCapsule__FRC9NxCapsuleR5NxBox(a, b);
}

inline u32* NpUtilLib::NxBoxVertexToQuad(u32 a)
{
    return NpBoxVertexToQuad__FUi(a);
}

inline u32* NpUtilLib::NxGetBoxQuads()
{
    return NpGetBoxQuads__Fv();
}

inline bool NpUtilLib::NxIsBoxAInsideBoxB(NpBox* a, NpBox* b)
{
    return NpIsBoxAInsideBoxB__FRC5NxBoxRC5NxBox(a, b);
}

inline void NpUtilLib::NxComputeCapsuleAroundBox(NpBox* a, NpCapsule* b)
{
    NpComputeCapsuleAroundBox__FRC5NxBoxR9NxCapsule(a, b);
}

inline void NpUtilLib::NxComputeBoxWorldEdgeNormal(NpBox* a, u32 b, NxVec3* c)
{
    NpComputeBoxWorldEdgeNormal__FRC5NxBoxUiR6NxVec3(a, b, c);
}

inline NxVec3* NpUtilLib::NxGetBoxLocalEdgeNormals()
{
    return NpGetBoxLocalEdgeNormals__Fv();
}

inline u32* NpUtilLib::NxGetBoxTriangles()
{
    return NpGetBoxTriangles__Fv();
}

inline s32* NpUtilLib::NxGetBoxEdgesAxes()
{
    return NpGetBoxEdgesAxes__Fv();
}

inline u32* NpUtilLib::NxGetBoxEdges()
{
    return NpGetBoxEdges__Fv();
}

inline bool NpUtilLib::NxComputeBoxVertexNormals(NpBox* a, NxVec3* b)
{
    return NpComputeBoxVertexNormals__FRC5NxBoxP6NxVec3(a, b);
}

inline bool NpUtilLib::NxComputeBoxPoints(NpBox* a, NxVec3* b)
{
    return NpComputeBoxPoints__FRC5NxBoxP6NxVec3(a, b);
}

inline bool NpUtilLib::NxComputeBoxPlanes(NpBox* a, NpPlane* b)
{
    return NpComputeBoxPlanes__FRC5NxBoxP7NxPlane(a, b);
}

inline void NpUtilLib::NxCreateBox(NpBox* a, NxBounds3* b, NxMat34* c)
{
    NpCreateBox__FR5NxBoxRC9NxBounds3RC7NxMat34(a, b, c);
}

inline bool NpUtilLib::NxBoxContainsPoint(NpBox* a, NxVec3* b)
{
    return NpBoxContainsPoint__FRC5NxBoxRC6NxVec3(a, b);
}
