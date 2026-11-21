// SceneCollisionQueries.cpp: the scene's overlap queries: the shapes meeting a sphere, box, capsule or planes, the
// triangles in a box.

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

static inline void sub(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

#include "physx/OpcodePruner.h"
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" void lock__7NxMutexFv(NxMutex* lock); // the lock / unlock pair on the scene's lock
extern "C" void unlock__7NxMutexFv(NxMutex* lock);

extern "C" u32 getNbStaticSubShapes__10BroadPhaseCFv(const BroadPhase* self);

extern "C" int PxTlsGetValue(int n);                          // the calling thread's value n (FPU)
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner); // the calling thread's NPhaseContext, made when it has none

// The calling thread's context of the scene's near phase core
static inline NPhaseContext* nphaseContext(NPhaseCoreSingle* owner)
{
    NPhaseContext* context = (NPhaseContext*)PxTlsGetValue(owner->mTlsSlot);
    return context ? context : createContext__16NPhaseCoreSingleFv(owner);
}

// ---- the scene's queries on the broad phase's pruning engine: the overlaps, the cull, the ray casts ----

// The scene's queries run under the scene lock on the broad phase (an Opcode::PruningEngine). They use the
// calling thread's near phase context: two of its containers hold the results, and another holds the engine's
// scratch.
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

extern "C" u32 sceneReportPrunedShapes(Scene* self, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes, Shape** shapes,
                           void* callback, NxGroupsMask* groupsMask, int flag); // the pruned shapes out
extern "C" u32 sceneReportShapesInSphere(Scene* self, const NxSphere* sphere, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask); // the same, each shape tested
extern "C" u32 sceneReportShapesInBounds(Scene* self, const NxBounds3* bounds, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask);
extern "C" u32 sceneReportShapesInCapsule(Scene* self, const NxCapsule* capsule, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask);

#include "physx/NxToIce.h"

extern "C" u32 sceneReportShapesInBox(Scene* self, const NxBox* box, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask);

// The scene's groups-mask filter operations: the result first
typedef void (*sPxGroupsMaskOp)(NxGroupsMask& c, const NxGroupsMask& a, const NxGroupsMask& b);
extern const sPxGroupsMaskOp gTable[8];

// The user's shapes report of the scene's overlap queries (its slot 0 takes a batch; false stops the query)
class UserShapesReport {
public:
    virtual bool onEvent(u32 nb, Shape** shapes) = 0;
};

// The scene's groups mask filter of a shape: the three filter operations on the query's mask and the shape's,
// the result's being nonzero compared against the filter flag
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

extern "C" Shape* getStaticSubShape__10BroadPhaseCFUi(const BroadPhase* self, u32 i);

// A mesh triangle's three vertex indices
struct sPxTriangleIndices {
  u32 v[3];
};

// The SDK's NxBounds3::getCenter / getExtents
static inline void boundsCenter(const NxBounds3* b, NxVec3& center)
{
    center.x = b->min.x + b->max.x;
    center.y = b->min.y + b->max.y;
    center.z = b->min.z + b->max.z;
    center.x *= 0.5f;
    center.y *= 0.5f;
    center.z *= 0.5f;
}

static inline void boundsExtents(const NxBounds3* b, NxVec3& extents)
{
    extents.x = b->max.x - b->min.x;
    extents.y = b->max.y - b->min.y;
    extents.z = b->max.z - b->min.z;
    extents.x *= 0.5f;
    extents.y *= 0.5f;
    extents.z *= 0.5f;
}

// The mesh of a triangle mesh shape (type 6): its vertices, triangles (three vertex indices) and OPCODE model
struct sPxTriangleMeshData {
  u8 pad_00[0x10];
  NxVec3* vertices;
  sPxTriangleIndices* triangles;
  u8 pad_18[0x2C];
  Opcode::HybridModel* model;
};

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

// The SDK's NxBounds3::intersects (this box against the bounds)
static inline bool boxIntersects(const IceMaths::AABB* box, const NxBounds3* b)
{
    if (b->min.x > box->mMax.x || box->mMin.x > b->max.x) {
        return false;
    }
    if (b->min.y > box->mMax.y || box->mMin.y > b->max.y) {
        return false;
    }
    if (b->min.z > box->mMax.z || box->mMin.z > b->max.z) {
        return false;
    }
    return true;
}

// The SDK's NxMat34::getColumnMajor44
static inline void columnMajor44(const NxMat34& pose, f32* d)
{
    d[0] = pose.rotation.m[0][0];
    d[4] = pose.rotation.m[0][1];
    d[8] = pose.rotation.m[0][2];
    d[1] = pose.rotation.m[1][0];
    d[5] = pose.rotation.m[1][1];
    d[9] = pose.rotation.m[1][2];
    d[2] = pose.rotation.m[2][0];
    d[6] = pose.rotation.m[2][1];
    d[10] = pose.rotation.m[2][2];
    f32 x, y, z;
    z = pose.translation.z;
    y = pose.translation.y;
    x = pose.translation.x;
    d[12] = x;
    d[13] = y;
    d[14] = z;
    d[3] = d[7] = d[11] = 0.0f;
    d[15] = 1.0f;
}

// The SDK's TriangleMesh::computeWorldTriangle: each vertex M v + t
static inline void computeWorldTriangle(const sPxTriangleMeshData* mesh, WorldTriangle& worldTri, NxU32 index,
                                        const NxMat34& m)
{
    const sPxTriangleIndices& t = mesh->triangles[index];
    const NxVec3* vertices = mesh->vertices;
    (m).multiply(vertices[t.v[0]], worldTri.verts[0]);
    (m).multiply(vertices[t.v[1]], worldTri.verts[1]);
    (m).multiply(vertices[t.v[2]], worldTri.verts[2]);
}

// a triangle mesh shape's mesh
static inline sPxTriangleMeshData* meshOf(Shape* shape)
{
    return *(sPxTriangleMeshData**)((u8*)shape + 0x128);
}

#include "physx/OpcodeBoxPruning.h"

// the pruned objects' shapes (not disabled unless all are asked for; passing the groups mask filter) out
// batches of nbShapes, each batch to the callback; the count of the last batch, or -1 when the callback took them all
extern "C" u32 sceneReportPrunedShapes(Scene* self, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes, Shape** shapes,
                           void* callback, NxGroupsMask* groupsMask, int all)
{
    while (nbObjects) {
        u32 n = nbObjects > nbShapes ? nbShapes : nbObjects;
        Shape** out = shapes;
        nbObjects -= n;
        while (n--) {
            Shape* shape = (Shape*)(*objects++)->mUserData;
            if (!all && (shape->mActorPublicFlags & 1)) {
                continue;
            }
            if (groupsMask && !groupsFilter(self, shape, groupsMask)) {
                continue;
            }
            *out++ = (Shape*)shape->getNxShape();
        }
        u32 count = out - shapes;
        if (!callback) {
            return count;
        }
        if (!((UserShapesReport*)callback)->onEvent(count, shapes)) {
            return count;
        }
    }
    return 0xFFFFFFFF;
}

// as sceneReportPrunedShapes (disabled shapes always skipped), each shape also tested against the sphere
extern "C" u32 sceneReportShapesInSphere(Scene* self, const NxSphere* sphere, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask)
{
    while (nbObjects) {
        u32 n = nbObjects > nbShapes ? nbShapes : nbObjects;
        Shape** out = shapes;
        nbObjects -= n;
        while (n--) {
            Shape* shape = (Shape*)(*objects++)->mUserData;
            if (shape->mActorPublicFlags & 1) {
                continue;
            }
            if (groupsMask && !groupsFilter(self, shape, groupsMask)) {
                continue;
            }
            if (shape->checkOverlapSphere((NxSphere*)sphere)) {
                *out++ = (Shape*)shape->getNxShape();
            }
        }
        u32 count = out - shapes;
        if (!callback) {
            return count;
        }
        if (!((UserShapesReport*)callback)->onEvent(count, shapes)) {
            return count;
        }
    }
    return 0xFFFFFFFF;
}

// the shape base's overlap tests (no overlap)
extern "C" bool shapeCheckOverlapSphere(Shape*, NxSphere*)
{
    return false;
}

// as sceneReportPrunedShapes (disabled shapes always skipped), each shape also tested against the box
extern "C" u32 sceneReportShapesInBounds(Scene* self, const NxBounds3* bounds, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask)
{
    while (nbObjects) {
        u32 n = nbObjects > nbShapes ? nbShapes : nbObjects;
        Shape** out = shapes;
        nbObjects -= n;
        while (n--) {
            Shape* shape = (Shape*)(*objects++)->mUserData;
            if (shape->mActorPublicFlags & 1) {
                continue;
            }
            if (groupsMask && !groupsFilter(self, shape, groupsMask)) {
                continue;
            }
            if (shape->checkOverlapAABB((NxBounds3*)bounds)) {
                *out++ = (Shape*)shape->getNxShape();
            }
        }
        u32 count = out - shapes;
        if (!callback) {
            return count;
        }
        if (!((UserShapesReport*)callback)->onEvent(count, shapes)) {
            return count;
        }
    }
    return 0xFFFFFFFF;
}

extern "C" bool shapeCheckOverlapAABB(Shape*, NxBounds3*)
{
    return false;
}

// as sceneReportPrunedShapes (disabled shapes always skipped), each shape also tested against the oriented box
extern "C" u32 sceneReportShapesInBox(Scene* self, const NxBox* box, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask)
{
    while (nbObjects) {
        u32 n = nbObjects > nbShapes ? nbShapes : nbObjects;
        Shape** out = shapes;
        nbObjects -= n;
        while (n--) {
            Shape* shape = (Shape*)(*objects++)->mUserData;
            if (shape->mActorPublicFlags & 1) {
                continue;
            }
            if (groupsMask && !groupsFilter(self, shape, groupsMask)) {
                continue;
            }
            if (shape->checkOverlapOBB((NxBox*)box)) {
                *out++ = (Shape*)shape->getNxShape();
            }
        }
        u32 count = out - shapes;
        if (!callback) {
            return count;
        }
        if (!((UserShapesReport*)callback)->onEvent(count, shapes)) {
            return count;
        }
    }
    return 0xFFFFFFFF;
}

extern "C" bool shapeCheckOverlapOBB(Shape*, NxBox*)
{
    return false;
}

// as sceneReportPrunedShapes (disabled shapes always skipped), each shape also tested against the capsule
extern "C" u32 sceneReportShapesInCapsule(Scene* self, const NxCapsule* capsule, u32 nbObjects, Opcode::Prunable** objects, u32 nbShapes,
                           Shape** shapes, void* callback, NxGroupsMask* groupsMask)
{
    while (nbObjects) {
        u32 n = nbObjects > nbShapes ? nbShapes : nbObjects;
        Shape** out = shapes;
        nbObjects -= n;
        while (n--) {
            Shape* shape = (Shape*)(*objects++)->mUserData;
            if (shape->mActorPublicFlags & 1) {
                continue;
            }
            if (groupsMask && !groupsFilter(self, shape, groupsMask)) {
                continue;
            }
            if (shape->checkOverlapCapsule((NxCapsule*)capsule)) {
                *out++ = (Shape*)shape->getNxShape();
            }
        }
        u32 count = out - shapes;
        if (!callback) {
            return count;
        }
        if (!((UserShapesReport*)callback)->onEvent(count, shapes)) {
            return count;
        }
    }
    return 0xFFFFFFFF;
}

// ---- the shape base's capsule test, the scene statistics ----

// the shape base's capsule test: no overlap
extern "C" bool shapeCheckOverlapCapsule(Shape*, NxCapsule*)
{
    return false;
}

// the static triangle meshes' triangles in the bounds (ICE's OBB of the bounds
// against each mesh whose pruning box meets them), in world space onto the array; its size
extern "C" int sceneOverlapAABBTriangles(Scene* self, const NxBounds3* bounds, NxArray<WorldTriangle>* triangles)
{
    sPxTriangleMeshData* mesh;
    u32 nb = getNbStaticSubShapes__10BroadPhaseCFv(&self->mBroadPhase);
    if (nb == 0) {
        return 0;
    }
    Opcode::HybridOBBCollider* collider =
        (Opcode::HybridOBBCollider*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mObbCollider;
    Opcode::OBBCache* cache = (Opcode::OBBCache*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mObbCacheTouchedPrimitives;
    collider->SetFirstContact(false);
    collider->SetTemporalCoherence(false);
    collider->SetPrimitiveTests(true);
    NxVec3 center;
    NxVec3 extents;
    boundsCenter(bounds, center);
    boundsExtents(bounds, extents);
    IceMaths::OBB obb;
    obb.mExtents = *(IceMaths::Point*)&extents;
    obb.mCenter = *(IceMaths::Point*)&center;
    obb.mRot.Identity();
    for (u32 i = 0; i < nb; i++) {
        Shape* sub = getStaticSubShape__10BroadPhaseCFUi(&self->mBroadPhase, i);
        Shape* shape = sub->mType == 6 ? sub : 0;
        if (!shape) {
            continue;
        }
        if (!boxIntersects(((Opcode::Prunable*)sub->mPrunable)->mPruner->GetWorldAABB(*(Opcode::Prunable*)sub->mPrunable), bounds)) {
            continue;
        }
        mesh = meshOf(shape);
        IceMaths::Matrix4x4 world;
        columnMajor44(shape->mAbsPose, &world.m[0][0]);
        if (!collider->Collide(*cache, obb, *mesh->model, 0, &world)) {
            continue;
        }
        if (!(collider->mFlags & 4)) {
            continue;
        }
        const udword* touched = collider->GetTouchedPrimitives();
        udword nbTouched = collider->GetNbTouchedPrimitives();
        while (nbTouched--) {
            const NxMat34& pose = shape->mAbsPose;
            WorldTriangle triangle;
            computeWorldTriangle(mesh, triangle, *touched++, pose);
            triangles->pushBack(triangle);
        }
    }
    return triangles->size();
}

// overlapSphereShapes: the shapes whose pruning boxes meet the sphere (each shape itself tested when
// accurate), at most nbShapes of them (64 without a count) into shapes (on the stack without one); the count, all of them
// when the callback took them
extern "C" u32 sceneOverlapSphereShapes(Scene* self, const NxSphere* sphere, u32 shapesType, u32 nbShapes, Shape** shapes,
                           void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::Sphere*)sphere,
                               prunerMaskOf(shapesType), false, activeGroups);
    if (!nbShapes) {
        nbShapes = 64;
    }
    if (!shapes) {
        shapes = (Shape**)__alloca(nbShapes * sizeof(Shape*));
    }
    udword nbObjects = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    u32 nb;
    if (accurate) {
        nb = sceneReportShapesInSphere(self, sphere, nbObjects, entries, nbShapes, shapes, callback, groupsMask);
    } else {
        nb = sceneReportPrunedShapes(self, nbObjects, entries, nbShapes, shapes, callback, groupsMask, 0);
    }
    if (nb == 0xFFFFFFFF) {
        nb = objects.mCurNbEntries;
    }
    unlock__7NxMutexFv(lock);
    return nb;
}

// overlapAABBShapes: as with a box (NxBounds3 as ICE's AABB)
extern "C" u32 sceneOverlapAABBShapes(Scene* self, const NxBounds3* bounds, u32 shapesType, u32 nbShapes, Shape** shapes,
                           void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::AABB*)bounds,
                               prunerMaskOf(shapesType), false, activeGroups);
    if (!nbShapes) {
        nbShapes = 64;
    }
    if (!shapes) {
        shapes = (Shape**)__alloca(nbShapes * sizeof(Shape*));
    }
    udword nbObjects = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    u32 nb;
    if (accurate) {
        nb = sceneReportShapesInBounds(self, bounds, nbObjects, entries, nbShapes, shapes, callback, groupsMask);
    } else {
        nb = sceneReportPrunedShapes(self, nbObjects, entries, nbShapes, shapes, callback, groupsMask, 0);
    }
    if (nb == 0xFFFFFFFF) {
        nb = objects.mCurNbEntries;
    }
    unlock__7NxMutexFv(lock);
    return nb;
}

// overlapOBBShapes: as with a box (ICE's OBB)
extern "C" u32 sceneOverlapOBBShapes(Scene* self, const NxBox* box, u32 shapesType, u32 nbShapes, Shape** shapes,
                           void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    IceMaths::OBB obb;
    iceFromBox(obb, box);
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, obb,
                               prunerMaskOf(shapesType), false, activeGroups);
    if (!nbShapes) {
        nbShapes = 64;
    }
    if (!shapes) {
        shapes = (Shape**)__alloca(nbShapes * sizeof(Shape*));
    }
    udword nbObjects = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    u32 nb;
    if (accurate) {
        nb = sceneReportShapesInBox(self, box, nbObjects, entries, nbShapes, shapes, callback, groupsMask);
    } else {
        nb = sceneReportPrunedShapes(self, nbObjects, entries, nbShapes, shapes, callback, groupsMask, 0);
    }
    if (nb == 0xFFFFFFFF) {
        nb = objects.mCurNbEntries;
    }
    unlock__7NxMutexFv(lock);
    return nb;
}

// overlapCapsuleShapes: as with a capsule (ICE's LSS)
extern "C" u32 sceneOverlapCapsuleShapes(Scene* self, const NxCapsule* capsule, u32 shapesType, u32 nbShapes, Shape** shapes,
                           void* callback, u32 activeGroups, NxGroupsMask* groupsMask, bool accurate)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::LSS*)capsule,
                               prunerMaskOf(shapesType), false, activeGroups);
    if (!nbShapes) {
        nbShapes = 64;
    }
    if (!shapes) {
        shapes = (Shape**)__alloca(nbShapes * sizeof(Shape*));
    }
    udword nbObjects = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    u32 nb;
    if (accurate) {
        nb = sceneReportShapesInCapsule(self, capsule, nbObjects, entries, nbShapes, shapes, callback, groupsMask);
    } else {
        nb = sceneReportPrunedShapes(self, nbObjects, entries, nbShapes, shapes, callback, groupsMask, 0);
    }
    if (nb == 0xFFFFFFFF) {
        nb = objects.mCurNbEntries;
    }
    unlock__7NxMutexFv(lock);
    return nb;
}

// cullShapes: the shapes whose pruning boxes the planes do not cut away (flagged ones included),
// as without the accurate test
extern "C" u32 sceneCullShapes(Scene* self, u32 nbPlanes, const IceMaths::Plane* planes, u32 shapesType, u32 nbShapes,
                           Shape** shapes, void* callback, u32 activeGroups, NxGroupsMask* groupsMask)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[1];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Cull(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::CulledObjects&)objects, planes, nbPlanes, 1, false,
                            prunerMaskOf(shapesType), activeGroups);
    if (!nbShapes) {
        nbShapes = 64;
    }
    if (!shapes) {
        shapes = (Shape**)__alloca(nbShapes * sizeof(Shape*));
    }
    u32 nb = sceneReportPrunedShapes(self, objects.mCurNbEntries, (Opcode::Prunable**)objects.mEntries, nbShapes, shapes, callback,
                         groupsMask, 1);
    if (nb == 0xFFFFFFFF) {
        nb = objects.mCurNbEntries;
    }
    unlock__7NxMutexFv(lock);
    return nb;
}

// checkOverlapSphere: whether a shape of the type meets the sphere: the first pruned one not disabled
// that passes the groups mask filter (when a mask is given) and its own test
extern "C" bool sceneCheckOverlapSphere(Scene* self, const NxSphere* sphere, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::Sphere*)sphere,
                               prunerMaskOf(shapesType), false, activeGroups);
    udword nb = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    while (nb--) {
        Shape* shape = (Shape*)(*entries++)->mUserData;
        if (shape->mActorPublicFlags & 1) {
            continue;
        }
        if (groupsMask) {
            NxGroupsMask result;
            NxGroupsMask b;
            NxGroupsMask a;
            gTable[self->mFilterOp0](a, *groupsMask, self->mFilterConstant0);
            gTable[self->mFilterOp1](b, shape->mGroupsMask, self->mFilterConstant1);
            gTable[self->mFilterOp2](result, a, b);
            bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
            if (nonZero != self->mFilterBool) {
                continue;
            }
        }
        if (shape->checkOverlapSphere((NxSphere*)sphere)) {
            unlock__7NxMutexFv(lock);
            return true;
        }
    }
    unlock__7NxMutexFv(lock);
    return false;
}

// checkOverlapAABB: whether a shape of the type meets the box: the first pruned one not disabled
// that passes the groups mask filter (when a mask is given) and its own test
extern "C" bool sceneCheckOverlapAABB(Scene* self, const NxBounds3* bounds, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::AABB*)bounds,
                               prunerMaskOf(shapesType), false, activeGroups);
    udword nb = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    while (nb--) {
        Shape* shape = (Shape*)(*entries++)->mUserData;
        if (shape->mActorPublicFlags & 1) {
            continue;
        }
        if (groupsMask) {
            NxGroupsMask result;
            NxGroupsMask b;
            NxGroupsMask a;
            gTable[self->mFilterOp0](a, *groupsMask, self->mFilterConstant0);
            gTable[self->mFilterOp1](b, shape->mGroupsMask, self->mFilterConstant1);
            gTable[self->mFilterOp2](result, a, b);
            bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
            if (nonZero != self->mFilterBool) {
                continue;
            }
        }
        if (shape->checkOverlapAABB((NxBounds3*)bounds)) {
            unlock__7NxMutexFv(lock);
            return true;
        }
    }
    unlock__7NxMutexFv(lock);
    return false;
}

// checkOverlapOBB: whether a shape of the type meets the box: the first pruned one not disabled
// that passes the groups mask filter (when a mask is given) and its own test
extern "C" bool sceneCheckOverlapOBB(Scene* self, const NxBox* box, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    IceMaths::OBB obb;
    iceFromBox(obb, box);
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, obb,
                               prunerMaskOf(shapesType), false, activeGroups);
    udword nb = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    while (nb--) {
        Shape* shape = (Shape*)(*entries++)->mUserData;
        if (shape->mActorPublicFlags & 1) {
            continue;
        }
        if (groupsMask) {
            NxGroupsMask result;
            NxGroupsMask b;
            NxGroupsMask a;
            gTable[self->mFilterOp0](a, *groupsMask, self->mFilterConstant0);
            gTable[self->mFilterOp1](b, shape->mGroupsMask, self->mFilterConstant1);
            gTable[self->mFilterOp2](result, a, b);
            bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
            if (nonZero != self->mFilterBool) {
                continue;
            }
        }
        if (shape->checkOverlapOBB((NxBox*)box)) {
            unlock__7NxMutexFv(lock);
            return true;
        }
    }
    unlock__7NxMutexFv(lock);
    return false;
}

// checkOverlapCapsule: whether a shape of the type meets the capsule: the first pruned one not disabled
// that passes the groups mask filter (when a mask is given) and its own test
extern "C" bool sceneCheckOverlapCapsule(Scene* self, const NxCapsule* capsule, u32 shapesType, u32 activeGroups, NxGroupsMask* groupsMask)
{
    NxMutex* lock = &self->mLock.mMutex;
    lock__7NxMutexFv(lock);
    IceCore::ContainerSizeT& objects = *(IceCore::ContainerSizeT*)&nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore)->mQueryObjects[0];
    objects.Reset();
    NPhaseContext* context = nphaseContext((NPhaseCoreSingle*)self->mNPhaseCore);
    sceneEngine(self)->Overlap(*(sPxPruningTemps*)&context->mQueryScratch, (Opcode::PrunedObjects&)objects, *(const IceMaths::LSS*)capsule,
                               prunerMaskOf(shapesType), false, activeGroups);
    udword nb = objects.mCurNbEntries;
    Opcode::Prunable** entries = (Opcode::Prunable**)objects.mEntries;
    while (nb--) {
        Shape* shape = (Shape*)(*entries++)->mUserData;
        if (shape->mActorPublicFlags & 1) {
            continue;
        }
        if (groupsMask) {
            NxGroupsMask result;
            NxGroupsMask b;
            NxGroupsMask a;
            gTable[self->mFilterOp0](a, *groupsMask, self->mFilterConstant0);
            gTable[self->mFilterOp1](b, shape->mGroupsMask, self->mFilterConstant1);
            gTable[self->mFilterOp2](result, a, b);
            bool nonZero = result.bits0 || result.bits1 || result.bits2 || result.bits3;
            if (nonZero != self->mFilterBool) {
                continue;
            }
        }
        if (shape->checkOverlapCapsule((NxCapsule*)capsule)) {
            unlock__7NxMutexFv(lock);
            return true;
        }
    }
    unlock__7NxMutexFv(lock);
    return false;
}
