// Scene.cpp: the scene: construction, destruction, the step, its actors, joints, materials, pairs and lists.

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

// The record the scene's broken-joint list holds.
struct sJointBreakRecord {
    sJointBreakRecord(NvJoint& joint, f32 impulse)
        : joint(&joint)
        , impulse(impulse)
    {
    }
    static void* operator new(unsigned long size, int type)
    {
        return gPxAllocator->malloc(size, type);
    }
  sJointBreakRecord* next;
  NvJoint* joint;
  f32 impulse;
};
extern "C" void sceneAddToDeadJointList(Scene* scene, Joint* joint);                              // links it into the dead joint list
extern "C" void sceneQueueEvent(Scene* scene, sJointBreakRecord* record);                // links it into the queued events

inline void Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// Material.cpp: the core material.

inline void Material::operator delete(void* block)
{
    gPxAllocator->free(block);
}

#include "physx/OpcodePruner.h"

extern "C" void sceneRemoveShapeReferences(Scene* self, Shape* shape);

// The solver's body record (allocator type 0x27 for its arrays)
class SolverBody : public SolverBodyData {
public:
    SolverBody();
    ~SolverBody();
    static void* operator new[](unsigned long size)
    {
        return gPxAllocator->malloc(size, 0x27);
    }
    static void operator delete(void* block)
    {
        gPxAllocator->free(block);
    }
    static void operator delete[](void* block);

  u32 mSolverIterationCount; // the solver iterations its rows take part in (generalSolver: while above them)
};

#include "physx/SolverCore.h"
#include "physx/SphereShape.h"
#include "physx/SphericalJoint.h"

struct NvShapeDesc; // the shape record (NvShapeDesc.h, below)
#include "physx/NxRaycastHit.h"

// The spherical joint's description after NvJointDesc's (its twist limit pair copied whole)
struct JointLimitPairDesc {
  NvJointLimitDesc low;
  NvJointLimitDesc high;
};

struct SphericalJointDesc {
  NvJointLimitDesc swingLimit;
  JointLimitPairDesc twistLimit;
  NvSpringDesc twistSpring;
  NvSpringDesc swingSpring;
  NvSpringDesc jointSpring;
  NxVec3 swingAxis;
  u32 projectionMode;
  f32 projectionDistance;
  u32 flags;
};
extern "C" void setShape__4BodyFP5Shape(Body* self, Shape* shape);                // Body.cpp
extern "C" int sceneRemoveShapeFromBroadPhase(Scene* scene, Shape* shape); // the scene's shape removal

// A group's solver bodies (GroupSolveContext)
struct SolverBodyPool {
  SolverBody* bodies;
  u32 capacity;
  u32 count;
  u32 maxIterations; // the most solver iterations a body asks for
  SolverCore* solver; // its allocate / free calls hold the bodies' array
  SolverBody* staticBody; // one all-zero body (made by the scene's constructor)
  SolverCore* rowSolver;
  void* rows;
  u32 rowCapacity;
  u32 rowCount;
  u32 arrayBegin;
  u32 arrayEnd;
  u32 arrayCapacityEnd;
  u8 pad_34[4];
};

// ---- the pulley and revolute joint cores' members and their Np thunks, the solver's small vector helpers,
// NxMat33's out of line members ----

#include "physx/PulleyJoint.h"

#include "physx/NpJointDesc.h"

// The pulley part of a joint description (NvJointPulleyDesc): the pulleys, the rope's distance,
// stiffness and ratio, the motor, the flags
struct sPulleyJointCoreDesc {
  NxVec3 pulley[2];
  f32 distance;
  f32 stiffness;
  f32 ratio;
  NxMotorDesc motor;
  u32 flags;
};

// The revolute joint core: its members as C symbols
#include "physx/RevoluteJoint.h"

// The core's revolute description (NxRevoluteJointDesc's own part)
struct sRevoluteJointCoreDesc {
  NxJointLimitPairDesc limit;
  NxMotorDesc motor;
  NxSpringDesc spring;
  int projectionMode;
  f32 projectionDistance;
  f32 projectionAngle;
  int flags;
};

// ---- the scene's small members ----

// The broad phase's and the scene statistics' members the scene forwards to
extern "C" u32 getNbStaticShapes__10BroadPhaseCFv(const BroadPhase* self);
extern "C" u32 getNbDynamicShapes__10BroadPhaseCFv(const BroadPhase* self);
extern "C" u32 getNbDynamicSubShapes__10BroadPhaseCFv(const BroadPhase* self);
extern "C" Shape* getStaticShape__10BroadPhaseCFUi(const BroadPhase* self, u32 i);
extern "C" Shape* getDynamicShape__10BroadPhaseCFUi(const BroadPhase* self, u32 i);
extern "C" void purgeAllPairs__10BroadPhaseFv(BroadPhase* self);
extern "C" void* addRawBounds__10BroadPhaseFRC9NxBounds3(BroadPhase* self, const NxBounds3* bounds); // a box made
extern "C" void removeRawBounds__10BroadPhaseFR11NvRawBounds(BroadPhase* self, void* box);                 // a box deleted
extern "C" void readOut__10SceneStatsCFR12NxSceneStats(const SceneStatsData* self, NxSceneStats* stats);
extern "C" void lock__7NxMutexFv(NxMutex* lock); // the lock / unlock pair on the scene's lock
extern "C" void unlock__7NxMutexFv(NxMutex* lock);
extern "C" sPxPairManagerEntry* findPair__11PairManagerCFUsUs(PairManager* self, u32 id0, u32 id1); // Observable.cpp
// Observable.cpp
extern "C" sPxPairManagerEntry* PxIdPairTableInsert(PairManager* self, u32 id0, u32 id1, u32 value, int overwrite);
extern "C" void sceneSetU32CollisionFlag(Scene* self, u32 a, u32 b, int c);

// each body chain's actors after the solver (postSolve with the step and its inverse)
extern "C" void postSolve__4BodyFf(Body* self, f32 dt, f32 invDt);

extern "C" void init__10BroadPhaseFPC9NxBounds3UiUiP10NPhaseCore(BroadPhase* self, u32 a, int b, int c, NPhaseCoreSingle* d); // the broad phase's initialisation

// The joint creators: allocated (the SDK's allocator, a type each), constructed
// from Joint's and the kind's descriptions, the joint interface registered with addJoint and returned
extern "C" Joint* __ct__14PrismaticJointFRC11NvJointDescRC20NvJointPrismaticDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the prismatic joint
extern "C" Joint* __ct__16CylindricalJointFRC11NvJointDescRC22NvJointCylindricalDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the cylindrical joint
extern "C" Joint* __ct__16PointOnLineJointFRC11NvJointDescRC22NvJointPointOnLineDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the point-on-line joint
extern "C" Joint* __ct__17PointInPlaneJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the point-in-plane joint
extern "C" Joint* __ct__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the fixed joint
extern "C" Joint* __ct__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc(RevoluteJoint* self, const NvJointDesc& desc, const sRevoluteJointCoreDesc* revolute); // the revolute joint
extern "C" Joint* __ct__13DistanceJointFRC11NvJointDescRC19NvJointDistanceDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the distance joint
struct sPulleyJointCoreDesc;
extern "C" Joint* __ct__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(PulleyJoint* self, const NvJointDesc& desc, const sPulleyJointCoreDesc* pulley); // the pulley joint
extern "C" Joint* __ct__7D6JointFRC11NvJointDescRC16sD6JointCoreDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the D6 joint

// The body's constructor and the scene's registration of it
extern "C" Body* __ct__4BodyFP5ScenePC10NvBodyDescPv(void* self, Scene* scene, const void* record,
                                                                           void* userData);
extern "C" void sceneAddBody(Scene* self, Body* body);

extern "C" u32 getNbStaticSubShapes__10BroadPhaseCFv(const BroadPhase* self);

// An effector as the scene's list holds it (NvSpringAndDamperEffector; the list is linked through next, prepareForStep
// prepares it for the step)
class SpringAndDamperEffector {
public:
    virtual void release();
    virtual void getScene();
    virtual void getNpEffector();
    virtual void getNext();
    virtual void setBodies();
    virtual void setLinearSpring();
    virtual void getLinearSpring();
    virtual void setLinearDamper();
    virtual void getLinearDamper();
    virtual void getBody0();
    virtual void getBody1();
    virtual void getPos0();
    virtual void getPos1();
    virtual void saveToDesc();
    virtual void loadFromDesc();
    virtual void isValid();
    virtual void prepareForStep(); // called by prepareEffectors

  u8 pad_04[0x14];
  SpringAndDamperEffector* next;
};

extern "C" void addSubShape__10BroadPhaseFR5Shapeb(BroadPhase* self, void* a, void* b); // the broad phase's
extern "C" void sceneGrowMeshTags(Scene* self, u32 count);

// The pair table's removal (Observable.cpp)
extern "C" int PxIdPairTableRemove(PairManager* self, u32 id0, u16 id1, u32* value);
extern "C" void growContextBuffers__16NPhaseCoreSingleFUi(NPhaseCoreSingle* self, u32 count); // grows the near phase core's context buffers
extern "C" void InitSharedArrays__Q26Opcode13PruningEngineFUiPUi(BroadPhase* self, u32 capacity, int b); // the broad phase's

#include "physx/GroupSolveCore.h"
#include "physx/NvSceneDesc.h"

extern "C" void sceneReleaseTagData(Scene* self);                              // below
extern "C" void deleteAllShapes__10BroadPhaseFv(BroadPhase* self); // BroadPhase.cpp
extern "C" void release__10BroadPhaseFv(BroadPhase* self);                     // BroadPhase.cpp: the broad phase's engine released
extern "C" void purge(PairManager* self);                           // Observable
extern "C" void scenePurgePairs(Scene* self);                              // below

// The NxArray growth the SDK inlines
template <class T>
static inline void copyElements(T* from, T* end, T* to)
{
    for (; from != end; from++) {
        *to++ = *from;
    }
}

// Appends to an array; a full one first moves to a block of (size + 1) * 2 elements.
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

template <class T, class A>
static inline void reserve(NxArray<T, A>& array, u32 capacity)
{
    if (capacityOf(array) < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyElements(array.mBegin, array.mEnd, block);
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

// The copy with the end bound first, through its own pointer
template <class T>
static inline void copyEndFirst(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

// The same with the copy written as (destination, last, first)
template <class T, class A>
static inline void reserveB(NxArray<T, A>& array, u32 capacity)
{
    if (capacityOf(array) < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyEndFirst(block, array.mEnd, array.mBegin);
        NxArray<T, A>::destroyRange(array.mBegin, array.mEnd);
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

// The growth with the byte size a local, the end as block + bytes (the Scene constructor's)
template <class T, class A>
static inline void reserveBytes(NxArray<T, A>& array, u32 capacity)
{
    if (capacityOf(array) < capacity) {
        u32 bytes = capacity * sizeof(T);
        T* block = (T*)A::malloc(bytes);
        NxArray<T, A>::copy(array.mBegin, array.mEnd, block);
        for (T* element = array.mBegin; element != array.mEnd; element++) {
            element->~T();
        }
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = (T*)((u8*)block + bytes);
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void pushBackBytes(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        reserveBytes(array, (1 + sizeOf(array)) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}

// The SDK's NxBounds3::isEmpty
static inline bool isEmpty(const NxBounds3& bounds)
{
    if (bounds.min.x < bounds.max.x) {
        return false;
    }
    if (bounds.min.y < bounds.max.y) {
        return false;
    }
    if (bounds.min.z < bounds.max.z) {
        return false;
    }
    return true;
}

extern "C" void* __vt__20GroupSolveCoreSingle[]; // the group solver's table
extern "C" void sceneSetLimits(Scene* self, const int* limits); // below
extern "C" int sceneInitBroadPhase(Scene* self, u32 bounds);        // below

// NxPairFlag (2.x NxScene.h): a shape pair and its flags, as getPairFlagArray fills them
class NxPairFlag {
public:
  void* objects[2];
  u32 flags;
};

extern "C" void addActor__10BroadPhaseFR5Shapeb(BroadPhase* self, Shape* shape, bool dynamic);
extern "C" void shapeRemoveFromScene(Shape* shape); // removes the shape from its scene

// The SDK's NxContactPair: the two actors, the pair's contact stream and its force sums
struct NxContactPair {
  int actors[2];
  const udword* stream;
  NxVec3 sumNormalForce;
  NxVec3 sumFrictionForce;
};

// The user's contact report: its first virtual takes the pair and the events
class NxUserContactReport {
public:
    virtual void onContactNotify(NxContactPair& pair, u32 events) = 0;
};

// ---- ICE Container's out of line inlines, the plane shape's members, the point-in-plane / point-on-line /
// prismatic joint cores' small members and Np thunks, the pulley core's motor ----

#include "physx/PlaneShape.h"

#include "physx/NvShapeDesc.h"

// ---- the scene's queries on the broad phase's pruning engine: the overlaps, the cull, the ray casts ----

#include "physx/NxToIce.h"

#include "physx/OpcodeCollider.h"

// A world-space triangle (the SDK's NxTriangle)
struct WorldTriangle {
    WorldTriangle() {}
    WorldTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c)
    {
        verts[0] = a;
        verts[1] = b;
        verts[2] = c;
    }

  NxVec3 verts[3];
};

// ---- the ray casts: the engine's stab calls one of the callbacks below with each pruned object its ray meets; a
// callback returns false to stop ----

// The user's ray cast report (NxUserRaycastReport): slot 0 takes each hit, false stops
class NxUserRaycastReport {
public:
    virtual bool onHit(const NxRaycastHit& hit);
};

#include "physx/Articulation.h"

// ---- the scene: constructor, destructor, simulation and registration ----

extern "C" void __ct__10NxFPUGuardFv(u32* guard); // the FPU state saved
extern "C" void ResetFPU(u32* guard);
extern "C" void __dt__10NxFPUGuardFv(u32* guard, int flag); // the guard's destructor
extern "C" void sceneSimulateStep(Scene* self);

// The next-joint link of a joint (the scene's joint lists)
static inline Joint*& nextJoint(Joint* joint)
{
    return *(Joint**)&joint->mpNextInScene;
}

extern "C" void integrate__4BodyFf(Body* self, f32 dt, f32 invDt);
extern "C" void updateActorOnBody2WorldChange__4BodyFb(Body* self, int notify); // Body.cpp

// The contact report receiver: hands on each record of the contact report stream
class ContactReportReceiver {
public:
    virtual void onContactNotify(void* record, u32 type) = 0;
};

// A record's payload (what the receiver gets): data points at the extra bytes that follow the record when it has any
struct sPxContactReportPayload {
  u32 actors[2];
  void* extra;
  u32 sumForces[6];
  u32 extraSize;
};

// A record of the contact report stream: a type word, then the payload
struct sPxContactReportRecord {
  u32 type;
  sPxContactReportPayload payload;
};

// What a trigger pair points at twice (slot 5 gives the user's object)
class TriggerPairShape {
public:
    virtual void release() = 0;
    virtual void getType() = 0;
    virtual void getNvBody() = 0;
    virtual void getNpShape() = 0;
    virtual void getNxShapes() = 0;
    virtual void* getNxShape() = 0;
};

// The user trigger report: told of each trigger pair
class UserTriggerReport {
public:
    virtual void onTrigger(void* a, void* b, int value) = 0;
};

extern "C" void purgeObsoletePairs__10BroadPhaseFv(BroadPhase* self);

extern "C" bool isAwakeGroupRoot__4BodyFv(Body* self); // Body.cpp
extern "C" void broadPhaseFindContacts(BroadPhase* self, Scene* scene);  // the broad phase's contact search
extern "C" void broadPhaseDoCCDMotions(BroadPhase* self, Scene* scene);  // the broad phase's continuous collision pass

inline void* Material::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

extern "C" void BuildPruners__Q26Opcode13PruningEngineFv(Opcode::PruningEngine* engine); // IceOctree.cpp

// the actor list as a reference
static inline NxArray<Body*>& actorsOf(Scene* scene)
{
    return scene->mBodies;
}

// The shape's embedded prunable
#define PRUNABLE(shape) (*(Opcode::Prunable*)(shape)->mPrunable)

#include "physx/OpcodeBoxPruning.h"

// The shapes' constructors, each (memory, record, scene, id)
extern "C" Shape* __ct__10PlaneShapeFRC11NvShapeDescP5SceneUi(PlaneShape* self, const NvShapeDesc* desc, Scene* scene, u32 id);
extern "C" Shape* __ct__8BoxShapeFRC11NvShapeDescP5SceneUi(void* memory, const NvShapeDesc* desc, Scene* scene,
                                                                     u32 id);
extern "C" Shape* __ct__12CapsuleShapeFRC11NvShapeDescP5SceneUi(void* memory, const NvShapeDesc* desc,
                                                                          Scene* scene, u32 id);
extern "C" Shape* __ct__16HeightFieldShapeFRC11NvShapeDescP5SceneUi(void* memory, const NvShapeDesc* desc,
                                                                              Scene* scene, u32 id);
extern "C" Shape* __ct__13CompoundShapeFRC11NvShapeDescP5SceneUi(void* memory, const NvShapeDesc* desc,
                                                                           Scene* scene, u32 id);
extern "C" void addShape__13CompoundShapeFR5Shape(Shape* self, Shape* shape);

// An id from a pool: the smallest free one (taken out, the last moved into its place), else the next new one
static inline u32 takeId(IDPool& pool)
{
    u32 n = pool.mFreeIds.size();
    if (n) {
        u32* ids = pool.mFreeIds.mBegin;
        u32 id = ids[0];
        u32 index = 0;
        for (u32 i = 1; i < n; i++) {
            if (ids[i] < id) {
                id = ids[i];
                index = i;
            }
        }
        if (index != n - 1) {
            ids[index] = pool.mFreeIds.mEnd[-1];
        }
        pool.mFreeIds.mEnd--;
        return id;
    }
    return pool.mNextId++;
}

// The joint classes' vtables and the joint cores' three-part tables, written out as data: the classes are not
// declared with their virtual functions, so the compiler does not emit them. The entries name the functions by
// their symbols.
extern "C" void __dt__5SceneFv();
extern "C" void getInternal__7NvSceneFv();

extern "C" void jointBreakIfAttached(Joint* joint, Body* body);
void SolverBody::operator delete[](void* block);
extern "C" void* __ct__17SolverCoreGeneralFv(void* self);
extern "C" void scenePostSolveBodies(Scene* self);
extern "C" void scenePurgeTriggerPairs(Scene* self, Shape* shape);
extern "C" void prepareEffectors__5SceneFv(Scene* self);
extern "C" void sceneRemoveShapePairFlags(Scene* self, Shape* shape0, Shape* shape1);
extern "C" void startStep__10SceneStatsFv(SceneStatsData* self);
extern "C" void endStep__10SceneStatsFv(SceneStatsData* self);
extern "C" u32 sceneOverlapSphereShapes(Scene* self, const NxSphere* sphere, u32 shapesType, u32 nbShapes, Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate);
extern "C" u32 sceneOverlapAABBShapes(Scene* self, const NxBounds3* bounds, u32 shapesType, u32 nbShapes, Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate);
extern "C" u32 sceneOverlapCapsuleShapes(Scene* self, const NxCapsule* capsule, u32 shapesType, u32 nbShapes, Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate);
extern "C" u32 sceneCullShapes(Scene* self, u32 nbPlanes, const IceMaths::Plane* planes, u32 shapesType, u32 nbShapes, Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask);
extern "C" u32 sceneOverlapOBBShapes(Scene* self, const NxBox* box, u32 shapesType, u32 nbShapes, Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate);
extern "C" int sceneOverlapAABBTriangles(Scene* self, const NxBounds3* bounds, NxArray<WorldTriangle>* triangles);
extern "C" bool sceneCheckOverlapSphere(Scene* self, const NxSphere* sphere, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask);
extern "C" bool sceneCheckOverlapAABB(Scene* self, const NxBounds3* bounds, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask);
extern "C" bool sceneCheckOverlapOBB(Scene* self, const NxBox* box, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask);
extern "C" bool sceneCheckOverlapCapsule(Scene* self, const NxCapsule* capsule, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask);
extern "C" bool sceneRaycastAnyBounds(Scene* self, const NxRay* ray, u32 shapesType, u32 activeGroups, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" bool sceneRaycastAnyShape(Scene* self, const NxRay* ray, u32 shapesType, u32 activeGroups, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" u32 sceneRaycastAllBounds(Scene* self, const NxRay* ray, NxUserRaycastReport* report, u32 shapesType, u32 activeGroups, u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" u32 sceneRaycastAllShapes(Scene* self, const NxRay* ray, NxUserRaycastReport* report, u32 shapesType, u32 activeGroups, u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" Shape* sceneRaycastClosestBounds(Scene* self, const NxRay* ray, u32 shapesType, NxRaycastHit* hit, u32 activeGroups, u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" Shape* sceneRaycastClosestShape(Scene* self, const NxRay* ray, u32 shapesType, NxRaycastHit* hit, u32 activeGroups, u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist);
extern "C" void sceneProcessJointGroups(Scene* self);
extern "C" void sceneIntegrateBodies(Scene* self);

// the scene's constructor: the members as Scene.h types them; then the general solver core (its table only:
// 4 bytes, type 0x60), the near phase core (type 0x62) and the group solver
// (type 100; its constructor inlined: the table, the scene, the two cores, then its context, 0x38 bytes
// of type 0x67, with one zero solver body from the core's allocator); the queries' words, the 32 group masks (-1),
// the scene's own material from the description appended to the materials, the limits, the bounds (none when empty),
// the gravity, the flags, the two callbacks, the broad phase's word, and the capacity
Scene::Scene(const NvSceneDesc* desc)
    : mMeshTagCapacity(0)
    , mTimeStep(0.0f)
    , mInvTimeStep(0.0f)
    , mLoopCount(0)
    , mInvLoopCount(0.0f)
    , mElapsedTime(0.0f)
    , mTimeStamp(1)
    , mTotalLoopCount(0)
    , mJointList(0)
    , mDeadJointList(0)
    , mEffectorList(0)
    , mQueuedEvents(0)
    , mNPhaseCore(0)
    , mGroupSolveCore(0)
    , mScheduler((int)desc->mpScheduler)
    , mUserTriggerReport(0)
    , mUserContactReport(0)
    , mEffectorCount(0)
    , mJointCount(0)
    , mNpScene(desc->mpNpScene)
    , mDefaultMaterial(0)
    , mInternalFlags(1)
{
    void* memory = gPxAllocator->malloc(4, 0x60);
    SolverCore* solver = (SolverCore*)memory;
    if (memory) {
        solver = (SolverCore*)__ct__17SolverCoreGeneralFv(memory);
    }
    mNPhaseCore = new (0x62) NPhaseCoreSingle(this);
    memory = gPxAllocator->malloc(0x1C, 100);
    GroupSolveCore* group = (GroupSolveCore*)memory;
    if (group) {
        NPhaseCoreSingle* nearPhase = mNPhaseCore;
        *(void**)group = __vt__20GroupSolveCoreSingle;
        group->mScene = this;
        group->mSolver = solver;
        group->mNearPhase = nearPhase;
        group->mInvDt = 0.0f;
        group->mDt = 0.0f;
        memory = gPxAllocator->malloc(0x38, 0x67);
        SolverBodyPool* context = (SolverBodyPool*)memory;
        if (context) {
            context->maxIterations = 0;
            context->bodies = 0;
            context->count = 0;
            context->capacity = 0;
            context->solver = solver;
            context->rowSolver = solver;
            SolverBody* body = (SolverBody*)solver->allocSolverBodies(1);
            context->staticBody = body;
            body->mLinearVelocity.z = 0.0f;
            body->mLinearVelocity.y = 0.0f;
            body->mLinearVelocity.x = 0.0f;
            body->mAngularVelocity.z = 0.0f;
            body->mAngularVelocity.y = 0.0f;
            body->mAngularVelocity.x = 0.0f;
            body->mInvMass = 0.0f;
            *(u32*)body->pad_3C = 0;
            body->mInvInertia.m[0][0] = 0.0f;
            body->mInvInertia.m[0][1] = 0.0f;
            body->mInvInertia.m[0][2] = 0.0f;
            body->mInvInertia.m[1][0] = 0.0f;
            body->mInvInertia.m[1][1] = 0.0f;
            body->mInvInertia.m[1][2] = 0.0f;
            body->mInvInertia.m[2][0] = 0.0f;
            body->mInvInertia.m[2][1] = 0.0f;
            body->mInvInertia.m[2][2] = 0.0f;
            body->mBiasedLinearVelocity.z = 0.0f;
            body->mBiasedLinearVelocity.y = 0.0f;
            body->mBiasedLinearVelocity.x = 0.0f;
            body->mBiasedAngularVelocity.z = 0.0f;
            body->mBiasedAngularVelocity.y = 0.0f;
            body->mBiasedAngularVelocity.x = 0.0f;
            body->mSolverIterationCount = 0;
            context->rowCapacity = 0;
            context->rowCount = 0;
            context->rows = 0;
            context->arrayBegin = 0;
            context->arrayEnd = 0;
            context->arrayCapacityEnd = 0;
        }
        group->mContext = context;
    }
    mGroupSolveCore = group;
    mFilterOp0 = 0;
    mFilterOp1 = 0;
    mFilterOp2 = 0;
    mFilterBool = 0;
    mFilterConstant0.bits3 = 0;
    mFilterConstant0.bits2 = 0;
    mFilterConstant0.bits1 = 0;
    mFilterConstant0.bits0 = 0;
    mFilterConstant1.bits3 = 0;
    mFilterConstant1.bits2 = 0;
    mFilterConstant1.bits1 = 0;
    mFilterConstant1.bits0 = 0;
    for (int i = 0; i < 32; i++) {
        mGroupCollisionFlags[i] = -1;
    }
    mGravity.z = 0.0f;
    mGravity.y = 0.0f;
    mGravity.x = 0.0f;
    mDefaultMaterial.loadFromDesc(*(const NxMaterialDesc*)&desc->mDefaultDynamicFriction);
    pushBackBytes(mMaterials, (Material*)&mDefaultMaterial);
    mFirstFreeMaterial = 0;
    sceneSetLimits(this, (const int*)desc->mLimits);
    sceneInitBroadPhase(this, isEmpty(desc->mMaxBounds) ? 0 : (u32)&desc->mMaxBounds);
    setGravity(&desc->mGravity);
    if (desc->mFlags & 2) {
        mInternalFlags &= ~1;
    }
    setUserTriggerReport(desc->mpUserTriggerReport);
    setUserContactReport(desc->mpUserContactReport);
    mBroadPhase.mpRawBoundsReport = desc->mpRawBoundsReport;
    sceneGrowMeshTags(this, 0);
}

// the scene's destructor: the pairs purged, the shapes deleted from the broad phase, the materials after the
// scene's own one deleted, the pair table purged, the group solver and near phase core deleted; the members'
// destructors follow
Scene::~Scene()
{
    mTimeStamp++;
    purgeAllPairs__10BroadPhaseFv(&mBroadPhase);
    scenePurgePairs(this);
    sceneReleaseTagData(this);
    deleteAllShapes__10BroadPhaseFv(&mBroadPhase);
    release__10BroadPhaseFv(&mBroadPhase);
    Material** material = mMaterials.mBegin;
    Material** end = mMaterials.mEnd;
    for (material++; material != end; material++) {
        delete *material;
    }
    purge(&mActorGroupPairFlags);
    if (mGroupSolveCore) {
        if (mGroupSolveCore) {
            delete mGroupSolveCore;
            mGroupSolveCore = 0;
        }
    }
    if (mNPhaseCore) {
        if (mNPhaseCore) {
            delete mNPhaseCore;
            mNPhaseCore = 0;
        }
    }
}

// the pair flag table's entries without bit 0 removed (the walk keeps its entry pointer)
extern "C" void scenePurgePairs(Scene* self)
{
    u32 count = self->mPairManager.mCount;
    sPxPairManagerEntry* entry = self->mPairManager.mpEntries;
    while (count--) {
        if (!(entry->mValue & 1)) {
            PxIdPairTableRemove(&self->mPairManager, entry->mId0, entry->mId1, 0);
        }
    }
}

// under the scene lock, the mesh tag capacity raised to the count rounded up past the next 0x100, then passed on
extern "C" void sceneGrowMeshTags(Scene* self, u32 count)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    if (self->mMeshTagCapacity < count) {
        self->mMeshTagCapacity = (count + 0x100) & ~0xFF;
    }
    growContextBuffers__16NPhaseCoreSingleFUi(self->mNPhaseCore, count);
    InitSharedArrays__Q26Opcode13PruningEngineFUiPUi(&self->mBroadPhase, self->mMeshTagCapacity, 0);
    unlock__7NxMutexFv(lock);
}

// the mesh tag capacity cleared (the destructor's)
extern "C" void sceneReleaseTagData(Scene* self)
{
    self->mMeshTagCapacity = 0;
}

// the gravity
extern "C" void sceneSetGravity(Scene* self, const NxVec3* gravity)
{
    self->mGravity = *gravity;
}

extern "C" NxVec3 sceneGetGravity(Scene* self)
{
    return self->mGravity;
}

// a shape pair's flags set (the old entry removed first)
extern "C" void sceneInsertShapePairFlags(Scene* self, Shape* shape0, Shape* shape1, u32 flags)
{
    sceneRemoveShapePairFlags(self, shape0, shape1);
    PxIdPairTableInsert(&self->mPairManager, (u16)shape0->mId, (u16)shape1->mId, flags, 1);
}

// a shape pair's flags removed from the pair table (keyed by the shapes' ids)
extern "C" void sceneRemoveShapePairFlags(Scene* self, Shape* shape0, Shape* shape1)
{
    if (findPair__11PairManagerCFUsUs(&self->mPairManager, (u16)shape0->mId, (u16)shape1->mId)) {
        PxIdPairTableRemove(&self->mPairManager, (u16)shape0->mId, (u16)shape1->mId, 0);
    }
}

// set, or removed for no flags
extern "C" void sceneSetShapePairFlags(Scene* self, Shape* shape0, Shape* shape1, u32 flags)
{
    if (flags) {
        sceneInsertShapePairFlags(self, shape0, shape1, flags);
    } else {
        sceneRemoveShapePairFlags(self, shape0, shape1);
    }
}

// a shape pair's flags (0 for none; bit 0 alone when it is set)
extern "C" u32 sceneGetShapePairFlags(Scene* self, Shape* shape0, Shape* shape1)
{
    sPxPairManagerEntry* entry = findPair__11PairManagerCFUsUs(&self->mPairManager, (u16)shape0->mId, (u16)shape1->mId);
    if (!entry) {
        return 0;
    }
    u32 flags = entry->mValue;
    if (flags & 1) {
        return 1;
    }
    return flags;
}

// every pair entry of a shape removed
extern "C" void sceneRemoveShapePairs(Scene* self, Shape* shape)
{
    u32 count = self->mPairManager.mCount;
    sPxPairManagerEntry* entry = self->mPairManager.mpEntries;
    while (count--) {
        u16 id = shape->mId;
        if (entry->mId0 == id || entry->mId1 == id) {
            PxIdPairTableRemove(&self->mPairManager, entry->mId0, entry->mId1, 0);
        } else {
            entry++;
        }
    }
}

// the pair flags' count
extern "C" u32 sceneGetNbPairs(Scene* self)
{
    return self->mPairManager.mCount;
}

// the pair flag table as shape pairs (the shapes found by their ids; bit 31 for a pair with a
// shape of type 9), at most numPairs; the count written
extern "C" u32 getPairFlagArray__5SceneCFP10NxPairFlagUi(const Scene* self, NxPairFlag* array, u32 numPairs)
{
    Shape* shapes[0xFFFF];
    NxPairFlag* start = array;
    memset(shapes, 0, sizeof(shapes));

    u32 nb = getNbStaticShapes__10BroadPhaseCFv(&self->mBroadPhase);
    for (u32 i = 0; i < nb; i++) {
        Shape* shape = getStaticShape__10BroadPhaseCFUi(&self->mBroadPhase, i);
        shapes[shape->mId] = shape;
    }
    nb = getNbDynamicShapes__10BroadPhaseCFv(&self->mBroadPhase);
    for (u32 i = 0; i < nb; i++) {
        Shape* shape = getDynamicShape__10BroadPhaseCFUi(&self->mBroadPhase, i);
        shapes[shape->mId] = shape;
    }

    u32 count = self->mPairManager.mCount;
    const sPxPairManagerEntry* entry = self->mPairManager.mpEntries;
    while (count--) {
        if (entry->mValue & 1) {
            array->flags = 1;
        }
        Shape* shape0 = shapes[entry->mId0];
        Shape* shape1 = shapes[entry->mId1];
        array->objects[0] = shape0;
        array->objects[1] = shape1;
        if (shape0->mType == 9 || shape1->mType == 9) {
            array->flags |= 0x80000000;
        }
        array++;
        if (--numPairs == 0) {
            break;
        }
        entry++;
    }
    return array - start;
}

// a shape into the broad phase under the scene lock, the capacity updated, and the statistics' static or
// dynamic shape count (words 10 / 12) raised with its maximum (11 / 13)
extern "C" void sceneAddShapeToBroadPhase(Scene* self, Shape* shape, bool dynamic)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    addActor__10BroadPhaseFR5Shapeb(&self->mBroadPhase, shape, dynamic);
    sceneGrowMeshTags(self, getNbStaticSubShapes__10BroadPhaseCFv(&self->mBroadPhase) + getNbDynamicSubShapes__10BroadPhaseCFv(&self->mBroadPhase));
    if (dynamic) {
        statRaise(self->mStats, 12);
    } else {
        statRaise(self->mStats, 10);
    }
    unlock__7NxMutexFv(lock);
}

// a shape's removal under the lock, counted in the statistics' word 12 (with a body) or 10
extern "C" int sceneRemoveShapeFromBroadPhase(Scene* self, Shape* shape)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    shapeRemoveFromScene(shape);
    if (shape->mBody) {
        self->mStats.mCounters[12]++;
    } else {
        self->mStats.mCounters[10]++;
    }
    unlock__7NxMutexFv(lock);
    return 1;
}

// a shape's id back to the pool's free ids, its pairs removed
extern "C" void sceneRemoveShapeReferences(Scene* self, Shape* shape)
{
    scenePurgeTriggerPairs(self, shape);
    u32 id = shape->mId;
    pushBackB(self->mShapeIdPool.mFreeIds, id);
    self->removeShapePairs((int)shape);
}

extern "C" void sceneFlushStream(Scene*) {}

// the time step and its inverse
extern "C" void sceneSetSubStepSize(Scene* self, f32 step)
{
    self->mTimeStep = step;
    self->mInvTimeStep = 1.0f / self->mTimeStep;
}

extern "C" f32 sceneGetSubStepSize(Scene* self)
{
    return self->mTimeStep;
}

// the step count and its inverse, the broken joints' records freed, the steps run under the FPU
// guard
extern "C" void simulate__5SceneFUi(Scene* self, u32 count)
{
    self->mLoopCount = count;
    self->mInvLoopCount = count ? 1.0f / count : 0.0f;
    while (self->mQueuedEvents) {
        sJointBreakRecord* record = (sJointBreakRecord*)self->mQueuedEvents;
        self->mQueuedEvents = record->next;
        if (record) {
            gPxAllocator->free(record);
        }
    }
    self->mQueuedEvents = 0;
    u32 guard;
    __ct__10NxFPUGuardFv(&guard);
    self->mInternalFlags &= ~2;
    ResetFPU(&guard);
    for (self->mLoopCounter = 0; self->mLoopCounter < self->mLoopCount; self->mLoopCounter++) {
        sceneSimulateStep(self);
    }
    self->mTotalLoopCount += self->mLoopCount;
    __dt__10NxFPUGuardFv(&guard, -1);
}

// the broad phase initialised with the scene's bounds words and the near phase core
extern "C" int sceneInitBroadPhase(Scene* self, u32 a)
{
    init__10BroadPhaseFPC9NxBounds3UiUiP10NPhaseCore(&self->mBroadPhase, a, self->mLimits.maxNbStaticShapes, self->mLimits.maxNbDynamicShapes, self->mNPhaseCore);
    return 1;
}

// the user trigger and contact reports
extern "C" void sceneSetUserTriggerReport(Scene* self, void* p)
{
    self->mUserTriggerReport = p;
}

extern "C" void* sceneGetUserTriggerReport(Scene* self)
{
    return self->mUserTriggerReport;
}

extern "C" void sceneSetUserContactReport(Scene* self, int value)
{
    self->mUserContactReport = value;
}

extern "C" int sceneGetUserContactReport(Scene* self)
{
    return self->mUserContactReport;
}

// an actor appended to the body list, the capacity updated
extern "C" void sceneAddBody(Scene* self, Body* body)
{
    self->mBodies.pushBack(body);
    sceneGrowMeshTags(self, self->mBodies.size());
}

// an actor's removal: taken out of the body list (the last moved into its place), its joint group invalidated, then
// each joint attached to it broken (an index that now holds another joint is visited again)
extern "C" void removeBody__5SceneFR4Body(Scene* self, Body* body)
{
    u32 n = self->mBodies.size();
    for (u32 i = 0; i < n; i++) {
        if (self->mBodies[i] == body) {
            self->mBodies.replaceWithLast(i);
            break;
        }
    }
    body->invalidateJointGroup(0, *(NxArray<Joint*>*)&self->mJoints);
    body->jointGroupResetInfo();
    for (u32 i = 0; i < self->mJoints.size(); i++) {
        Joint* joint = (Joint*)self->mJoints[i];
        jointBreakIfAttached(joint, body);
        if (joint != self->mJoints[i]) {
            i--;
        }
    }
}

// a joint added: marked as in a scene, linked into the joint list, appended to the joints, given the scene, counted
void Scene::addJoint(NvJoint& npJoint)
{
    Joint* joint = &static_cast<Joint&>(npJoint);
    if (static_cast<Joint&>(npJoint).mFlags & 1) {
        PxReportError(2, "Scene.cpp", 956, 0, "Scene::addJoint: joint is already in a scene.");
        return;
    }
    joint->mFlags |= 1;
    nextJoint(joint) = (Joint*)mJointList;
    mJointList = joint;
    void* entry = joint;
    pushBackB(mJoints, entry);
    joint->setScene(this);
    mJointCount++;
}

// a joint removed. One not in the scene comes off the dead joint list; one in it has its joint group
// invalidated, leaves the joints (the last moved into its place) and the joint list, and loses its scene
extern "C" void removeJoint__5SceneFP7NvJoint(Scene* self, NvJoint* npJoint)
{
    Joint* joint = static_cast<Joint*>(npJoint);
    self->mJointCount--;
    if (!(joint->mFlags & 1)) {
        Joint* prev = (Joint*)self->mDeadJointList;
        if (joint == prev) {
            self->mDeadJointList = nextJoint(joint);
            return;
        }
        for (; prev; prev = nextJoint(prev)) {
            if (nextJoint(prev) == joint) {
                nextJoint(prev) = nextJoint(joint);
                return;
            }
        }
        PxReportError(0xCE, "Scene.cpp", 1003, 0, "Scene::removeJoint: joint is not in the scene.");
        return;
    }
    Body* body = joint->mBody[0] ? joint->mBody[0] : joint->mBody[1];
    if (body) {
        body->invalidateJointGroup(joint, *(NxArray<Joint*>*)&self->mJoints);
    }
    for (u32 i = 0; i < self->mJoints.size(); i++) {
        if (self->mJoints[i] == joint) {
            if (i != self->mJoints.size() - 1) {
                self->mJoints[i] = self->mJoints[self->mJoints.size() - 1];
            }
            self->mJoints.mEnd--;
        }
    }
    Joint* prev = (Joint*)self->mJointList;
    if (joint == prev) {
        self->mJointList = nextJoint(joint);
    } else {
        for (; prev; prev = nextJoint(prev)) {
            if (nextJoint(prev) == joint) {
                nextJoint(prev) = nextJoint(joint);
                break;
            }
        }
        if (!prev) {
            PxReportError(2, "Scene.cpp", 1065, 0, "Scene::removeJoint: joint is not in the scene.");
            return;
        }
    }
    nextJoint(joint) = 0;
    joint->setScene(0);
}

// a joint pushed on the dead joint list
extern "C" void sceneAddToDeadJointList(Scene* self, Joint* joint)
{
    joint->mpNextInScene = (u32)self->mDeadJointList;
    self->mDeadJointList = joint;
}

// the joints' and the effectors' counts
extern "C" u32 sceneGetNbJoints(Scene* self)
{
    return self->mJointCount;
}

extern "C" u32 sceneGetNbEffectors(Scene* self)
{
    return self->mEffectorCount;
}

// a broken joint's record pushed on the queued events (linked through its first word)
extern "C" void sceneQueueEvent(Scene* self, sJointBreakRecord* record)
{
    record->next = (sJointBreakRecord*)self->mQueuedEvents;
    self->mQueuedEvents = record;
}

// an effector out of the effector list (reported when it is not there)
extern "C" void removeEffector__5SceneFP25NvSpringAndDamperEffector(Scene* self, SpringAndDamperEffector* effector)
{
    self->mEffectorCount--;
    SpringAndDamperEffector* it = (SpringAndDamperEffector*)self->mEffectorList;
    if (effector == it) {
        self->mEffectorList = effector->next;
    } else {
        for (; it; it = it->next) {
            if (it->next == effector) {
                it->next = effector->next;
                break;
            }
        }
        if (!it) {
            PxReportError(2, "Scene.cpp", 1162, 0, "Scene::removeEffector: effector is not in the scene.");
            return;
        }
    }
    effector->next = 0;
}

// one step: the statistics' step begun; the joint groups, the broad phase's update when flagged,
// the awake group roots gathered, the effectors, the solver, the actors after it,
// the continuous collision pass, the reports on a step that is not the last, the near phase's
// trigger pairs and the statistics' step ended
extern "C" void sceneSimulateStep(Scene* self)
{
    startStep__10SceneStatsFv(&self->mStats);
    if (self->mTimeStep != 0.0f) {
        self->mElapsedTime += self->mTimeStep;
        if ((u32)++self->mTimeStamp == 0xFFFFFFFF) {
            self->mTimeStamp = 0;
        }
        sceneProcessJointGroups(self);
        if (self->mInternalFlags & 1) {
            broadPhaseFindContacts(&self->mBroadPhase, self);
        }
        u32 n = self->mBodies.size();
        Body** it = self->mBodies.mBegin;
        clear(self->mAwakeGroupRoots);
        while (n--) {
            Body* actor = *it++;
            actor->groupSizeCheck();
            if (isAwakeGroupRoot__4BodyFv(actor)) {
                pushBackB(self->mAwakeGroupRoots, actor);
            }
        }
        prepareEffectors__5SceneFv(self);
        self->mGroupSolveCore->setDt(self->mTimeStep, self->mInvTimeStep);
        self->mGroupSolveCore->processGroups(&self->mAwakeGroupRoots);
        scenePostSolveBodies(self);
        sceneIntegrateBodies(self);
        if (((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD) != 0.0f) {
            broadPhaseDoCCDMotions(&self->mBroadPhase, self);
        }
        if (self->mLoopCount != self->mLoopCounter + 1) {
            if (self->mUserContactReport) {
                self->mNPhaseCore->callContactCallbacks(0, self->mContactReportStream);
            }
            purgeObsoletePairs__10BroadPhaseFv(&self->mBroadPhase);
        }
        self->mNPhaseCore->updateTriggerCallbackBuffer(&self->mTriggerPairs);
        endStep__10SceneStatsFv(&self->mStats);
    }
}

extern "C" void* sceneGetQueuedEvents(Scene* self)
{
    return self->mQueuedEvents;
}

// each effector prepared for the step
extern "C" void prepareEffectors__5SceneFv(Scene* self)
{
    for (SpringAndDamperEffector* effector = (SpringAndDamperEffector*)self->mEffectorList; effector; effector = effector->next) {
        effector->prepareForStep();
    }
}

// the joints' groups after a step: each joint's body (body 0, else body 1) told of it, each joint's group
// processed and the joint list emptied (only when it held any), then each actor's constraint group processed
extern "C" void sceneProcessJointGroups(Scene* self)
{
    if (self->mJoints.size()) {
        for (Joint** it = (Joint**)self->mJoints.mBegin; it != (Joint**)self->mJoints.mEnd; it++) {
            Joint* joint = *it;
            Body* body = joint->mBody[0] ? joint->mBody[0] : joint->mBody[1];
            if (body) {
                body->groupNotifyJoint(*joint);
            }
        }
        for (Joint** it = (Joint**)self->mJoints.mBegin; it != (Joint**)self->mJoints.mEnd; it++) {
            Joint* joint = *it;
            Body* body = joint->mBody[0] ? joint->mBody[0] : joint->mBody[1];
            body->processNewJointGroup();
        }
        clear(self->mJoints);
    }
    u32 n = self->mBodies.size();
    Body** it = self->mBodies.mBegin;
    while (n--) {
        (*it++)->processNewConstraintGroup();
    }
}

// each body chain's actors integrated (the step and its inverse) and posed, then each articulation projected
extern "C" void sceneIntegrateBodies(Scene* self)
{
    for (Body** it = self->mAwakeGroupRoots.mBegin; it != self->mAwakeGroupRoots.mEnd; it++) {
        for (Body* actor = *it; actor; actor = actor->mConstraintGroup.mNext) {
            integrate__4BodyFf(actor, self->mTimeStep, self->mInvTimeStep);
            updateActorOnBody2WorldChange__4BodyFb(actor, 1);
        }
    }
    Body* actor;
    for (Body** it = self->mAwakeGroupRoots.mBegin; it != self->mAwakeGroupRoots.mEnd; it++) {
        for (actor = *it; actor; actor = actor->mConstraintGroup.mNext) {
            if (actor->mpArticulation) {
                actor->mpArticulation->projectPose();
            }
        }
    }
}

extern "C" void scenePostSolveBodies(Scene* self)
{
    for (Body** it = self->mAwakeGroupRoots.mBegin; it != self->mAwakeGroupRoots.mEnd; it++) {
        for (Body* actor = *it; actor; actor = actor->mConstraintGroup.mNext) {
            postSolve__4BodyFf(actor, self->mTimeStep, self->mInvTimeStep);
        }
    }
}

// the contact report stream's records handed to the contact report receiver, then the stream emptied
extern "C" void sceneFireQueuedContactCallbacks(Scene* self)
{
    if (self->mUserContactReport) {
        u8* p = (u8*)self->mContactReportStream.GetEntries();
        u8* end = p + self->mContactReportStream.GetNbEntries() * 4;
        while (p < end) {
            sPxContactReportRecord* record = (sPxContactReportRecord*)p;
            sPxContactReportPayload* payload = &record->payload;
            u32 type = record->type;
            u32 extraSize = payload->extraSize;
            p += sizeof(sPxContactReportRecord);
            if (payload->extra) {
                payload->extra = p;
            }
            p += extraSize;
            ((ContactReportReceiver*)self->mUserContactReport)->onContactNotify(payload, type);
        }
        self->mContactReportStream.Reset();
    }
}

// the trigger pairs reported to the user trigger report, the list emptied, the contact report stream flushed
// and the near phase's reports made, then the broad phase's obsolete pairs purged
extern "C" void sceneFireCallBacks(Scene* self)
{
    u32 n = self->mTriggerPairs.size();
    if (self->mUserTriggerReport && n) {
        for (u32 i = 0; i < n; i++) {
            void* a = ((TriggerPairShape*)self->mTriggerPairs[i].mpTriggerShape)->getNxShape();
            void* b = ((TriggerPairShape*)self->mTriggerPairs[i].mpOtherShape)->getNxShape();
            ((UserTriggerReport*)self->mUserTriggerReport)->onTrigger(a, b, self->mTriggerPairs[i].mStatus);
        }
    }
    clear(self->mTriggerPairs);
    sceneFireQueuedContactCallbacks(self);
    if (self->mUserContactReport) {
        self->mNPhaseCore->callContactCallbacks((NxUserContactReport*)self->mUserContactReport, self->mContactReportStream);
    }
    purgeObsoletePairs__10BroadPhaseFv(&self->mBroadPhase);
}
// under the scene lock: the frame count cleared; each actor
// with a velocity or sleep counter takes its pose and velocities from its copies; each dirty shape updated in its
// pruner and its world box recomputed, the list emptied; then the pruning engine's pass
extern "C" void swapBuffers__5SceneFPUi(Scene* self, u32* count)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    if (count) {
        *count = 0;
    }
    Body** it = self->mBodies.mBegin;
    for (u32 n = actorsOf(self).size(); n; n--) {
        BodyState* body = *it++;
        f32 buffered = body->mSleepTimer;
        f32 current = body->mWakeCounter;
        if (current + buffered != 0.0f) {
            body->mActor2WorldP.x = body->mGlobalPosition.x;
            body->mActor2WorldP.y = body->mGlobalPosition.y;
            body->mActor2WorldP.z = body->mGlobalPosition.z;
            body->mActor2WorldQ.x = body->mGlobalOrientation.x;
            body->mActor2WorldQ.y = body->mGlobalOrientation.y;
            body->mActor2WorldQ.z = body->mGlobalOrientation.z;
            body->mActor2WorldQ.w = body->mGlobalOrientation.w;
            body->mLinearVelocity.x = body->mCurrentLinearVelocity.x;
            body->mLinearVelocity.y = body->mCurrentLinearVelocity.y;
            body->mLinearVelocity.z = body->mCurrentLinearVelocity.z;
            body->mAngularVelocity.x = body->mCurrentAngularVelocity.x;
            body->mAngularVelocity.y = body->mCurrentAngularVelocity.y;
            body->mAngularVelocity.z = body->mCurrentAngularVelocity.z;
            body->mSleepTimer = body->mWakeCounter;
        }
    }
    u32 n = self->mDirtyShapes.GetNbEntries();
    Shape** shapes = (Shape**)self->mDirtyShapes.mEntries;
    while (n--) {
        Shape* shape = *shapes++;
        if (PRUNABLE(shape).mHandle != 0xFFFF && PRUNABLE(shape).mPrunerIndex < 4) {
            PRUNABLE(shape).mFlags &= ~2;
            ((Opcode::Pruner*)self->mBroadPhase.mPruners[PRUNABLE(shape).mPrunerIndex])->UpdateObject(PRUNABLE(shape));
        }
        ((Opcode::Pruner*)self->mBroadPhase.mPruners[PRUNABLE(shape).mPrunerIndex])->GetWorldAABB(PRUNABLE(shape));
    }
    self->mDirtyShapes.Reset();
    BuildPruners__Q26Opcode13PruningEngineFv((Opcode::PruningEngine*)&self->mBroadPhase);
    unlock__7NxMutexFv(lock);
}

// Pruner::UpdateObject (counts the update)
bool Opcode::Pruner::UpdateObject(Prunable&)
{
    mSignature.mUpdateCount++;
    return true;
}

// the limits
extern "C" void sceneGetLimits(Scene* self, int* out)
{
    out[0] = self->mLimits.maxNbActors;
    out[1] = self->mLimits.maxNbBodies;
    out[2] = self->mLimits.maxNbStaticShapes;
    out[3] = self->mLimits.maxNbDynamicShapes;
    out[4] = self->mLimits.maxNbJoints;
}

// the limits set (the constructor's), the body list reserved for the actors' count
extern "C" void sceneSetLimits(Scene* self, const int* limits)
{
    self->mLimits.maxNbActors = limits[0];
    self->mLimits.maxNbBodies = limits[1];
    self->mLimits.maxNbStaticShapes = limits[2];
    self->mLimits.maxNbDynamicShapes = limits[3];
    self->mLimits.maxNbJoints = limits[4];
    if (limits[1]) {
        self->mBodies.reserve(limits[1]);
    }
}

// the broad phase's counts and shapes
extern "C" u32 sceneGetNbStaticShapes(Scene* self)
{
    return getNbStaticShapes__10BroadPhaseCFv(&self->mBroadPhase);
}

extern "C" u32 sceneGetNbDynamicShapes(Scene* self)
{
    return getNbDynamicShapes__10BroadPhaseCFv(&self->mBroadPhase);
}

extern "C" u32 sceneGetNbDynamicSubShapes(Scene* self)
{
    return getNbDynamicSubShapes__10BroadPhaseCFv(&self->mBroadPhase);
}

// the broad phase's sub-shapes, dynamic and static
extern "C" u32 sceneGetTotalNbShapes(Scene* self)
{
    return getNbStaticSubShapes__10BroadPhaseCFv(&self->mBroadPhase) + getNbDynamicSubShapes__10BroadPhaseCFv(&self->mBroadPhase);
}

extern "C" Shape* sceneGetStaticShape(Scene* self, u32 i)
{
    return getStaticShape__10BroadPhaseCFUi(&self->mBroadPhase, i);
}

extern "C" Shape* sceneGetDynamicShape(Scene* self, u32 i)
{
    return getDynamicShape__10BroadPhaseCFUi(&self->mBroadPhase, i);
}

// under the scene lock, the broad phase's, then with the static and dynamic shape count
extern "C" void sceneAddSubShape(Scene* self, void* a, void* b)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    addSubShape__10BroadPhaseFR5Shapeb(&self->mBroadPhase, a, b);
    sceneGrowMeshTags(self, getNbStaticShapes__10BroadPhaseCFv(&self->mBroadPhase) + getNbDynamicShapes__10BroadPhaseCFv(&self->mBroadPhase));
    unlock__7NxMutexFv(lock);
}

// the statistics
extern "C" void sceneGetStats(Scene* self, NxSceneStats* stats)
{
    readOut__10SceneStatsCFR12NxSceneStats(&self->mStats, stats);
}

// the deleting destructor
extern "C" void sceneRelease(Scene* self)
{
    delete self;
}

extern "C" void sceneGetVRDReport(Scene*) {}

// a material from a description: the first released one (the free list) reset, else a new
// one appended to the materials; its index written
extern "C" Material* sceneCreateMaterial(Scene* self, const NxMaterialDesc* desc, u16* index)
{
    u16 free = self->mFirstFreeMaterial;
    if (free) {
        Material* material = self->mMaterials[free];
        *index = free;
        self->mFirstFreeMaterial = material->mNextFree;
        material->mNextFree = 0;
        material->mDesc.setToDefault();
        material->loadFromDesc(*desc);
        return material;
    }
    *index = self->mMaterials.size();
    Material* material = new (0x18) Material(*index);
    self->mMaterials.pushBack(material);
    material->loadFromDesc(*desc);
    return material;
}

// a material by index (index 0 when out of range); 0 for a released one (bit 31 of its flags)
extern "C" Material* sceneGetMaterial(Scene* self, u32 index)
{
    if (index >= self->mMaterials.size()) {
        index = 0;
    }
    Material* material = self->mMaterials[(u16)index];
    if (material->mDesc.flags & 0x80000000) {
        return 0;
    }
    return material;
}

// the materials' highest index
extern "C" u16 sceneGetHighestMaterialIndex(Scene* self)
{
    return self->mMaterials.size() - 1;
}

// up to max of the materials from *iterator on (released ones skipped) as their interfaces; the
// count written
extern "C" u32 sceneGetNxMaterialArray(Scene* self, NxMaterial** out, u32 max, u32* iterator)
{
    NxMaterial** p = out;
    u32 remaining = max;
    while (remaining && *iterator < self->mMaterials.size()) {
        Material* material = self->mMaterials[*iterator];
        if (!(material->mDesc.flags & 0x80000000)) {
            *p = material->getNxMaterial();
            remaining--;
            p++;
        }
        (*iterator)++;
    }
    return p - out;
}

// a material released: flagged, linked into the free list
extern "C" void sceneReleaseMaterial(Scene* self, Material* material)
{
    if (material->mMaterialIndex != 0) {
        material->mDesc.flags |= 0x80000000;
        material->mNextFree = self->mFirstFreeMaterial;
        self->mFirstFreeMaterial = material->Material::getMaterialIndex();
    }
}

// a core shape made from the record under the scene lock (its type selects the class; an unknown
// one makes none), its id from the shape id pool; posed from the actor's global pose (else the identity), then added to
// the compound or given to the actor, and to the broad phase
extern "C" Shape* sceneCreateShape(Scene* self, const NvShapeDesc* desc)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    BodyState* body = desc->body;
    Shape* compound = desc->compound;
    NxMat34 identity;
    Shape* shape;
    void* memory;
    switch (desc->shapeType) {
    case 0:
        memory = gPxAllocator->malloc(0x154, 0x23);
        shape = memory ? __ct__10PlaneShapeFRC11NvShapeDescP5SceneUi((PlaneShape*)memory, desc, self, takeId(self->mShapeIdPool)) : (Shape*)memory;
        break;
    case 1:
        memory = gPxAllocator->malloc(0x12C, 0x28);
        shape = new (memory) SphereShape(*(const NvShapeDesc*)desc, self, takeId(self->mShapeIdPool));
        break;
    case 2:
        memory = gPxAllocator->malloc(0x270, 6);
        shape = memory ? __ct__8BoxShapeFRC11NvShapeDescP5SceneUi(memory, desc, self, takeId(self->mShapeIdPool)) : (Shape*)memory;
        break;
    case 3:
        memory = gPxAllocator->malloc(0x134, 7);
        shape = memory ? __ct__12CapsuleShapeFRC11NvShapeDescP5SceneUi(memory, desc, self, takeId(self->mShapeIdPool)) : (Shape*)memory;
        break;
    case 7:
        memory = gPxAllocator->malloc(0x14C, 0x2E);
        shape = memory ? __ct__16HeightFieldShapeFRC11NvShapeDescP5SceneUi(memory, desc, self, takeId(self->mShapeIdPool)) : (Shape*)memory;
        break;
    case 9:
        memory = gPxAllocator->malloc(0x148, 0xD);
        shape = memory ? __ct__13CompoundShapeFRC11NvShapeDescP5SceneUi(memory, desc, self, takeId(self->mShapeIdPool)) : (Shape*)memory;
        break;
    default:
        unlock__7NxMutexFv(lock);
        return 0;
    }
    if (body) {
        NxMat34 pose = body->getGlobalPose();
        shape->setAbsPose(&pose, 1);
        if (compound) {
            compound->sizeChangeNotify();
        } else {
            NxSphere sphere;
            shape->computeWorldSphere(&sphere);
            ((Body*)body)->updateCCDRadius(&sphere);
        }
    } else {
        identity.translation.z = 0.0f;
        identity.translation.y = 0.0f;
        identity.translation.x = 0.0f;
        identity.rotation.id();
        shape->setAbsPose(&identity, 1);
    }
    if (!compound) {
        if (body) {
            setShape__4BodyFP5Shape((Body*)body, shape);
        }
        sceneAddShapeToBroadPhase(self, shape, body != 0);
    } else {
        addShape__13CompoundShapeFR5Shape(compound, shape);
        sceneAddSubShape(self, shape, (void*)(body != 0));
    }
    unlock__7NxMutexFv(lock);
    return shape;
}

// the prismatic joint
extern "C" NvJoint* sceneCreatePrismaticJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x140, 0x49);
    if (joint) {
        joint = __ct__14PrismaticJointFRC11NvJointDescRC20NvJointPrismaticDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the cylindrical joint
extern "C" NvJoint* sceneCreateCylindricalJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x130, 0x4B);
    if (joint) {
        joint = __ct__16CylindricalJointFRC11NvJointDescRC22NvJointCylindricalDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the point-on-line joint
extern "C" NvJoint* sceneCreatePointOnLineJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x130, 0x4D);
    if (joint) {
        joint = __ct__16PointOnLineJointFRC11NvJointDescRC22NvJointPointOnLineDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the point-in-plane joint
extern "C" NvJoint* sceneCreatePointInPlaneJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x130, 0x4E);
    if (joint) {
        joint = __ct__17PointInPlaneJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the fixed joint
extern "C" NvJoint* sceneCreateFixedJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x14C, 0x51);
    if (joint) {
        joint = __ct__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the revolute joint
extern "C" NvJoint* sceneCreateRevoluteJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x1C8, 0x4A);
    if (joint) {
        joint = __ct__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc((RevoluteJoint*)joint, desc, (const sRevoluteJointCoreDesc*)kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the spherical joint
extern "C" NvJoint* sceneCreateSphericalJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x200, 0x4C);
    joint = new (joint) SphericalJoint(desc, *(const SphericalJointDesc*)kindDesc);
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the distance joint
extern "C" NvJoint* sceneCreateDistanceJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x148, 0x4F);
    if (joint) {
        joint = __ct__13DistanceJointFRC11NvJointDescRC19NvJointDistanceDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the pulley joint
extern "C" NvJoint* sceneCreatePulleyJoint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x1B0, 0x50);
    if (joint) {
        joint = __ct__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc((PulleyJoint*)joint, desc, (const sPulleyJointCoreDesc*)kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// the D6 joint
extern "C" NvJoint* sceneCreateD6Joint(Scene* self, const NvJointDesc& desc, const void* kindDesc)
{
    Joint* joint = (Joint*)gPxAllocator->malloc(0x280, 0x52);
    if (joint) {
        joint = __ct__7D6JointFRC11NvJointDescRC16sD6JointCoreDesc(joint, desc, kindDesc);
    }
    NvJoint* npJoint = joint;
    if (npJoint) {
        self->addJoint(*npJoint);
    }
    return npJoint;
}

// a body allocated (the SDK's allocator, type 5), constructed from its record and registered
extern "C" Body* sceneCreateBody(Scene* self, const void* record, void* userData)
{
    Body* body = (Body*)gPxAllocator->malloc(0x25C, 5);
    if (body) {
        body = __ct__4BodyFP5ScenePC10NvBodyDescPv(body, self, record, userData);
    }
    sceneAddBody(self, body);
    return body;
}

extern "C" void* sceneCreateSpringAndDamperEffector(Scene*)
{
    return 0;
}

extern "C" void sceneSetGroupCollisionFlag(Scene* self, u32 a, u32 b, int c)
{
    sceneSetU32CollisionFlag(self, a, b, c);
}

// whether two groups collide (no group 0xFFFF, else the first group's mask word's bit)
extern "C" bool sceneGetGroupCollisionFlag(Scene* self, u32 group0, u32 group1)
{
    u32 collide;
    if (group0 == 0xFFFF || group1 == 0xFFFF) {
        collide = 1;
    } else {
        collide = (1 << group1) & self->mGroupCollisionFlags[(u16)group0];
    }
    return collide != 0;
}

// the actor group pair flags
extern "C" void sceneSetActorGroupPairFlags(Scene* self, u32 id0, u32 id1, u32 value)
{
    PxIdPairTableInsert(&self->mActorGroupPairFlags, id0, id1, value, 1);
}

extern "C" u32 sceneGetActorGroupPairFlags(Scene* self, u32 id0, u32 id1)
{
    sPxPairManagerEntry* entry = findPair__11PairManagerCFUsUs(&self->mActorGroupPairFlags, id0, id1);
    if (entry) {
        return entry->mValue;
    }
    return 0;
}

// the collision of two groups switched on or off (both groups' mask words)
extern "C" void sceneSetU32CollisionFlag(Scene* self, u32 group0, u32 group1, int enable)
{
    if (enable) {
        self->mGroupCollisionFlags[group0] |= 1 << group1;
        self->mGroupCollisionFlags[group1] |= 1 << group0;
    } else {
        self->mGroupCollisionFlags[group0] &= ~(1 << group1);
        self->mGroupCollisionFlags[group1] &= ~(1 << group0);
    }
}

// the filter operations and constants
extern "C" void sceneSetFilterOps(Scene* self, int a, int b, int c)
{
    self->mFilterOp0 = a;
    self->mFilterOp1 = b;
    self->mFilterOp2 = c;
}

extern "C" void sceneSetFilterBool(Scene* self, u8 value)
{
    self->mFilterBool = value;
}

extern "C" void sceneSetFilterConstant0(Scene* self, const NxGroupsMask* mask)
{
    self->mFilterConstant0 = *mask;
}

extern "C" void sceneSetFilterConstant1(Scene* self, const NxGroupsMask* mask)
{
    self->mFilterConstant1 = *mask;
}

// the raw bounds
extern "C" void* sceneCreateRawBounds(Scene* self, const NxBounds3* bounds)
{
    return addRawBounds__10BroadPhaseFRC9NxBounds3(&self->mBroadPhase, bounds);
}

extern "C" void sceneReleaseRawBounds(Scene* self, void* box)
{
    removeRawBounds__10BroadPhaseFR11NvRawBounds(&self->mBroadPhase, box);
}

// the broad phase's raw bounds report word
extern "C" void sceneSetRawBoundsReport(Scene* self, u32 value)
{
    self->mBroadPhase.mpRawBoundsReport = value;
}

extern "C" void sceneFlushCaches(Scene* self)
{
    purgeAllPairs__10BroadPhaseFv(&self->mBroadPhase);
}

// members with nothing to do here
extern "C" int sceneReadProfileData(Scene*)
{
    return 0;
}

// the shape's trigger pairs purged in the near phase core
extern "C" void scenePurgeTriggerPairs(Scene* self, Shape* shape)
{
    self->mNPhaseCore->purgeTriggerPair(shape);
}

extern "C" int createFluidHardwareTriangleMesh__7NvSceneFR8NxStream(Scene*)
{
    return 0;
}

extern "C" int sceneGetFluids(Scene*)
{
    return 0;
}

extern "C" int sceneGetNbFluids(Scene*)
{
    return 0;
}

extern "C" void sceneReleaseFluid(Scene*) {}

extern "C" int sceneCreateFluid(Scene*)
{
    return 0;
}

// the scene lock's pair
extern "C" void sceneUnlockQueries(Scene* self)
{
    unlock__7NxMutexFv(&self->mLock.mMutex);
}

extern "C" void sceneLockQueries(Scene* self)
{
    lock__7NxMutexFv(&self->mLock.mMutex);
}

// the effector list, the joint lists (the joint interfaces)
extern "C" void* sceneGetEffectorList(Scene* self)
{
    return self->mEffectorList;
}

extern "C" void* sceneGetDeadJointList(Scene* self)
{
    u8* joint = (u8*)self->mDeadJointList;
    if (joint) {
        joint += 4;
    }
    return joint;
}

extern "C" void* sceneGetJointList(Scene* self)
{
    u8* joint = (u8*)self->mJointList;
    if (joint) {
        joint += 4;
    }
    return joint;
}

extern "C" void sceneSetMirrorManager(Scene*) {}

extern "C" int sceneGetMirrorManager(Scene*)
{
    return 0;
}

extern "C" int sceneGetHwSceneType(Scene*)
{
    return 0;
}

extern "C" u32 sceneGetSimType(Scene*)
{
    return 0;
}

extern "C" NpScene* sceneGetNxScene(Scene* self)
{
    return (NpScene*)self->mNpScene;
}

// the scene's vtable
extern "C" void* __vt__5Scene[] = {
    0, 0, 0, 0, (void*)sceneRelease, (void*)sceneGetNxScene, (void*)sceneGetSimType, (void*)sceneGetHwSceneType, (void*)sceneGetMirrorManager,
    (void*)sceneSetMirrorManager, (void*)sceneSetGravity, (void*)sceneGetGravity, (void*)sceneSetSubStepSize, (void*)sceneGetSubStepSize,
    (void*)sceneCreateShape, (void*)sceneGetStaticShape, (void*)sceneGetNbStaticShapes, (void*)sceneGetDynamicShape, (void*)sceneGetNbDynamicShapes,
    (void*)sceneGetNbDynamicSubShapes, (void*)sceneGetTotalNbShapes, (void*)sceneCreateBody, (void*)sceneCreatePrismaticJoint, (void*)sceneCreateCylindricalJoint,
    (void*)sceneCreatePointOnLineJoint, (void*)sceneCreatePointInPlaneJoint, (void*)sceneCreateFixedJoint, (void*)sceneCreateRevoluteJoint, (void*)sceneCreateSphericalJoint,
    (void*)sceneCreateDistanceJoint, (void*)sceneCreatePulleyJoint, (void*)sceneCreateD6Joint, (void*)removeJoint__5SceneFP7NvJoint,
    (void*)sceneGetNbJoints, (void*)sceneGetJointList, (void*)sceneGetDeadJointList, (void*)sceneCreateSpringAndDamperEffector,
    (void*)removeEffector__5SceneFP25NvSpringAndDamperEffector, (void*)sceneGetNbEffectors, (void*)sceneGetEffectorList,
    (void*)sceneCreateMaterial, (void*)sceneGetMaterial, (void*)sceneGetNxMaterialArray, (void*)sceneReleaseMaterial, (void*)sceneGetHighestMaterialIndex,
    (void*)sceneSetUserTriggerReport, (void*)sceneSetUserContactReport, (void*)simulate__5SceneFUi, (void*)sceneFlushStream, (void*)sceneFireCallBacks,
    (void*)sceneGetQueuedEvents, (void*)swapBuffers__5SceneFPUi, (void*)sceneGetLimits, (void*)sceneSetShapePairFlags, (void*)sceneGetShapePairFlags,
    (void*)sceneRemoveShapePairs, (void*)getPairFlagArray__5SceneCFP10NxPairFlagUi, (void*)sceneGetUserTriggerReport, (void*)sceneGetUserContactReport,
    (void*)getInternal__7NvSceneFv, (void*)sceneReadProfileData, (void*)sceneRaycastAnyBounds, (void*)sceneRaycastAnyShape, (void*)sceneRaycastAllBounds,
    (void*)sceneRaycastAllShapes, (void*)sceneRaycastClosestBounds, (void*)sceneRaycastClosestShape, (void*)sceneOverlapAABBTriangles, (void*)sceneOverlapSphereShapes,
    (void*)sceneOverlapAABBShapes, (void*)sceneOverlapOBBShapes, (void*)sceneOverlapCapsuleShapes, (void*)sceneCullShapes, (void*)sceneCheckOverlapSphere,
    (void*)sceneCheckOverlapAABB, (void*)sceneCheckOverlapOBB, (void*)sceneCheckOverlapCapsule, (void*)sceneSetGroupCollisionFlag, (void*)sceneGetGroupCollisionFlag,
    (void*)sceneSetActorGroupPairFlags, (void*)sceneGetActorGroupPairFlags, (void*)sceneSetFilterOps, (void*)sceneSetFilterBool, (void*)sceneSetFilterConstant0,
    (void*)sceneSetFilterConstant1, (void*)sceneGetVRDReport, (void*)sceneLockQueries, (void*)sceneUnlockQueries, (void*)sceneCreateFluid,
    (void*)sceneReleaseFluid, (void*)sceneGetNbFluids, (void*)sceneGetFluids, (void*)createFluidHardwareTriangleMesh__7NvSceneFR8NxStream, (void*)sceneGetNbPairs,
    (void*)sceneGetStats, (void*)sceneFlushCaches, (void*)sceneCreateRawBounds, (void*)sceneReleaseRawBounds, (void*)sceneSetRawBoundsReport,
    (void*)sceneGetSimType, (void*)sceneGetHwSceneType, (void*)sceneGetMirrorManager, (void*)sceneSetMirrorManager, (void*)sceneSetGravity,
    (void*)sceneGetGravity, (void*)sceneSetShapePairFlags, (void*)sceneGetShapePairFlags, (void*)sceneRemoveShapePairs, (void*)sceneGetNbPairs,
    (void*)getPairFlagArray__5SceneCFP10NxPairFlagUi, (void*)sceneCreateMaterial, (void*)sceneGetMaterial, (void*)sceneGetNxMaterialArray,
    (void*)sceneReleaseMaterial, (void*)sceneGetHighestMaterialIndex, (void*)sceneFlushStream, (void*)simulate__5SceneFUi, (void*)sceneGetQueuedEvents,
    (void*)sceneSetSubStepSize, (void*)sceneGetSubStepSize, (void*)sceneReadProfileData, (void*)sceneGetLimits, (void*)sceneGetVRDReport,
    (void*)sceneSetUserTriggerReport, (void*)sceneGetUserTriggerReport, (void*)sceneSetUserContactReport, (void*)sceneGetUserContactReport, (void*)sceneRaycastAnyBounds,
    (void*)sceneRaycastAnyShape, (void*)sceneRaycastAllBounds, (void*)sceneRaycastAllShapes, (void*)sceneRaycastClosestBounds, (void*)sceneRaycastClosestShape,
    (void*)sceneOverlapAABBTriangles, (void*)sceneOverlapSphereShapes, (void*)sceneOverlapAABBShapes, (void*)sceneOverlapOBBShapes, (void*)sceneOverlapCapsuleShapes,
    (void*)sceneCullShapes, (void*)sceneCheckOverlapSphere, (void*)sceneCheckOverlapAABB, (void*)sceneCheckOverlapOBB, (void*)sceneCheckOverlapCapsule,
    (void*)sceneSetGroupCollisionFlag, (void*)sceneGetGroupCollisionFlag, (void*)sceneSetActorGroupPairFlags, (void*)sceneGetActorGroupPairFlags, (void*)sceneSetFilterOps,
    (void*)sceneSetFilterBool, (void*)sceneSetFilterConstant0, (void*)sceneSetFilterConstant1, (void*)sceneGetStats, (void*)sceneFlushCaches,
    (void*)sceneCreateRawBounds, (void*)sceneReleaseRawBounds, (void*)sceneSetRawBoundsReport, (void*)sceneCreateFluid, (void*)sceneReleaseFluid,
    (void*)sceneGetNbFluids, (void*)sceneGetFluids, (void*)sceneGetNbStaticShapes, (void*)sceneGetNbDynamicShapes, (void*)sceneGetNbDynamicSubShapes,
    (void*)sceneGetTotalNbShapes, (void*)sceneGetStaticShape, (void*)sceneGetDynamicShape, (void*)sceneRelease, (void*)sceneLockQueries,
    (void*)sceneUnlockQueries, (void*)__dt__5SceneFv, (void*)sceneCreateShape, (void*)sceneCreateBody, (void*)sceneCreatePrismaticJoint,
    (void*)sceneCreateCylindricalJoint, (void*)sceneCreatePointOnLineJoint, (void*)sceneCreatePointInPlaneJoint, (void*)sceneCreateFixedJoint, (void*)sceneCreateRevoluteJoint,
    (void*)sceneCreateSphericalJoint, (void*)sceneCreateDistanceJoint, (void*)sceneCreatePulleyJoint, (void*)sceneCreateD6Joint,
    (void*)removeJoint__5SceneFP7NvJoint, (void*)sceneGetNbJoints, (void*)sceneGetNbEffectors, (void*)sceneCreateSpringAndDamperEffector,
    (void*)removeEffector__5SceneFP25NvSpringAndDamperEffector, (void*)sceneFireCallBacks, (void*)swapBuffers__5SceneFPUi,
    (void*)sceneGetNxScene, (void*)sceneGetJointList, (void*)sceneGetDeadJointList, (void*)sceneGetEffectorList, 0,
};
