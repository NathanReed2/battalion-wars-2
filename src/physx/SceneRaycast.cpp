// SceneRaycast.cpp: the scene's ray casts (any, all, closest; against the shapes' boxes or the shapes).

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

#include "physx/OpcodePruner.h"
#include "physx/NxRaycastHit.h"
extern "C" void lock__7NxMutexFv(NxMutex* lock); // the scene lock
extern "C" void unlock__7NxMutexFv(NxMutex* lock);

// The scene's lock held for a scope
struct sPxSceneLock {
    sPxSceneLock(NxMutex* lock)
        : mLock(lock)
    {
        lock__7NxMutexFv(mLock);
    }
    ~sPxSceneLock() { unlock__7NxMutexFv(mLock); }

    NxMutex* mLock;
};

extern "C" int PxTlsGetValue(int n);                          // the calling thread's value n (FPU)
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner); // the calling thread's NPhaseContext, made when it has none

// The calling thread's context of the scene's near phase core
static inline NPhaseContext* nphaseContext(NPhaseCoreSingle* owner)
{
    NPhaseContext* context = (NPhaseContext*)PxTlsGetValue(owner->mTlsSlot);
    return context ? context : createContext__16NPhaseCoreSingleFv(owner);
}

// ---- the scene's queries on the broad phase's pruning engine: the overlaps, the cull, the ray casts ----

// The scene's queries run under the scene lock on the broad phase's pruning engine. They use the calling thread's
// near phase context: its containers hold the results, and it holds the engine's scratch.
static inline Opcode::PruningEngine* sceneEngine(Scene* self)
{
    return (Opcode::PruningEngine*)&self->mBroadPhase;
}

// The pruners of a shapes type (NX_STATIC_SHAPES 1: pruner 0; NX_DYNAMIC_SHAPES 2: pruners 1 .. 3)
static inline udword prunerMaskOf(u32 shapesType)
{
    udword mask = 0;
    if (shapesType & 1) {
        mask |= 1;
    }
    if (shapesType & 2) {
        mask |= 0xE;
    }
    return mask;
}

#include "physx/NxToIce.h"

// The scene's groups-mask filter operations: the result first
typedef void (*sPxGroupsMaskOp)(NxGroupsMask& c, const NxGroupsMask& a, const NxGroupsMask& b);
extern const sPxGroupsMaskOp gTable[8];

// The scene's groups mask filter of a shape: the three filter operations on the query's mask and the shape's,
// the result's being nonzero against the filter flag
static inline bool groupsFilter(Scene* self, Shape* shape, const NxGroupsMask* groupsMask)
{
    NxGroupsMask a;
    NxGroupsMask b;
    NxGroupsMask result;
    gTable[self->mFilterOp0](a, *groupsMask, self->mFilterConstant0);
    gTable[self->mFilterOp1](b, shape->mGroupsMask, self->mFilterConstant1);
    gTable[self->mFilterOp2](result, a, b);
    bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
    return nonZero == self->mFilterBool;
}

#include "physx/OpcodeCollider.h"

// ---- the ray casts: the engine's stab calls one of the callbacks below with each pruned object its ray meets; a
// callback returns false to stop ----

// The user's ray cast report (NxUserRaycastReport): its first method takes each hit, false stops
class NxUserRaycastReport {
public:
    virtual bool onHit(const NxRaycastHit& hit);
};

// What the any / all / closest ray casts hand their callbacks
struct sPxRaycastAnyQuery {
  NxRay ray;
  f32 maxDist;
  const NxGroupsMask* groupsMask;
  Scene* scene;
  bool found;
};

struct sPxRaycastAllQuery {
  NxRay ray;
  f32 maxDist;
  NxUserRaycastReport* report;
  u32 hintFlags;
  const NxGroupsMask* groupsMask;
  Scene* scene;
  u32 nbHits;
};

struct sPxRaycastClosestQuery {
  NxRay ray;
  f32 maxDist;
  NxRaycastHit* hit;
  u32 hintFlags;
  const NxGroupsMask* groupsMask;
  Scene* scene;
};

extern "C" bool PxRayAabbEntry(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* entry); // FPU
extern "C" f32 computeDistanceSquared(const NxRay* ray, const NxVec3* point, f32* t);                   // Observable: squared distance
extern "C" f32 PxFastSqrt(f32 x);                                                            // IceContainer: the square root

// Where the ray enters the shape's pruning box (false: it misses)
static inline bool rayBoxEntry(Shape* shape, NxRay& ray, NxVec3& entry)
{
    const IceMaths::AABB* box = ((Opcode::Prunable*)shape->mPrunable)->mPruner->GetWorldAABB(*(Opcode::Prunable*)shape->mPrunable);
    return PxRayAabbEntry((f32*)&box->mMin, (f32*)&box->mMax, &ray.origin.x, &ray.direction.x, &entry.x);
}

// the closest shape the ray hits (its raycast; the squared distance of the impact, else the distance it gives)
// a hit's impact y
static inline f32 impactY(const NxRaycastHit& hit)
{
    return hit.worldImpact.y;
}

#include "physx/OpcodeBoxPruning.h"

// any shape whose box the ray enters within the distance
extern "C" bool raycastAnyBoundsCallback(Opcode::Prunable* object, void* user)
{
    NxVec3 entry;
    sPxRaycastAnyQuery* query = (sPxRaycastAnyQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask && !groupsFilter(query->scene, shape, query->groupsMask)) {
        return true;
    }
    if (!rayBoxEntry(shape, query->ray, entry)) {
        return true;
    }
    if (PxFastSqrt(computeDistanceSquared(&query->ray, &entry, 0)) <= query->maxDist) {
        query->found = true;
        return false;
    }
    return true;
}

// any shape the ray hits within the distance
extern "C" bool raycastAnyShapeCallback(Opcode::Prunable* object, void* user)
{
    NxRaycastHit hit;
    sPxRaycastAnyQuery* query = (sPxRaycastAnyQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask && !groupsFilter(query->scene, shape, query->groupsMask)) {
        return true;
    }
    if (shape->raycast(&query->ray, query->maxDist, 0, &hit, 0)) {
        query->found = true;
        return false;
    }
    return true;
}

// every shape whose box the ray enters within the distance, reported (the entry, its distance)
extern "C" bool raycastAllBoundsCallback(Opcode::Prunable* object, void* user)
{
    NxVec3 entry;
    NxRaycastHit hit;
    sPxRaycastAllQuery* query = (sPxRaycastAllQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask && !groupsFilter(query->scene, shape, query->groupsMask)) {
        return true;
    }
    if (!rayBoxEntry(shape, query->ray, entry)) {
        return true;
    }
    if (PxFastSqrt(computeDistanceSquared(&query->ray, &entry, 0)) > query->maxDist) {
        return true;
    }
    query->nbHits++;
    hit.shape = (int)shape->getNxShape();
    hit.worldImpact = entry;
    f32 dz, dy, dx;
    dx = query->ray.origin.x - hit.worldImpact.x;
    dy = query->ray.origin.y - hit.worldImpact.y;
    dz = query->ray.origin.z - hit.worldImpact.z;
    hit.distance = PxFastSqrt(dx * dx + dy * dy + dz * dz);
    hit.faceID = hit.internalFaceID = 0;
    hit.u = 0.0f;
    hit.v = 0.0f;
    hit.flags = 0x13;
    return query->report->onHit(hit);
}

// every shape the ray hits within the distance, reported
extern "C" bool raycastAllShapesCallback(Opcode::Prunable* object, void* user)
{
    NxRaycastHit hit;
    sPxRaycastAllQuery* query = (sPxRaycastAllQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask) {
        Scene* scene = query->scene;
        NxGroupsMask result;
        NxGroupsMask b;
        NxGroupsMask a;
        gTable[scene->mFilterOp0](a, *query->groupsMask, scene->mFilterConstant0);
        gTable[scene->mFilterOp1](b, shape->mGroupsMask, scene->mFilterConstant1);
        gTable[scene->mFilterOp2](result, a, b);
        bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
        if (nonZero != scene->mFilterBool) {
            return true;
        }
    }
    if (!shape->raycast(&query->ray, query->maxDist, query->hintFlags, &hit, 0)) {
        return true;
    }
    query->nbHits++;
    f32 dz, dy, dx;
    dx = query->ray.origin.x - hit.worldImpact.x;
    dy = query->ray.origin.y - hit.worldImpact.y;
    dz = query->ray.origin.z - hit.worldImpact.z;
    f32 distance = PxFastSqrt(dx * dx + dy * dy + dz * dz);
    hit.shape = shape->mNxShape;
    hit.distance = distance;
    hit.flags |= 0x11;
    return query->report->onHit(hit);
}

// the closest shape box the ray enters within the distance (the squared distance kept)
extern "C" bool raycastClosestBoundsCallback(Opcode::Prunable* object, void* user)
{
    NxVec3 entry;
    sPxRaycastClosestQuery* query = (sPxRaycastClosestQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask && !groupsFilter(query->scene, shape, query->groupsMask)) {
        return true;
    }
    if (!rayBoxEntry(shape, query->ray, entry)) {
        return true;
    }
    if (PxFastSqrt(computeDistanceSquared(&query->ray, &entry, 0)) > query->maxDist) {
        return true;
    }
    f32 dy = query->ray.origin.y - entry.y;
    f32 dx = query->ray.origin.x - entry.x;
    f32 dz = query->ray.origin.z - entry.z;
    f32 distance = dx * dx + dy * dy + dz * dz;
    if (distance < query->hit->distance) {
        query->hit->distance = distance;
        query->hit->shape = (int)shape->getNxShape();
        query->hit->worldImpact = entry;
        query->hit->flags = 0x13;
    }
    return true;
}

extern "C" bool raycastClosestShapeCallback(Opcode::Prunable* object, void* user)
{
    NxRaycastHit hit;
    sPxRaycastClosestQuery* query = (sPxRaycastClosestQuery*)user;
    Shape* shape = (Shape*)object->mUserData;
    if (shape->mShapeFlags & 0x40) {
        return true;
    }
    if (query->groupsMask && !groupsFilter(query->scene, shape, query->groupsMask)) {
        return true;
    }
    if (!shape->raycast(&query->ray, query->maxDist, query->hintFlags, &hit, 0)) {
        return true;
    }
    f32 distance = 3.402823466e+38f;
    if (hit.flags & 2) {
        NxVec3 d;
        d.x = hit.worldImpact.x - query->ray.origin.x;
        d.y = impactY(hit) - query->ray.origin.y;
        d.z = hit.worldImpact.z - query->ray.origin.z;
        distance = d.x * d.x + d.y * d.y + d.z * d.z;
    } else if (hit.flags & 0x10) {
        distance = hit.distance;
    }
    if (distance < query->hit->distance) {
        *query->hit = hit;
        query->hit->distance = distance;
        query->hit->shape = shape->mNxShape;
        query->hit->flags |= 0x11;
    }
    return true;
}

// raycastAnyBounds / raycastAnyShape: whether a shape's box / a shape lies on the ray
extern "C" bool sceneRaycastAnyBounds(Scene* self, const NxRay* ray, u32 shapesType, u32 activeGroups, const NxGroupsMask* groupsMask,
                            f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    sPxRaycastAnyQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.groupsMask = groupsMask;
    query.scene = self;
    query.found = false;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastAnyBoundsCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    bool found = query.found;
    return found;
}

extern "C" bool sceneRaycastAnyShape(Scene* self, const NxRay* ray, u32 shapesType, u32 activeGroups, const NxGroupsMask* groupsMask,
                            f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    sPxRaycastAnyQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.groupsMask = groupsMask;
    query.scene = self;
    query.found = false;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastAnyShapeCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    bool found = query.found;
    return found;
}

// raycastAllBounds / raycastAllShapes: every hit reported; their count
extern "C" u32 sceneRaycastAllBounds(Scene* self, const NxRay* ray, NxUserRaycastReport* report, u32 shapesType, u32 activeGroups,
                           u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    sPxRaycastAllQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.report = report;
    query.hintFlags = hintFlags;
    query.groupsMask = groupsMask;
    query.scene = self;
    query.nbHits = 0;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastAllBoundsCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    u32 nb = query.nbHits;
    return nb;
}

extern "C" u32 sceneRaycastAllShapes(Scene* self, const NxRay* ray, NxUserRaycastReport* report, u32 shapesType, u32 activeGroups,
                           u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    sPxRaycastAllQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.report = report;
    query.hintFlags = hintFlags;
    query.groupsMask = groupsMask;
    query.scene = self;
    query.nbHits = 0;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastAllShapesCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    u32 nb = query.nbHits;
    return nb;
}

// raycastClosestBounds: the closest shape box on the ray (the hit's distance its square root); the
// shape, none when nothing is hit
extern "C" Shape* sceneRaycastClosestBounds(Scene* self, const NxRay* ray, u32 shapesType, NxRaycastHit* hit, u32 activeGroups,
                                      u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    hit->shape = 0;
    hit->distance = 3.402823466e+38f;
    hit->flags = 1;
    sPxRaycastClosestQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.hit = hit;
    query.hintFlags = hintFlags;
    query.groupsMask = groupsMask;
    query.scene = self;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastClosestBoundsCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    if (hit->shape) {
        hit->distance = PxFastSqrt(hit->distance);
        return ((NxShapeInterface*)hit->shape)->mNvShape;
    }
    return 0;
}

// raycastClosestShape: the closest shape on the ray (its own test; the hit's distance its square
// root); the shape, none when nothing is hit
extern "C" Shape* sceneRaycastClosestShape(Scene* self, const NxRay* ray, u32 shapesType, NxRaycastHit* hit, u32 activeGroups,
                                      u32 hintFlags, const NxGroupsMask* groupsMask, f32 maxDist)
{
    sPxSceneLock guard(&self->mLock.mMutex);
    hit->shape = 0;
    hit->distance = 3.402823466e+38f;
    hit->flags = 1;
    sPxRaycastClosestQuery query;
    query.ray = *ray;
    query.maxDist = maxDist;
    query.hit = hit;
    query.hintFlags = hintFlags;
    query.groupsMask = groupsMask;
    query.scene = self;
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Stab(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::StabCallback)raycastClosestShapeCallback, &query,
                            *(const IceMaths::Ray*)ray, prunerMaskOf(shapesType), maxDist, activeGroups);
    if (hit->shape) {
        hit->distance = PxFastSqrt(hit->distance);
        return ((NxShapeInterface*)hit->shape)->mNvShape;
    }
    return 0;
}
