// NPhaseCoreSingle.cpp: the single-threaded near phase core: shape pairs inserted, purged and run, the contact and
// trigger callbacks, the debug data.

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

// A body's solver record: the row reads its 3x3 matrix.
struct sJointSolverBody {
  u8 pad_00[0x40];
  NxMat33 mInvInertia;
};

// One constraint row of the row container (jointAddRow appends it).
struct sAxisConstraintRow {
  NxVec3 mLinear;               // the plane normal
  f32 mTargetVelocity;
  NxVec3 mAngular0;               // lever arm of body 0 cross the normal
  f32 mError;
  NxVec3 mAngular1;               // lever arm of body 1 cross the normal
  f32 mAccumulatedImpulse;
  NxVec3 mAngular0Response;               // body 0's matrix times mAngular0
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // body 1's matrix times mAngular1
  f32 mMaxForce;
  sJointSolverBody* mBody0;
  sJointSolverBody* mBody1;
  Constraint* mpOwner;   // the row's owner: a Joint or a contact patch
  u32 mType : 5;
  u32 mDisabled : 1;
  u32 mFrictionSaturated : 3;
  u32 mUnilateral : 1;
  u32 mAngularOnly : 1;
  u32 mBreakExempt : 1;           // does nothing when it is set
  u32 mContactForceDwordOffset : 10;
  u32 mSpareBits : 10;
  f32 mInvResponse;
  f32 mErrorGain;
};

// The allocator of the container's rows.
class AxisConstraintRowAllocator {
public:
    virtual void releaseSolver() = 0;
    virtual void generalSolver() = 0;
    virtual sAxisConstraintRow* allocate(u32 capacity) = 0;
    virtual void release(sAxisConstraintRow* rows) = 0;
};

// The row container (jointAddRow grows it).
struct sAxisConstraintRowPool {
    sAxisConstraintRow* getRow(u32 index);

  sJointSolverBody* mpDefaultBody;   // a new row's two bodies
  AxisConstraintRowAllocator* allocator;
  sAxisConstraintRow* rows;
  u32 capacity;
  u32 count;
};

// The constraint rows of a group, passed on to the joints and contact patches.
class AxisConstraintPool {
public:
  u8 pad_00[0x14];
  sAxisConstraintRowPool mRows;
};

// NearPhasePairCache's operator delete.

inline void NearPhasePairCache::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// ICE's bits of a float
#define IR(x) ((udword&)(x))

extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" sPxPairManagerEntry* findPair__11PairManagerCFUsUs(PairManager* self, u32 id0, u32 id1); // Observable.cpp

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
extern "C" int needPairContacts__5SceneFP5ShapeP5ShapeUi(Scene* scene, Shape* shape0, Shape* shape1, int stamp); // a pair test

// ---- the near phase core's members ----

extern "C" void purge__12TriggerPairsFP5Shape(void* object, u32 id);            // the id's trigger pairs removed

// The pair list's sentinel, shaped as an interaction record
static inline ShapeInstancePair2* nphaseSentinel(NPhaseCoreSingle* self)
{
    return &self->mPairListHead;
}

extern "C" int PxTlsGetValue(int n);                          // the calling thread's value n (FPU)
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner); // the calling thread's NPhaseContext, made when it has none
extern "C" void updateShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2R13NPhaseContext(NPhaseCoreSingle* self, ShapeInstancePair2* pair, NPhaseContext* context); // a touched pair's narrow phase
extern "C" void insertTriggerPairs__16NPhaseCoreSingleFR13NPhaseContext(NPhaseCoreSingle* self, NPhaseContext* context);
extern "C" void doCCDShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle* self, ShapeInstancePair2* pair);

// The calling thread's context of the scene's near phase core
static inline NPhaseContext* nphaseContext(NPhaseCoreSingle* owner)
{
    NPhaseContext* context = (NPhaseContext*)PxTlsGetValue(owner->mTlsSlot);
    return context ? context : createContext__16NPhaseCoreSingleFv(owner);
}

// A body whose wake counter copy is all zero bits; no body counts as one
static inline bool nphaseBodyAsleep(Body* body)
{
    if (body) {
        f32 counter = body->mWakeCounter;
        return *(u32*)&counter == 0;
    }
    return true;
}

#include "physx/CollisionMap.h"

extern CollisionMap gCollisionMap; // PhysicsSDK.cpp
extern "C" int needPairContacts__5SceneFP5ShapeP5ShapeUi(Scene* scene, Shape* shape0, Shape* shape1, int stamp); // a pair test
extern "C" void doCCDMotion__12CollisionMapCFPC5ShapePC5ShapeR5Scene(CollisionMap* object, Shape* shape0, Shape* shape1, Scene* scene);

extern "C" void shapePairCollide(CollisionMap* object, Shape* a, Shape* b, void* c, void* d);

extern "C" void triggerPairsUpdate(CollisionMap* object, void* pairs, void* a, NPhaseContext* context); // the trigger pairs' update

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

// A run of words added to a container (OPCODE's Container::Add: nothing without entries)
static inline void addWords(IceCore::Container& container, const udword* entries, udword nb)
{
    if (entries && nb) {
        container.Add(entries, nb);
    }
}

extern "C" void computeSumForces__18NearPhasePairCacheFR6NxVec3R6NxVec3(NearPhasePairCache* cache, NxVec3* normalForce, NxVec3* frictionForce);

// A pair's contact stream appended to a pair list: its size in bytes, then its words.
static inline void addStream(IceCore::Container& pairs, const NxContactPair& contact, NearPhasePairCache* cache)
{
    udword size = cache->mContacts.mStream.GetNbEntries() * sizeof(udword);
    pairs.Add(size);
    addWords(pairs, contact.stream, size / sizeof(udword));
}

// A trigger shape pair: the element of the core's pair lists and of the thread context's trigger pair array
struct sNPhaseTriggerPair {
  u32 mpTriggerShape;
  u32 mpOtherShape;
};

// a thread context's trigger pairs
static inline NxArray<sNPhaseTriggerPair>& triggerPairsOf(NPhaseContext* context)
{
    return *(NxArray<sNPhaseTriggerPair>*)&context->mTriggerPairsBegin;
}

// the pairs appended to the lists' second (current) list
static inline void addPairs(TriggerPairs& lists, NxArray<sNPhaseTriggerPair>& pairs)
{
    for (u32 i = 0; i < pairs.size(); i++) {
        ((NxArray<sNPhaseTriggerPair>*)lists.mpCurrentPairs)->pushBack(pairs[i]);
    }
}

// A shape pair handed to addTriggerData: the two shapes and the pair's type
struct sPxTriggerDataPair {
  u8* triggerShape;
  u8* otherShape;
  s32 status;
};

// A contact for the visual remote debugger: the shapes' debugger objects, the point, the patch
// normal, the separation; the last two words are not written here
struct sNvVRDContact {
  NpShapeCoreView* shape0;
  NpShapeCoreView* shape1;
  NxVec3 point;
  NxVec3 normal;
  f32 separation;
  u32 featureIndex0;
  u32 featureIndex1;
};

// The debugger's reporter: the contacts in blocks, then the core's pair entries
class NvVRDReporter {
public:
    virtual void reportContacts(sNvVRDContact* contacts, u32 count);
    virtual void reportPairs(sPxVRDPairEntry* entries, u32 count);
};

// A shape's actor is at rest: no body, or a body whose wake counter is 0
static inline bool actorAtRest(Shape* shape)
{
    Body* body = shape->mBody;
    if (body) {
        f32 counter = body->mWakeCounter;
        return IR(counter) == 0;
    }
    return true;
}

// The debugger object a core shape keeps, as a getter
static inline u32 shapeObject(const u8* shape)
{
    return *(u32*)(shape + 0x9C);
}

extern "C" void sortPools__14SIPPoolManagerFv(SIPPoolManager* self);
extern "C" ShapeInstancePair2* createInstance__14SIPPoolManagerFR5ShapeR5ShapeUi(SIPPoolManager* self, Shape& shape0, Shape& shape1, u32 flags);
extern "C" void deleteInstance__14SIPPoolManagerFP18ShapeInstancePair2(SIPPoolManager* self, ShapeInstancePair2* sip);
extern "C" void notifyBodyContacts__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle*, ShapeInstancePair2* pair);
extern "C" void releasePair__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle* self, ShapeInstancePair2* pair);

// the core: the base's thread slot and lock, the pair lists, the empty pair list (its
// sentinel), the pool manager, then the touched pairs' array on its 32 words
NPhaseCoreSingle::NPhaseCoreSingle(void* owner)
    : NPhaseCore(owner)
{
    mPairCount = 0;
    mpTouchBuff = (u32)mTouchBuff;
    mTouchBuffCapacity = 0x20;
    mbInNarrowPhase = 0;
    mbInCCDPhase = 0;
}

// the members in reverse, then the base's (inline) destructor
NPhaseCoreSingle::~NPhaseCoreSingle() {}

// a pair made by the pool manager (the smaller shape id first) and linked: at the list's head when
// either shape has no body, else at its tail; touched, and counted in the scene's statistics (word 0, maximum word 1)
ShapeInstancePair2* NPhaseCoreSingle::insertPair(Shape& shape0, Shape& shape1)
{
    Shape* first;
    Shape* second;
    if ((u32)shape0.mId <= (u32)shape1.mId) {
        first = &shape0;
        second = &shape1;
    } else {
        first = &shape1;
        second = &shape0;
    }
    ShapeInstancePair2* pair = createInstance__14SIPPoolManagerFR5ShapeR5ShapeUi(&mSIPPoolManager, *first, *second,
                                                                 0xFFFFFFFF);
    if (!pair->shape0->mBody || !pair->shape1->mBody) {
        pair->prev = nphaseSentinel(this);
        pair->next = mPairListHead.next;
        mPairListHead.next->prev = pair;
        mPairListHead.next = pair;
    } else {
        pair->next = nphaseSentinel(this);
        pair->prev = mPairListHead.prev;
        mPairListHead.prev->next = pair;
        mPairListHead.prev = pair;
    }
    mPairCount++;
    if (mTouchBuffCount >= mTouchBuffCapacity) {
        flushTouchBuff();
    }
    ((ShapeInstancePair2**)mpTouchBuff)[mTouchBuffCount] = pair;
    mTouchBuffCount++;
    statRaise(shape0.mScene->mStats, 0);
    return pair;
}

// the touched pairs stamped with the scene's step, the list emptied
void NPhaseCoreSingle::flushTouchBuff()
{
    for (u32 i = 0; i < mTouchBuffCount; i++) {
        ((ShapeInstancePair2**)mpTouchBuff)[i]->timeStamp = ((Scene*)mScene)->mTimeStamp;
    }
    mTouchBuffCount = 0;
}

// the pairs of a shape reported and released
void NPhaseCoreSingle::purgeShapePairs(NPhasePairCallback callback, void* userData, Shape* shape)
{
    ShapeInstancePair2* sentinel = nphaseSentinel(this);
    ShapeInstancePair2* next;
    ShapeInstancePair2* pair = mPairListHead.next;
    while (pair != sentinel) {
        next = pair->next;
        if (shape == pair->shape0 || shape == pair->shape1) {
            callback(pair, userData);
            releasePair__16NPhaseCoreSingleFP18ShapeInstancePair2(this, pair);
        }
        pair = next;
    }
}

// every pair reported and released
void NPhaseCoreSingle::purgeAllPairs(NPhasePairCallback callback, void* userData)
{
    ShapeInstancePair2* sentinel = nphaseSentinel(this);
    ShapeInstancePair2* next;
    ShapeInstancePair2* pair = mPairListHead.next;
    while (pair != sentinel) {
        next = pair->next;
        callback(pair, userData);
        releasePair__16NPhaseCoreSingleFP18ShapeInstancePair2(this, pair);
        pair = next;
    }
}

// the pairs not stamped with the scene's step reported and released
void NPhaseCoreSingle::purgeObsoletePairs(NPhasePairCallback callback, void* userData)
{
    ShapeInstancePair2* sentinel = nphaseSentinel(this);
    ShapeInstancePair2* next;
    ShapeInstancePair2* pair = mPairListHead.next;
    while (pair != sentinel) {
        next = pair->next;
        if (pair->timeStamp != ((Scene*)mScene)->mTimeStamp) {
            callback(pair, userData);
            releasePair__16NPhaseCoreSingleFP18ShapeInstancePair2(this, pair);
        }
        pair = next;
    }
}

// the narrow phase flag set, then the pool manager's
void NPhaseCoreSingle::beginNarrowPhase()
{
    mbInNarrowPhase = 1;
    sortPools__14SIPPoolManagerFv(&mSIPPoolManager);
}

// the touch list flushed, the pairs touched this step run and their bodies notified, then
// the trigger pairs; the narrow phase flag cleared
void NPhaseCoreSingle::narrowPhase()
{
    flushTouchBuff();
    for (ShapeInstancePair2* pair = mPairListHead.next; pair != nphaseSentinel(this); pair = pair->next) {
        Scene* scene = (Scene*)mScene;
        if (pair->timeStamp == scene->mTimeStamp) {
            updateShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2R13NPhaseContext(this, pair, nphaseContext(scene->mNPhaseCore));
            notifyBodyContacts__16NPhaseCoreSingleFP18ShapeInstancePair2(this, pair);
        }
    }
    insertTriggerPairs__16NPhaseCoreSingleFR13NPhaseContext(this, nphaseContext(((Scene*)mScene)->mNPhaseCore));
    mbInNarrowPhase = 0;
}

// a pair with contacts (flag 2) reported to the first shape's body that is there
extern "C" void notifyBodyContacts__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle*, ShapeInstancePair2* pair)
{
    if (pair->flags & 2) {
        Body* body0 = pair->shape0->mBody;
        Body* body1 = pair->shape1->mBody;
        if (!body0) {
            body0 = body1;
            body1 = 0;
        }
        body0->groupNotifyContact(body1, (sPxContactListLink*)pair);
    }
}

// a touched pair's narrow phase: nothing when both bodies sleep or its shapes have not moved since (their
// stamps); a pair that passes gets its contacts again with bit 0 the old touch and bit 1 the new;
// another one ends its touch
extern "C" void updateShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2R13NPhaseContext(NPhaseCoreSingle* self, ShapeInstancePair2* pair, NPhaseContext* context)
{
    Shape* shape0 = pair->shape0;
    Shape* shape1 = pair->shape1;
    if (nphaseBodyAsleep(shape0->mBody) && nphaseBodyAsleep(shape1->mBody)) {
        return;
    }
    NearPhasePairCache* cache = &pair->cache;
    Scene* scene = (Scene*)self->mScene;
    if (needPairContacts__5SceneFP5ShapeP5ShapeUi(scene, shape0, shape1, scene->mTimeStamp)) {
        bool unchanged = false;
        if (pair->lastUpdateCounterA == pair->shape0->mPrevPoseStamp && pair->lastUpdateCounterB == pair->shape1->mPrevPoseStamp) {
            unchanged = true;
        }
        if (unchanged) {
            return;
        }
        pair->flags &= ~1;
        if (cache->mContacts.mNumPoints) {
            pair->flags |= 1;
        }
        cache->mContacts.reset();
        shapePairCollide(&gCollisionMap, shape0, shape1, cache, context);
        pair->lastUpdateCounterA = shape0->mPrevPoseStamp;
        pair->lastUpdateCounterB = shape1->mPrevPoseStamp;
        pair->flags &= ~2;
        if (cache->mContacts.mNumPoints) {
            pair->flags |= 2;
        }
    } else {
        pair->flags &= ~3;
        if (cache->mContacts.mNumPoints) {
            pair->flags |= 1;
        }
        cache->mContacts.reset();
    }
}

// the CCD flag set, as beginNarrowPhase
void NPhaseCoreSingle::beginCCDPhase()
{
    mbInCCDPhase = 1;
    sortPools__14SIPPoolManagerFv(&mSIPPoolManager);
}

// the touch list flushed, then the pairs touched this step with a body awake and both bodies (where
// there) flagged 0x100 run through; the CCD flag cleared
void NPhaseCoreSingle::doCCDMotions()
{
    flushTouchBuff();
    for (ShapeInstancePair2* pair = mPairListHead.next; pair != nphaseSentinel(this); pair = pair->next) {
        if (pair->timeStamp != ((Scene*)mScene)->mTimeStamp) {
            continue;
        }
        if (nphaseBodyAsleep(pair->shape0->mBody) && nphaseBodyAsleep(pair->shape1->mBody)) {
            continue;
        }
        Body* body0 = pair->shape0->mBody;
        Body* body1 = pair->shape1->mBody;
        if ((!body0 || (body0->mInternalFlags & 0x100)) && (!body1 || (body1->mInternalFlags & 0x100))) {
            doCCDShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2(this, pair);
        }
    }
    mbInCCDPhase = 0;
}

// a pair that passes and whose CCD stamps are not its shapes' stamps any more goes to the
// collision map's CCD motion
extern "C" void doCCDShapeInstancePair__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle* self, ShapeInstancePair2* pair)
{
    Scene* scene = (Scene*)self->mScene;
    if (needPairContacts__5SceneFP5ShapeP5ShapeUi(scene, pair->shape0, pair->shape1, scene->mTimeStamp)) {
        bool unchanged = false;
        if (pair->lastUpdateCounterA == pair->shape0->mPrevPoseStamp && pair->lastUpdateCounterB == pair->shape1->mPrevPoseStamp) {
            unchanged = true;
        }
        if (!unchanged) {
            doCCDMotion__12CollisionMapCFPC5ShapePC5ShapeR5Scene(&gCollisionMap, pair->shape0, pair->shape1, (Scene*)self->mScene);
        }
    }
}

void NPhaseCoreSingle::visualize(NxU32, NxFoundation::DebugRenderable&) {}

// a pair's report events (8: touch, 4: end, 2: start, from its touch bits 0 and 1) and its contact cache;
// nothing when both bodies sleep, no cache without a bit
extern "C" void computePairEvents__16NPhaseCoreSingleFP18ShapeInstancePair2RUiRP18NearPhasePairCache(NPhaseCoreSingle*, ShapeInstancePair2* pair, u32* events, NearPhasePairCache** cache)
{
    *events = 0;
    *cache = &pair->cache;
    if (nphaseBodyAsleep(pair->shape0->mBody) && nphaseBodyAsleep(pair->shape1->mBody)) {
        return;
    }
    u32 flags = pair->flags;
    if (flags & 1) {
        if (flags & 2) {
            *events = 8;
        } else {
            *events = 4;
        }
    } else if (flags & 2) {
        *events = 2;
    } else {
        *cache = 0;
    }
}

// a pair's report: the actors, its contact stream and force sums (none without a cache),
// to the user's report, or else appended to the pair list (the events, the pair, the stream's size in bytes and words)
extern "C" void callContactCallback__16NPhaseCoreSingleFP19NxUserContactReportRQ27IceCore9ContainerP18ShapeInstancePair2P18NearPhasePairCacheUi(NPhaseCoreSingle* self, NxUserContactReport* report, IceCore::Container* pairs, ShapeInstancePair2* pair,
                            NearPhasePairCache* cache, u32 events)
{
    NxContactPair contact;
    contact.stream = 0;
    contact.actors[0] = pair->shape0->mActorInterface;
    contact.actors[1] = pair->shape1->mActorInterface;
    if (cache) {
        contact.stream = cache->mContacts.mStream.GetEntries();
        computeSumForces__18NearPhasePairCacheFR6NxVec3R6NxVec3(cache, &contact.sumNormalForce, &contact.sumFrictionForce);
    } else {
        contact.stream = 0;
        contact.sumFrictionForce.x = contact.sumFrictionForce.y = contact.sumFrictionForce.z = 0.0f;
        contact.sumNormalForce.x = contact.sumNormalForce.y = contact.sumNormalForce.z = 0.0f;
    }
    if (report) {
        report->onContactNotify(contact, events);
    } else {
        pairs->Add((udword)events);
        addWords(*pairs, (const udword*)&contact, sizeof(contact) / sizeof(udword));
        if (contact.stream) {
            addStream(*pairs, contact, cache);
        } else {
            pairs->Add((udword)0);
        }
    }
}

// the contact report: each pair's flags (its shapes' groups' actor group pair flags, and its
// own entry in the scene's pair table) against its events; a pair touched this step reports what happened,
// another one that was touching reports its end (flag 4)
void NPhaseCoreSingle::callContactCallbacks(NxUserContactReport* report, IceCore::Container& pairs)
{
    for (ShapeInstancePair2* pair = mPairListHead.next; pair != nphaseSentinel(this); pair = pair->next) {
        Shape* shape0 = pair->shape0;
        Shape* shape1 = pair->shape1;
        u32 flags = ((Scene*)mScene)->getActorGroupPairFlags(shape0->mActorGroup, shape1->mActorGroup);
        sPxPairManagerEntry* entry =
            findPair__11PairManagerCFUsUs(&((Scene*)mScene)->mPairManager, (u16)shape0->mId, (u16)shape1->mId);
        if (entry) {
            flags |= entry->mValue;
        }
        if (pair->timeStamp == ((Scene*)mScene)->mTimeStamp) {
            u32 events = 0;
            NearPhasePairCache* cache = 0;
            if (flags & 0x7E) {
                computePairEvents__16NPhaseCoreSingleFP18ShapeInstancePair2RUiRP18NearPhasePairCache(this, pair, &events, &cache);
            }
            if (events & flags) {
                callContactCallback__16NPhaseCoreSingleFP19NxUserContactReportRQ27IceCore9ContainerP18ShapeInstancePair2P18NearPhasePairCacheUi(this, report, &pairs, pair, cache, events & flags);
            }
        } else if ((pair->flags & 2) && (flags & 4)) {
            callContactCallback__16NPhaseCoreSingleFP19NxUserContactReportRQ27IceCore9ContainerP18ShapeInstancePair2P18NearPhasePairCacheUi(this, report, &pairs, pair, 0, flags & 4);
        }
    }
}

// a group's rows: each actor of the chain adds its joints' rows, then
// each of its contact pairs its contacts'
void NPhaseCoreSingle::processGroupToAxisConstraints(AxisConstraintPool& pool, Body* body, f32 a, f32 b)
{
    sAxisConstraintRowPool* rows = &pool.mRows;
    for (Body* actor = body; actor; actor = actor->mConstraintGroup.mNext) {
        actor->processJointsToAxisConstraints(rows, a, b);  // b unused
        for (ShapeInstancePair2* pair = (ShapeInstancePair2*)actor->mpContactList; pair; pair = (ShapeInstancePair2*)pair->nextInBodyContactList) {
            pair->cache.processContacts(pool, *(Scene*)mScene, a, b);
        }
    }
}

// the trigger pairs and the argument to the collision map's update with the thread's context
void NPhaseCoreSingle::updateTriggerCallbackBuffer(void* a)
{
    NPhaseContext* context = nphaseContext(((Scene*)mScene)->mNPhaseCore);
    triggerPairsUpdate(&gCollisionMap, &mTriggerPairs, a, context);
}

// the trigger pair lists rid of an id's pairs
void NPhaseCoreSingle::purgeTriggerPair(Shape* shape)
{
    purge__12TriggerPairsFP5Shape(&mTriggerPairs, (u32)shape);
}

// the thread context's trigger pairs appended to the core's current pair list, then the context's list emptied
extern "C" void insertTriggerPairs__16NPhaseCoreSingleFR13NPhaseContext(NPhaseCoreSingle* self, NPhaseContext* context)
{
    addPairs(self->mTriggerPairs, triggerPairsOf(context));
    clear(triggerPairsOf(context));
}

// a pair counted in the scene's statistics (word 0), unlinked, back to the pool manager, the pair count down
extern "C" void releasePair__16NPhaseCoreSingleFP18ShapeInstancePair2(NPhaseCoreSingle* self, ShapeInstancePair2* pair)
{
    pair->shape0->mScene->mStats.mCounters[0]++;
    pair->next->prev = pair->prev;
    pair->prev->next = pair->next;
    pair->prev = pair;
    pair->next = pair;
    deleteInstance__14SIPPoolManagerFP18ShapeInstancePair2(&self->mSIPPoolManager, pair);
    self->mPairCount--;
}

// the contacts of every pair touched this step whose actors are
// not both at rest, read from its cache's stream and reported in blocks of 0x400; then the trigger pair entries,
// reported and emptied
void NPhaseCoreSingle::getVRDData(NvVRDReporter* reporter)
{
    sNvVRDContact contacts[0x400];
    int count = 0;
    for (ShapeInstancePair2* pair = mPairListHead.next; pair != nphaseSentinel(this); pair = pair->next) {
        if (pair->timeStamp != ((Scene*)mScene)->mTimeStamp) {
            continue;
        }
        if (actorAtRest(pair->shape0) && actorAtRest(pair->shape1)) {
            continue;
        }
        NxContactStreamIterator it(pair->cache.mContacts.mStream.mEntries);
        while (it.goNextPair()) {
            while (it.goNextPatch()) {
                while (it.goNextPoint()) {
                    sNvVRDContact& contact = contacts[count];
                    contact.point = it.getPoint();
                    contact.normal = it.getPatchNormal();
                    contact.shape0 = it.getShape(0)->mNvShape->getNpShape();
                    contact.shape1 = it.getShape(1)->mNvShape->getNpShape();
                    contact.separation = it.getSeparation();
                    if (++count == 0x400) {
                        reporter->reportContacts(contacts, count);
                        count = 0;
                    }
                }
            }
        }
    }
    if (count > 0) {
        reporter->reportContacts(contacts, count);
    }
    NxArray<sPxVRDPairEntry, PxArrayKujuAllocator>& entries = mVRDPairs;
    if (entries.size()) {
        reporter->reportPairs(entries.mBegin, entries.size());
        clear(entries);
    }
}

// each pair not of type 4 appended to the core's trigger data as its shapes' debugger objects and type
void NPhaseCoreSingle::addTriggerData(NxArray<sPxTriggerDataPair>* pairs)
{
    NxArray<sPxVRDPairEntry, PxArrayKujuAllocator>& entries = mVRDPairs;
    for (sPxTriggerDataPair* pair = pairs->mBegin; pair != pairs->mEnd; pair++) {
        if (pair->status != 4) {
            sPxVRDPairEntry entry;
            entry.mpTriggerShape = shapeObject(pair->triggerShape);
            entry.mpOtherShape = shapeObject(pair->otherShape);
            entry.mStatus = pair->status;
            pushBackB(entries, entry);
        }
    }
}
