// NearPhasePairCache.cpp: a shape pair's contact cache: its contacts, the friction patches and their axis constraints.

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

// the iterator with the stream's first word kept, for the force words' dword offsets
class ForceStreamIterator : public NxContactStreamIterator {
public:
    ForceStreamIterator(const udword* s) : NxContactStreamIterator(s) { start = s; }
    const udword* start;
};

// A solver body as the rows see it: the record reads its inverse inertia.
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
  NxVec3 mAngular0Response;               // body 0's inverse inertia times the angular part
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // body 1's inverse inertia times the angular part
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

// What allocates the container's rows.
class AxisConstraintRowAllocator {
public:
    virtual void releaseSolver() = 0;
    virtual void generalSolver() = 0;
    virtual sAxisConstraintRow* allocate(u32 capacity) = 0;
    virtual void release(sAxisConstraintRow* rows) = 0;
};

// The row container (jointAddRow grows it).
struct sAxisConstraintRowPool {
    inline u32 addRowChained();  // createAxisConstraint is its out of line form
    sAxisConstraintRow* getRow(u32 index);

  sJointSolverBody* mpDefaultBody;   // a new row's two bodies
  AxisConstraintRowAllocator* allocator;
  sAxisConstraintRow* rows;
  u32 capacity;
  u32 count;
};

// The rows of the axis constraints a group's pairs and joints produce
// (NPhaseCoreSingle::processGroupToAxisConstraints passes it on).
class AxisConstraintPool {
public:
  u8 pad_00[0x14];
  sAxisConstraintRowPool mRows;
};

inline void Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// r = m v (r may be v)

// r = transpose(m) v (r may be v)
static inline void rotateTranspose(NxVec3& r, const NxMat33& m, const NxVec3& v)
{
    f32 z, y, x;
    x = m.m[0][0] * v.x + m.m[1][0] * v.y + m.m[2][0] * v.z;
    y = m.m[0][1] * v.x + m.m[1][1] * v.y + m.m[2][1] * v.z;
    z = m.m[0][2] * v.x + m.m[1][2] * v.y + m.m[2][2] * v.z;
    r.x = x;
    r.y = y;
    r.z = z;
}

static inline void sub(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void add(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    assign(r, a.x + b.x, a.y + b.y, a.z + b.z);
}

// r = v * s (the SDK's NxVec3 operator*, inline)
static inline void scaled(NxVec3& r, const NxVec3& v, f32 s)
{
    assign(r, v.x * s, v.y * s, v.z * s);
}

// a + b
static inline NxVec3 sumOfZyxDeclXyz(const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z + b.z;
    y = a.y + b.y;
    x = a.x + b.x;
    return NxVec3(x, y, z);
}

// The description of the scene's material of an index; an index out of range takes the default material 0.
static inline const NxMaterialDesc& materialDesc(Scene& scene, u16 index, u32 count)
{
    if (index >= count) {
        index = 0;
    }
    return scene.mMaterials.mBegin[index]->mDesc;
}

// NearPhasePairCache's allocation

inline void NearPhasePairCache::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// ICE's bits of a float
#define IR(x) ((udword&)(x))

static inline bool bitsDiffer(NxVec3& a, const NxVec3& b)
{
    return IR(a.x) != IR(b.x) || IR(a.y) != IR(b.y) || IR(a.z) != IR(b.z);
}

// a point record (as ContactStream::addPoint without the feature indices)
static inline void addPointRecord(ContactStream& contacts, const NxVec3& point, f32 separation, u16 material0,
                                  u16 material1)
{
    f32 sep = separation;
    contacts.mNumPoints++;
    contacts.mStream.Add((const udword*)&point, 3);
    udword bits = IR(sep);
    bits &= 0x7FFFFFFF;
    contacts.mStream.Add(bits);
    contacts.mStream.mEntries[contacts.mPointCountIndex]++;
    if (contacts.mPairFlags & 1) {
        contacts.mStream.Add((udword)(material1 << 16 | material0));
    }
    if (contacts.mPairFlags & 0x80) {
        contacts.mStream.Add(0.0f);
    }
}

// a point record: the point, the separation with its sign bit for 32-bit feature indices, then by the pair flags
// the materials, a force slot and the feature indices.
inline void ContactStream::addPoint(const NxVec3& point, f32 separation, u16 material0, u16 material1, u32 feature0,
                                    u32 feature1)
{
    f32 sep = separation;
    udword wideFeatures;
    if (feature0 > 0xFFFF || feature1 > 0xFFFF) {
        wideFeatures = 0x80000000;
    } else {
        wideFeatures = 0;
    }
    mNumPoints++;
    mStream.Add((const udword*)&point, 3);
    udword bits = IR(sep);
    bits &= 0x7FFFFFFF;
    bits |= wideFeatures;
    mStream.Add(bits);
    mStream.mEntries[mPointCountIndex]++;
    if (mPairFlags & 1) {
        mStream.Add((udword)(material1 << 16 | material0));
    }
    if (mPairFlags & 0x80) {
        mStream.Add(0.0f);
    }
    if (mPairFlags & 4) {
        if (wideFeatures) {
            mStream.Add((udword)feature0);
            mStream.Add((udword)feature1);
        } else {
            mStream.Add((udword)(feature1 << 16 | feature0));
        }
    }
}

// r = a - b, through assign
static inline const NxVec3& difference(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    assign(r, a.x - b.x, a.y - b.y, a.z - b.z);
    return r;
}

// The rest of the narrow phase's contact code (patch creation, fitting the points and friction, the other
// contact kinds, the patches' rows).
extern "C" FrictionPatch* findFrictionPatchForGUID__18NearPhasePairCacheFPC5ShapePC5ShapeRC6NxVec3Ui(NearPhasePairCache* cache, Shape* shape0, Shape* shape1,
                                      const NxVec3* normal, u32 materials);
extern "C" void finalizePatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3Ui(NearPhasePairCache* cache, FrictionPatch* patch, const NxVec3** points, u32 count);
extern "C" void anisoBreakPatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3UiRC6NxVec3(NearPhasePairCache* cache, FrictionPatch* patch, const NxVec3** points, u32 count,
                            NxVec3* tangent);
extern "C" void processProgrammableNormal__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(NearPhasePairCache* cache, sAxisConstraintRowPool* rows, Scene& scene, FrictionPatch* patch,
                            const NxVec3* point, const NxVec3* normal, f32 separation, f32 frictionScale, f32 invDt,
                            u32 forceIndex);
extern "C" void processCarWheelContact__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(NearPhasePairCache* cache, AxisConstraintPool* pool, Scene& scene, FrictionPatch* patch,
                            const NxVec3* point, const NxVec3* normal, f32 separation, f32 frictionScale, f32 invDt,
                            u32 forceIndex);
extern "C" void processFrictionToAxisConstraints__18NearPhasePairCacheFR18AxisConstraintPoolR5Sceneff(NearPhasePairCache* cache, sAxisConstraintRowPool* rows, Scene& scene, f32 frictionScale,
                            f32 invDt);
extern "C" void setDynamicFriction__14AxisConstraintFf(AxisConstraint* row, f32 value);

// A row added, the products as nxMatTimes results
inline u32 sAxisConstraintRowPool::addRowChained()
{
    if (count >= capacity) {
        capacity = capacity ? capacity * 2 : 4;
        sAxisConstraintRow* grown = allocator->allocate(capacity);
        if (count) {
            memcpy(grown, rows, count * sizeof(sAxisConstraintRow));
        }
        if (rows) {
            allocator->release(rows);
        }
        rows = grown;
    }
    sAxisConstraintRow* row = &rows[count];
    row->mBody1 = row->mBody0 = mpDefaultBody;
    row->mAngular0Response = nxMatTimes(row->mBody0->mInvInertia, row->mAngular0);
    row->mAngular1Response = nxMatTimes(row->mBody1->mInvInertia, row->mAngular1);
    count++;
    return count - 1;
}

// A contact row along normal at the lever arms arm0 / arm1, pushing apart at bias.
static inline void setContactRow(sAxisConstraintRow* row, const NxVec3& normal, const NxVec3& arm0, const NxVec3& arm1,
                                 f32 bias, Constraint* owner)
{
    row->mLinear = normal;
    nxCrossInto(row->mAngular0, arm0, normal);
    nxCrossInto(row->mAngular1, arm1, normal);
    row->mAngular0Response = nxMatTimes(row->mBody0->mInvInertia, row->mAngular0);
    row->mAngular1Response = nxMatTimes(row->mBody1->mInvInertia, row->mAngular1);
    row->mType = 0;
    row->mUnilateral = row->mType == 0 || row->mType == 2;
    row->mAngularOnly = row->mType == 2 || row->mType == 3 || row->mType == 5;
    row->mDisabled = 0;
    row->mFrictionSaturated = 0;
    row->mBreakExempt = 0;
    row->mContactForceDwordOffset = 0;
    row->mError = bias;
    row->mTargetVelocity = 0.0f;
    row->mAccumulatedImpulse = 0.0f;
    row->mAccumulatedForce = 0.0f;
    row->mMaxForce = 3.402823466e+38f;
    row->mpOwner = owner;
    f32 unitResponse;
    reinterpret_cast<AxisConstraint*>(row)->computeUnitResponse(&unitResponse, &row->mErrorGain);
    row->mInvResponse = row->mErrorGain;
    u32 type = row->mType;
    if (type == 0 || type == 2) {
        row->mErrorGain *= gPhysicsParameterValues[0];
    } else if (type == 1 || type == 3) {
        row->mErrorGain *= 0.7f;
    }
}

// The finished patch's points (fresh: its first, or kept: two of them) and its friction (mode 3: points only).
static inline void finishPatch(NearPhasePairCache* cache, FrictionPatch* patch, const NxVec3** points, u32 count,
                               bool fresh, bool keepPoints, u8 frictionMode, Scene& scene, f32 frictionScale)
{
    if (fresh || (keepPoints && count == 2)) {
        finalizePatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3Ui(cache, patch, points, count);
    }
    if (frictionMode) {
        if (frictionMode != 3) {
            MaterialCombiner::CombinedMaterial combined;
            NxVec3 tangents[2];
            MaterialCombiner::combineFriction(scene, patch->mpShapes, patch->mMaterials, patch->mNormalImpulse * frictionScale,
                                              patch->mNormal, combined, tangents[0], tangents[1]);
            anisoBreakPatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3UiRC6NxVec3(cache, patch, points, count, &tangents[frictionMode - 1]);
        } else {
            finalizePatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3Ui(cache, patch, points, count);
        }
    }
}

static inline f32 distanceSquared(const NxVec3& a, const NxVec3& b)
{
    f32 dx = a.x - b.x;
    f32 dy = a.y - b.y;
    f32 dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// the skin width as an inline getter (getSkinWidth__5ShapeCFv is its out-of-line form)
static inline f32 skinWidthOf(const Shape* shape)
{
    return shape->mSkinWidth;
}

extern "C" inline u32 createAxisConstraint__18AxisConstraintPoolFv(sAxisConstraintRowPool* rows);

// A float's bits as a dword
static inline udword floatBits(f32 x)
{
    return IR(x);
}

inline void* AxisConstraint::operator new[](unsigned long size)
{
    return gPxAllocator->malloc(size, 4);
}

inline void AxisConstraint::operator delete[](void* block)
{
    gPxAllocator->free(block);
}
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product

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
extern "C" void growBuffers__13NPhaseContextFUi(void* object, u32 capacity);      // grows the thread context's buffers

// The thread context's members' constructors
extern "C" void __ct__Q27IceCore9ContainerFv(void* self);
extern "C" void __ct__Q27IceCore14ContainerSizeTFv(void* self);
extern "C" void __ct__Q26Opcode20HybridPlanesColliderFv(void* self);
extern "C" void __ct__Q26Opcode20HybridSphereColliderFv(void* self);
extern "C" void __ct__Q26Opcode17HybridLSSColliderFv(void* self);
extern "C" void __ct__Q26Opcode16AABBTreeColliderFv(void* self);
extern "C" void __ct__Q26Opcode17HybridOBBColliderFv(void* self);
extern "C" void __ct__Q26Opcode18HybridAABBColliderFv(void* self);
extern "C" void __ct__Q26Opcode17HybridRayColliderFv(void* self);
extern "C" const void* __vt__13NPhaseContext[]; // NPhaseContext's table

// OPCODE's volume caches as the thread context holds them (the touched list, the model, the fat volume, the fat
// coefficient); the constructors are their inline ones
struct sNPhaseSphereCache {
  u32 touched;
  u32 model;
  f32 center[3];
  f32 fatRadius2;
  f32 fatCoeff;
};

struct sNPhaseAABBCache {
  u32 touched;
  u32 model;
  f32 center[3];
  f32 extents[3];
  f32 fatCoeff;
};

struct sNPhaseOBBCache {
  u32 touched;
  u32 model;
  f32 center[3];
  f32 extents[3];
  f32 rot[3][3];
  f32 fatCoeff;
};

struct sNPhaseLSSCache {
  u32 touched;
  u32 model;
  f32 p0[3];
  f32 p1[3];
  f32 radius;
  f32 fatCoeff;
};

// The second set of caches (on their own container) and two lists
struct sNPhaseQueries {
  IceCore::Container touched;
  sNPhaseSphereCache sphere;
  sNPhaseAABBCache aabb;
  sNPhaseOBBCache obb;
  sNPhaseLSSCache lss;
  u8 lists[2][0x10];
};

static inline void zeroPoint(f32* p)
{
    p[0] = p[1] = p[2] = 0.0f;
}

static inline void copyPoint(f32* to, const NxVec3& from)
{
    to[0] = from.x;
    to[1] = from.y;
    to[2] = from.z;
}

static inline void initSphereCache(sNPhaseSphereCache* cache)
{
    cache->touched = 0;
    cache->model = 0;
    cache->center[0] = 0.0f;
    cache->center[1] = 0.0f;
    cache->center[2] = 0.0f;
    cache->fatRadius2 = 0.0f;
    cache->fatCoeff = 1.1f;
}

static inline void initAABBCache(sNPhaseAABBCache* cache)
{
    cache->touched = 0;
    cache->model = 0;
    cache->fatCoeff = 1.1f;
    zeroPoint(cache->center);
    zeroPoint(cache->extents);
}

static inline void initOBBCache(sNPhaseOBBCache* cache)
{
    cache->touched = 0;
    cache->model = 0;
    cache->fatCoeff = 1.1f;
    zeroPoint(cache->center);
    zeroPoint(cache->extents);
    memset(&cache->rot, 0, sizeof(cache->rot));
    cache->rot[0][0] = cache->rot[1][1] = cache->rot[2][2] = 1.0f;
}

static inline void initLSSCache(sNPhaseLSSCache* cache)
{
    cache->touched = 0;
    cache->model = 0;
    copyPoint(cache->p0, NxVec3(0.0f, 0.0f, 0.0f));
    copyPoint(cache->p1, NxVec3(0.0f, 0.0f, 0.0f));
    cache->radius = 0.0f;
    cache->fatCoeff = 1.1f;
}

struct sNPhaseContainerPair {
    IceCore::Container first;
    IceCore::Container second;
};

static inline void initContainerPair(sNPhaseContainerPair* pair)
{
    __ct__Q27IceCore9ContainerFv(&pair->first);
    __ct__Q27IceCore9ContainerFv(&pair->second);
}

static inline void initQueries(sNPhaseQueries* queries)
{
    __ct__Q27IceCore9ContainerFv(&queries->touched);
    initSphereCache(&queries->sphere);
    initAABBCache(&queries->aabb);
    initOBBCache(&queries->obb);
    initLSSCache(&queries->lss);
    __ct__Q27IceCore14ContainerSizeTFv(queries->lists[0]);
    __ct__Q27IceCore14ContainerSizeTFv(queries->lists[1]);
}

// The members' destructors
extern "C" void __dt__Q27IceCore9ContainerFv(void* self, int flag);
extern "C" void __dt__Q27IceCore14ContainerSizeTFv(void* self, int flag);
extern "C" void __dt__Q26Opcode20HybridPlanesColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode20HybridSphereColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode17HybridLSSColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode16AABBTreeColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode17HybridOBBColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode18HybridAABBColliderFv(void* self, int flag);
extern "C" void __dt__Q26Opcode17HybridRayColliderFv(void* self, int flag);

// The pair array as NxArray's destructor leaves it (its elements' empty loop, the block freed, the words
// cleared)
struct sNPhaseContextPair {
    u32 mpTriggerShape;
    u32 mpOtherShape;
};

static inline void freePairBlock(sNPhaseContextPair* block)
{
    if (block) {
        gPxAllocator->free(block);
    }
}

static inline void releasePairArray(NxArray<sNPhaseContextPair>* array)
{
    if (array) {
        for (sNPhaseContextPair* it = array->mBegin; it != array->mEnd; it++) {
        }
        if (array->mBegin) {
            freePairBlock(array->mBegin);
        }
        array->mBegin = 0;
        array->mEnd = 0;
        array->mCapacityEnd = 0;
    }
}

static inline void destroyPairArray(NxArray<sNPhaseContextPair>* array)
{
    if (array) {
        releasePairArray(array);
    }
}

static inline void destroyContainerPair(sNPhaseContainerPair* pair)
{
    if (pair) {
        __dt__Q27IceCore9ContainerFv(&pair->second, -1);
        IceCore::Container* first = &pair->first;
        if (first) {
            __dt__Q27IceCore9ContainerFv(first, 0);
        }
    }
}

extern "C" void computeSumForces__18NearPhasePairCacheFR6NxVec3R6NxVec3(NearPhasePairCache* cache, NxVec3* normalForce, NxVec3* frictionForce);
extern "C" NPhaseContext* __ct__13NPhaseContextFP5Scene(NPhaseContext* self, u32 owner); // NPhaseContext's constructor

template <class T, class A>
static inline void pushBackPost(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        reserve(array, (sizeOf(array) + 1) * 2);
    }
    array.mEnd++;
    array.mEnd[-1] = value;
}

// The SDK's soft row: the row along axis with the lever arms, its type's flags,
// the bias and limit, the owner, then the spring's two terms through computeSpringDamper
static inline AxisConstraint* softRow(AxisConstraint* self, int type, sJointSolverBody* body0, sJointSolverBody* body1,
                                      const NxVec3* arm0, const NxVec3* arm1, const NxVec3* axis, void* owner, f32 value,
                                      f32 limit, f32 spring, f32 damping)
{
    if (body0) {
        self->mBody0 = (SolverBodyData*)body0;
    }
    if (body1) {
        self->mBody1 = (SolverBodyData*)body1;
    }
    self->mLinear.x = axis->x;
    self->mLinear.y = axis->y;
    self->mLinear.z = axis->z;
    nxCrossInto(self->mAngular0, *arm0, *axis);
    nxCrossInto(self->mAngular1, *arm1, *axis);
    self->mAngular0Response = nxMatTimes(self->mBody0->mInvInertia, self->mAngular0);
    self->mAngular1Response = nxMatTimes(self->mBody1->mInvInertia, self->mAngular1);
    self->mSolverType = type;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    u32 t = self->mSolverType;
    self->mAngularOnly = t == 2 || t == 3 || t == 5;
    self->mDisabled = 0;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mError = value;
    self->mTargetVelocity = 0.0f;
    self->mAccumulatedImpulse = 0.0f;
    self->mAccumulatedForce = 0.0f;
    self->mMaxForce = limit;
    self->mpOwner = owner;
    self->computeSpringDamper(spring, damping);
    return self;
}

// AxisConstraint::setContactForceDwordOffset's body
static inline void setForceOffset(AxisConstraint* row, u32 offset)
{
    if (offset < 0x400) {
        row->mContactForceDwordOffset = offset;
    }
}
extern "C" void notifyMaxForceExceeded__8SolvableFR14AxisConstraintf();
extern "C" void solve__8SolvableFf();
extern "C" void zeroBias__8SolvableFv();

NearPhasePairCache::NearPhasePairCache(Shape* shape0, Shape* shape1)
    : mBoxBoxSatCode(0xFF)
{
    mNumPatches = 0;
    mShape0 = shape0;
    mShape1 = shape1;
    if (shape0) {
        mActor[0] = shape0->mBody;
    } else {
        mActor[0] = 0;
    }
    if (mShape1) {
        mActor[1] = mShape1->mBody;
    } else {
        mActor[1] = 0;
    }
    mTimestamp = 0;
    mDroppedNormalImpulse = 0.0f;
    mPatch0.mpPairCache = this;
}

NearPhasePairCache::~NearPhasePairCache()
{
    mContacts.reset();
    for (u32 i = 0; i < mPatches.size(); i++) {
        gPxAllocator->free(mPatches.mBegin[i]);
    }
    mNumPatches = 0;
}

// one contact point; a new shape pair starts a pair record, a new normal a patch. The shapes are taken in the
// pair's actor order (the normal turned round when they are swapped).
void NearPhasePairCache::addContact(Shape* shape0, Shape* shape1, f32 separation, const NxVec3& point,
                                    const NxVec3& normal, u16 material0, u16 material1)
{
    udword flags;
    Shape* first = shape0;
    Shape* second = shape1;
    bool swapped = false;
    if (shape0->mBody != mActor[0]) {
        u16 material = material0;
        material0 = material1;
        material1 = material;
        first = shape1;
        second = shape0;
        swapped = true;
    }
    const NxVec3* n;
    NxVec3 reversed;
    if (swapped) {
        assign(reversed, -normal.x, -normal.y, -normal.z);
        n = &reversed;
    } else {
        n = &normal;
    }
    if (mContacts.mShape0 != first || mContacts.mShape1 != second) {
        udword materials = 0;
        if (material0 != 0xFFFF && material1 != 0xFFFF) {
            materials = 1;
        }
        flags = materials | (first->mShapeFlags & 0x80);
        flags |= second->mShapeFlags & 0x80;
        mContacts.mPairFlags = flags;
        mContacts.mShape0 = first;
        mContacts.mShape1 = second;
        udword shapeRef0 = (udword)first->mNxShape;
        mContacts.mStream.Add(shapeRef0);
        udword shapeRef1 = (udword)second->mNxShape;
        mContacts.mStream.Add(shapeRef1);
        udword patchCountIndex = mContacts.mStream.mCurNbEntries;
        mContacts.mStream.Add(flags << 16);
        mContacts.mPatchCountIndex = patchCountIndex;
        mContacts.mStream.mEntries[mContacts.mPairCountIndex]++;
        IR(mContacts.mLastNormal.x) = 0xFFFFFFFF;
        IR(mContacts.mLastNormal.y) = 0xFFFFFFFF;
        IR(mContacts.mLastNormal.z) = 0xFFFFFFFF;
    }
    if (bitsDiffer(mContacts.mLastNormal, *n)) {
        mContacts.mLastNormal = *n;
        mContacts.mStream.Add((const udword*)n, 3);
        udword pointCountIndex = mContacts.mStream.mCurNbEntries;
        mContacts.mStream.Add((udword)0);
        mContacts.mPointCountIndex = pointCountIndex;
        mContacts.mStream.mEntries[mContacts.mPatchCountIndex]++;
    }
    addPointRecord(mContacts, point, separation, material0, material1);
}

// addContact with the points' feature indices; a feature index above 16 bits sets the separation's sign bit and
// takes a word of its own.
void NearPhasePairCache::addContact(Shape* shape0, Shape* shape1, f32 separation, const NxVec3& point,
                                    const NxVec3& normal, u16 material0, u16 material1, u32 feature0, u32 feature1)
{
    udword flags;
    Shape* first = shape0;
    Shape* second = shape1;
    bool swapped = false;
    if (shape0->mBody != mActor[0]) {
        first = shape1;
        second = shape0;
        u32 feature = feature0;
        feature0 = feature1;
        feature1 = feature;
        u16 material = material0;
        material0 = material1;
        material1 = material;
        swapped = true;
    }
    const NxVec3* n;
    NxVec3 reversed;
    if (swapped) {
        assign(reversed, -normal.x, -normal.y, -normal.z);
        n = &reversed;
    } else {
        n = &normal;
    }
    if (mContacts.mShape0 != first || mContacts.mShape1 != second) {
        udword materials = 0;
        if (material0 != 0xFFFF && material1 != 0xFFFF) {
            materials = 1;
        }
        bool features = (first->mShapeFlags & 0x20) || (second->mShapeFlags & 0x20);
        flags = materials | (features ? 4 : 0);
        flags |= first->mShapeFlags & 0x80;
        flags |= second->mShapeFlags & 0x80;
        mContacts.mPairFlags = flags;
        mContacts.mShape0 = first;
        mContacts.mShape1 = second;
        udword shapeRef0 = (udword)first->mNxShape;
        mContacts.mStream.Add(shapeRef0);
        udword shapeRef1 = (udword)second->mNxShape;
        mContacts.mStream.Add(shapeRef1);
        udword patchCountIndex = mContacts.mStream.mCurNbEntries;
        mContacts.mStream.Add(flags << 16);
        mContacts.mPatchCountIndex = patchCountIndex;
        mContacts.mStream.mEntries[mContacts.mPairCountIndex]++;
        IR(mContacts.mLastNormal.x) = 0xFFFFFFFF;
        IR(mContacts.mLastNormal.y) = 0xFFFFFFFF;
        IR(mContacts.mLastNormal.z) = 0xFFFFFFFF;
    }
    if (bitsDiffer(mContacts.mLastNormal, *n)) {
        mContacts.mLastNormal = *n;
        mContacts.mStream.Add((const udword*)n, 3);
        udword pointCountIndex = mContacts.mStream.mCurNbEntries;
        mContacts.mStream.Add((udword)0);
        mContacts.mPointCountIndex = pointCountIndex;
        mContacts.mStream.mEntries[mContacts.mPatchCountIndex]++;
    }
    mContacts.addPoint(point, separation, material0, material1, feature0, feature1);
}

// a patch of the last step is kept only when this step follows it, its normals in the two bodies still agree
// and each point's two copies are still within twice the skin width along the normal; the others are dropped.
void NearPhasePairCache::refreshPatches(u32 timestamp)
{
    mDroppedNormalImpulse = 0.0f;
    u32 i = 0;
    while (i != mNumPatches) {
        FrictionPatch* patch = i == 0 ? &mPatch0 : mPatches[i - 1];
        NxVec3 normals[2];
        NxVec3 points[2][2];
        NxVec3 d0;
        NxVec3 d1;
        for (int body = 0; body < 2; body++) {
            if (mActor[body]) {
                mActor[body]->mPose.rotation.multiply(patch->mLocalNormal[body], normals[body]);
                const NxMat34& pose = mActor[body]->mPose;
                points[0][body] = sumOfZyxDeclXyz(nxMatTimes(pose.rotation, patch->mPoints[0][body]), pose.translation);
                if (patch->mNumPoints > 1) {
                    points[1][body] = sumOfZyxDeclXyz(nxMatTimes(pose.rotation, patch->mPoints[1][body]), pose.translation);
                }
            } else {
                normals[body] = patch->mLocalNormal[body];
                points[0][body] = patch->mPoints[0][body];
                if (patch->mNumPoints > 1) {
                    points[1][body] = patch->mPoints[1][body];
                }
            }
        }
        f32 tolerance = 2.0f * gPhysicsParameterValues[1];
        if (patch->mTouchState != 2 && mTimestamp + 1 == timestamp && nxDot(normals[0], normals[1]) > 0.996f
            && fabsf(nxDot(difference(d0, points[0][0], points[0][1]), normals[0])) < tolerance
            && (patch->mNumPoints == 1 || fabsf(nxDot(difference(d1, points[1][0], points[1][1]), normals[0])) < tolerance)) {
            patch->mNormal = normals[0];
            i++;
        } else {
            mDroppedNormalImpulse += patch->mNormalImpulse;
            if (i != 0) {
                gPxAllocator->free(patch);
                mPatches.replaceWithLast(i - 1);
            } else if (mNumPatches > 1) {
                mPatch0 = *mPatches.back();
                gPxAllocator->free(mPatches.back());
                mPatches.popBack();
            }
            mNumPatches--;
        }
    }
    mTimestamp = timestamp;
}

FrictionPatch* NearPhasePairCache::getPatch(unsigned int index)
{
    if (index == 0) {
        return &mPatch0;
    }
    return mPatches[index - 1];
}

// the cache's contact stream into axis constraints (NPhaseCoreSingle::processGroupToAxisConstraints calls it
// per pair). Points of one normal and one material form a patch; plain contacts become rows here,
// spring contacts (restitution flag 4) go to processProgrammableNormal. Each patch keeps the two points farthest apart.
void NearPhasePairCache::processContacts(AxisConstraintPool& pool, Scene& scene, f32 frictionScale, f32 invDt)
{
    sJointSolverBody* solver0 = mActor[0] ? (sJointSolverBody*)mActor[0]->mpSolverBody : 0;
    sJointSolverBody* solver1 = mActor[1] ? (sJointSolverBody*)mActor[1]->mpSolverBody : 0;
    sAxisConstraintRowPool& rows = pool.mRows;
    if ((mShape0->mActorPublicFlags & 2) || (mShape1->mActorPublicFlags & 2)) {
        return;
    }
    if ((mShape0->mShapeFlags & 0x1000) || (mShape1->mShapeFlags & 0x1000)) {  // NX_SF_DISABLE_RESPONSE
        return;
    }
    u32 forceIndex;
    sAxisConstraintRow* row;
    const NxVec3* point;
    bool newPatch;
    bool fresh = false;
    bool keepPoints = false;
    u8 frictionMode = 0;
    int count = 0;
    FrictionPatch* patch = 0;
    refreshPatches(scene.mTimeStamp);
    ForceStreamIterator it(mContacts.mStream.mEntries);
    const NxVec3* points[2];
    f32 maxDistance;
    MaterialCombiner::CombinedRestitution* restitution;
    u32 pointMaterial;
    Shape* shape0;
    Shape* shape1;
    while (it.goNextPair()) {
        shape0 = it.getShape(0)->mNvShape;
        shape1 = it.getShape(1)->mNvShape;
        // shape type 4 (after the capsule's 3: NX_SHAPE_WHEEL in the 2.6 SDK's order): its contacts make no rows here
        int wheel;
        if (shape0->mType == 4) {
            wheel = 1;
        } else {
            wheel = shape1->mType == 4 ? 2 : 0;
        }
        u32 materials = shape0->mMaterialIndex | shape1->mMaterialIndex << 16;
        MaterialCombiner::CombinedRestitution pairRestitution;
        MaterialCombiner::combineRestitution(scene, materials, pairRestitution);
        restitution = &pairRestitution;
        const NxVec3* lastNormal = 0;
        while (it.goNextPatch()) {
            if (!lastNormal || nxDot(it.getPatchNormal(), *lastNormal) < 0.996f) {
                newPatch = true;
                pointMaterial = 0xFFFFFFFF;
            }
            lastNormal = &it.getPatchNormal();
            while (it.goNextPoint()) {
                scene.mStats.mCounters[2]++;
                if (it.getExtData() != 0xFFFFFFFF) {
                    materials = it.getExtData();
                    if (materials != pointMaterial) {
                        pointMaterial = materials;
                        MaterialCombiner::CombinedRestitution pointRestitution;
                        MaterialCombiner::combineRestitution(scene, materials, pointRestitution);
                        restitution = &pointRestitution;
                        newPatch = true;
                    }
                } else if (pointMaterial != 0xFFFFFFFF) {
                    restitution = &pairRestitution;
                    pointMaterial = 0xFFFFFFFF;
                    newPatch = true;
                }
                if (newPatch) {
                    finishPatch(this, patch, points, count, fresh, keepPoints, frictionMode, scene, frictionScale);
                    patch = findFrictionPatchForGUID__18NearPhasePairCacheFPC5ShapePC5ShapeRC6NxVec3Ui(this, shape0, shape1, &it.getPatchNormal(), materials);
                    patch->mTouchState = 1;
                    keepPoints = false;
                    fresh = patch->mNumPoints == 0;
                    if (fresh || (patch->mNumPoints < 2 && it.getNumPoints() >= 2)) {
                        keepPoints = true;
                    }
                    frictionMode = patch->mFrictionMode;
                    patch->mFrictionMode = 0;
                    count = 0;
                    newPatch = false;
                }
                forceIndex = it.pointNormalForce ? (const udword*)it.pointNormalForce - it.start : 0;
                if (wheel + restitution->flags == 0) {
                    point = &it.getPoint();
                    NxVec3 arm0;
                    arm0 = *point;
                    NxVec3 arm1;
                    arm1 = *point;
                    if (mActor[0]) {
                        sub(arm0, *point, mActor[0]->mPose.translation);
                    }
                    if (mActor[1]) {
                        sub(arm1, arm1, mActor[1]->mPose.translation);
                    }
                    f32 depth = it.getSeparation() + skinWidthOf(shape0) + skinWidthOf(shape1);
                    f32 bias = depth * invDt;
                    row = &rows.rows[createAxisConstraint__18AxisConstraintPoolFv(&rows)];
                    const NxVec3& normal = it.getPatchNormal();  // read before the solver tests
                    if (solver0) {
                        row->mBody0 = solver0;
                    }
                    if (solver1) {
                        row->mBody1 = solver1;
                    }
                    setContactRow(row, normal, arm0, arm1, bias, patch);
                    if (restitution->restitution > 0.0f) {
                        f32 velocity = reinterpret_cast<AxisConstraint*>(row)->computeRelativeVelocity();
                        if (velocity < gPhysicsParameterValues[4]) {
                            row->mTargetVelocity = restitution->restitution * -velocity;
                            row->mError = 0.0f;
                        }
                    }
                    if (forceIndex != 0 && forceIndex < 0x400) {
                        row->mContactForceDwordOffset = forceIndex;
                    }
                } else if (restitution->flags) {
                    point = &it.getPoint();
                    processProgrammableNormal__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(this, &rows, scene, patch, point, &it.getPatchNormal(), it.getSeparation(), frictionScale,
                                invDt, forceIndex);
                } else {
                    point = &it.getPoint();
                    processCarWheelContact__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(this, &pool, scene, patch, point, &it.getPatchNormal(), it.getSeparation(),
                                frictionScale, invDt, forceIndex);
                }
                if (keepPoints || frictionMode) {
                    switch (count) {
                    case 0:
                        points[0] = point;
                        count++;
                        break;
                    case 1:
                        points[1] = point;
                        count++;
                        maxDistance = distanceSquared(*points[0], *point);
                        break;
                    default:
                        f32 distance = distanceSquared(*point, *points[0]);
                        if (distance > maxDistance) {
                            maxDistance = distance;
                            points[1] = point;
                        } else {
                            distance = distanceSquared(*point, *points[1]);
                            if (distance > maxDistance) {
                                maxDistance = distance;
                                points[0] = point;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
    finishPatch(this, patch, points, count, fresh, keepPoints, frictionMode, scene, frictionScale);
    processFrictionToAxisConstraints__18NearPhasePairCacheFR18AxisConstraintPoolR5Sceneff(this, &rows, scene, frictionScale, invDt);
}

sAxisConstraintRow* sAxisConstraintRowPool::getRow(u32 index)
{
    return &rows[index];
}

// a row added
extern "C" inline u32 createAxisConstraint__18AxisConstraintPoolFv(sAxisConstraintRowPool* rows)
{
    return rows->addRowChained();
}

// the row's contact force offset (10 bits; 0x400 and above ignored)
void AxisConstraint::setContactForceDwordOffset(unsigned int offset)
{
    if (offset < 0x400) {
        mContactForceDwordOffset = offset;
    }
}

// the combined material's (empty) constructor
inline MaterialCombiner::CombinedMaterial::CombinedMaterial()
{
}

// the cache's patch for a contact: the first with the same materials and shapes whose normal (kept in the
// first body's space) is within 0.996 of this one, else a new patch (the embedded one first, then 0x7C-byte blocks of
// allocator type 0x13 appended to the list) with the normal in both bodies' spaces and in world space, no points yet
// and the cache's dropped impulse sum
extern "C" FrictionPatch* findFrictionPatchForGUID__18NearPhasePairCacheFPC5ShapePC5ShapeRC6NxVec3Ui(NearPhasePairCache* cache, Shape* shape0, Shape* shape1,
                                      const NxVec3* normal, u32 materials)
{
    NxVec3 local;
    if (cache->mActor[0]) {
        rotateTranspose(local, cache->mActor[0]->mPose.rotation, *normal);
    } else {
        local = *normal;
    }
    for (u32 i = 0; i < cache->mNumPatches; i++) {
        FrictionPatch* patch = i == 0 ? &cache->mPatch0 : cache->mPatches[i - 1];
        if (patch->mMaterials == materials && patch->mpShapes[0] == shape0 && patch->mpShapes[1] == shape1 &&
            nxDot(patch->mLocalNormal[0], local) >= 0.996f) {
            return patch;
        }
    }
    FrictionPatch* patch;
    if (cache->mNumPatches == 0) {
        patch = &cache->mPatch0;
    } else {
        patch = new (gPxAllocator->malloc(0x7C, 0x13)) FrictionPatch;
        patch->mpPairCache = cache;
        pushBackPost(cache->mPatches, patch);
    }
    cache->mNumPatches++;
    patch->mLocalNormal[0] = local;
    if (cache->mActor[1]) {
        rotateTranspose(patch->mLocalNormal[1], cache->mActor[1]->mPose.rotation, *normal);
    } else {
        patch->mLocalNormal[1] = *normal;
    }
    patch->mNormal = *normal;
    patch->mNumPoints = 0;
    patch->mMaterials = materials;
    patch->mpShapes[0] = shape0;
    patch->mpShapes[1] = shape1;
    patch->mFrictionMode = 0;
    patch->mNormalImpulse = cache->mDroppedNormalImpulse;
    patch->mFrictionImpulse.zero();
    return patch;
}

// a patch's points (count of them) kept in each body's space (as they are without a body); no friction mode yet
extern "C" void finalizePatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3Ui(NearPhasePairCache* cache, FrictionPatch* patch, const NxVec3** points, u32 count)
{
    Body* actor;
    patch->mNumPoints = count;
    for (u32 i = 0; i < patch->mNumPoints; i++) {
        for (u32 j = 0; j < 2; j++) {
            actor = cache->mActor[j];
            if (actor) {
                NxVec3 offset;
                sub(offset, *points[i], actor->mPose.translation);
                rotateTranspose(patch->mPoints[i][j], actor->mPose.rotation, offset);
            } else {
                patch->mPoints[i][j] = *points[i];
            }
        }
    }
    patch->mFrictionMode = 0;
}

// a patch's points refitted along a friction tangent: a point the patch did not have is kept as it is;
// a kept one moves (in world space) to the new point's position along the tangent, its own across it
extern "C" void anisoBreakPatch__18NearPhasePairCacheFR13FrictionPatchPPC6NxVec3UiRC6NxVec3(NearPhasePairCache* cache, FrictionPatch* patch, const NxVec3** points, u32 count,
                            NxVec3* tangent)
{
    for (u32 i = 0; i < count; i++) {
        if (i >= patch->mNumPoints) {
            for (u32 j = 0; j < 2; j++) {
                if (cache->mActor[j]) {
                    Body* actor = cache->mActor[j];
                    actor->mPose.rotation.multiplyByTranspose(nxVecMinus(*points[i], actor->mPose.translation),
                                                                patch->mPoints[i][j]);
                } else {
                    patch->mPoints[i][j] = *points[i];
                }
            }
        } else {
            NxVec3 along = nxVecScaled(*tangent, nxDot(*points[i], *tangent));
            for (u32 j = 0; j < 2; j++) {
                NxVec3 world;
                if (cache->mActor[j]) {
                    Body* actor = cache->mActor[j];
                    world = nxVecPlus(nxMatTimes(actor->mPose.rotation, patch->mPoints[i][j]), actor->mPose.translation);
                } else {
                    world = patch->mPoints[i][j];
                }
                NxVec3 across;
                NxVec3 moved;
                NxVec3 part;
                part.multiply(nxDot(world, *tangent), *tangent);
                across.subtract(world, part);
                moved.add(along, across);
                if (cache->mActor[j]) {
                    Body* actor = cache->mActor[j];
                    actor->mPose.rotation.multiplyByTranspose(nxVecMinus(moved, actor->mPose.translation),
                                                                patch->mPoints[i][j]);
                } else {
                    patch->mPoints[i][j] = moved;
                }
            }
        }
    }
    patch->mNumPoints = count;
    patch->mFrictionMode = 0;
}

// the patches' friction rows. A patch touched this step (1) that took an impulse gets two friction rows (type 4)
// per kept point, along the combined material's two tangents: the arms are the second body's point and the first point
// moved onto the second along the tangents; the bias is the points' drift along each tangent (none with the material's
// flag 0x20). A patch not touched is marked to go (2). Every patch's impulse sums start again from zero.
extern "C" void processFrictionToAxisConstraints__18NearPhasePairCacheFR18AxisConstraintPoolR5Sceneff(NearPhasePairCache* cache, sAxisConstraintRowPool* rows, Scene& scene, f32 frictionScale,
                            f32 invDt)
{
    sJointSolverBody* body0 = cache->mActor[0] ? bodyGetSolverBody(cache->mActor[0]) : 0;
    sJointSolverBody* body1 = cache->mActor[1] ? bodyGetSolverBody(cache->mActor[1]) : 0;
    const NxVec3* local0; // the point in the first actor's frame
    const NxVec3* local1; // and in the second's
    for (u32 i = 0; i < cache->mNumPatches; i++) {
        FrictionPatch* patch = cache->getPatch(i);
        if (patch->mTouchState != 1) {
            patch->mTouchState = 2;
            continue;
        }
        patch->mTouchState = 0;
        if (patch->mNormalImpulse != 0.0f) {
            NxVec3 tangent0;
            NxVec3 tangent1;
            MaterialCombiner::CombinedMaterial material;
            MaterialCombiner::combineFriction(scene, patch->mpShapes, patch->mMaterials, patch->mNormalImpulse * frictionScale,
                                              patch->mNormal, material, tangent0, tangent1);
            if (!(material.flags & 0x10)) {
                local0 = &patch->mPoints[0][0];
                local1 = &patch->mPoints[0][1];
                for (u32 j = 0; j < patch->mNumPoints; j++) {
                    NxVec3 arm0;
                    NxVec3 arm1;
                    NxVec3 point0;
                    if (cache->mActor[0]) {
                        bodyLocalToWorldPoint(cache->mActor[0], *local0, &point0);
                    } else {
                        point0 = *local0;
                    }
                    NxVec3 point1;
                    if (cache->mActor[1]) {
                        bodyLocalToWorldVector(cache->mActor[1], *local1, &arm1);
                        point1 = arm1 + *bodyGetPosition(cache->mActor[1]);
                    } else {
                        arm1 = *local1;
                        point1 = arm1;
                    }
                    NxVec3 delta = point1 - point0;
                    f32 d0 = tangent0.dot(delta);
                    f32 d1 = tangent1.dot(delta);
                    arm0 = point1 - tangent0 * d0 - tangent1 * d1;
                    if (cache->mActor[0]) {
                        arm0 -= *bodyGetPosition(cache->mActor[0]);
                    }
                    NxVec3 drift = arm0 - arm1;
                    if (cache->mActor[0]) {
                        drift += *bodyGetPosition(cache->mActor[0]);
                    }
                    if (cache->mActor[1]) {
                        drift -= *bodyGetPosition(cache->mActor[1]);
                    }
                    f32 bias0;
                    f32 bias1;
                    if (!(material.flags & 0x20)) {
                        bias0 = invDt * drift.dot(tangent0);
                        bias1 = invDt * drift.dot(tangent1);
                    } else {
                        bias1 = bias0 = 0.0f;
                    }
                    AxisConstraint* row = (AxisConstraint*)rows->getRow(createAxisConstraint__18AxisConstraintPoolFv(rows));
                    axisConstraintInit((sAxisConstraintRow*)row, 4, body0, body1, &arm0, &arm1, &tangent0, (Joint*)patch, bias0,
                                material.staticFriction);
                    setDynamicFriction__14AxisConstraintFf(row, material.dynamicFriction);
                    row->setContactForceDwordOffset((material.flags & 1) ? 1 : 3);
                    row = (AxisConstraint*)rows->getRow(createAxisConstraint__18AxisConstraintPoolFv(rows));
                    axisConstraintInit((sAxisConstraintRow*)row, 4, body0, body1, &arm0, &arm1, &tangent1, (Joint*)patch, bias1,
                                material.staticFrictionV);
                    setDynamicFriction__14AxisConstraintFf(row, material.dynamicFrictionV);
                    row->setContactForceDwordOffset((material.flags & 1) ? 2 : 3);
                    local0 += 2;
                    local1 += 2;
                }
            }
        }
        patch->mNormalImpulse = 0.0f;
        patch->mFrictionImpulse.zero();
    }
}

// the dynamic friction of a friction row
extern "C" void setDynamicFriction__14AxisConstraintFf(AxisConstraint* row, f32 value)
{
    row->mAccumulatedForce = value;
}

// FrictionPatch's applyImpulse: a contact row's impulse back to its patch (the row is an AxisConstraint, taken as NxVec3&).
// Friction rows (types 4 / 5) add it along their axis and pass their friction flag on; a normal row sums it and writes
// it to its point's force word in the pair's contact stream.
extern "C" void applyImpulse__13FrictionPatchFfR14AxisConstraintf(FrictionPatch* self, NxVec3& vector, f32 a, f32 b)
{
    AxisConstraint& row = (AxisConstraint&)vector;
    f32 impulse = a / b;
    bool friction = true;
    if (row.mSolverType != 4 && row.mSolverType != 5) {
        friction = false;
    }
    if (!friction) {
        self->mNormalImpulse += impulse;
        udword offset = row.mContactForceDwordOffset;
        if (offset) {
            ((NearPhasePairCache*)self->mpPairCache)->mContacts.mStream.GetEntries()[offset] = floatBits(impulse);
        }
    } else {
        NxVec3 scaled = nxVecScaled(row.mLinear, impulse);
        self->mFrictionImpulse.x += scaled.x;
        self->mFrictionImpulse.y += scaled.y;
        self->mFrictionImpulse.z += scaled.z;
        if (row.mSaturated) {
            self->mFrictionMode |= row.mContactForceDwordOffset;
        }
    }
}

// a pair cache's force sums for its report: each patch's normal times its impulse sum, and its friction sums
extern "C" void computeSumForces__18NearPhasePairCacheFR6NxVec3R6NxVec3(NearPhasePairCache* cache, NxVec3* normalForce, NxVec3* frictionForce)
{
    if (!cache->mNumPatches) {
        return;
    }
    NxVec3 force;
    scaled(force, cache->mPatch0.mNormal, cache->mPatch0.mNormalImpulse);
    *normalForce = force;
    *frictionForce = cache->mPatch0.mFrictionImpulse;
    u32 count = cache->mNumPatches - 1;
    for (u32 i = 0; i < count; i++) {
        FrictionPatch* patch = cache->mPatches[i];
        NxVec3 patchForce;
        scaled(patchForce, patch->mNormal, patch->mNormalImpulse);
        normalForce->x += patchForce.x;
        normalForce->y += patchForce.y;
        normalForce->z += patchForce.z;
        frictionForce->x += patch->mFrictionImpulse.x;
        frictionForce->y += patch->mFrictionImpulse.y;
        frictionForce->z += patch->mFrictionImpulse.z;
    }
}

// a contact on a spring material (flag 4 of either shape's material): one soft row along the normal (the
// spring shape's up axis with the material's flag 0x40), biased by the depth below that shape's top (a capsule's
// half height above its centre) plus both skin widths and the spring's target, its force at forceIndex of the stream
extern "C" void processProgrammableNormal__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(NearPhasePairCache* cache, sAxisConstraintRowPool* rows, Scene& scene, FrictionPatch* patch,
                            const NxVec3* point, const NxVec3* normal, f32 separation, f32 frictionScale, f32 invDt,
                            u32 forceIndex)
{
    sJointSolverBody* body0 = cache->mActor[0] ? (sJointSolverBody*)cache->mActor[0]->mpSolverBody : 0;
    sJointSolverBody* body1 = cache->mActor[1] ? (sJointSolverBody*)cache->mActor[1]->mpSolverBody : 0;
    NxVec3 arm0 = *point;
    NxVec3 arm1 = arm0;
    if (cache->mActor[0]) {
        arm0.x -= cache->mActor[0]->mPose.translation.x;
        arm0.y -= cache->mActor[0]->mPose.translation.y;
        arm0.z -= cache->mActor[0]->mPose.translation.z;
    }
    if (cache->mActor[1]) {
        arm1.x -= cache->mActor[1]->mPose.translation.x;
        arm1.y -= cache->mActor[1]->mPose.translation.y;
        arm1.z -= cache->mActor[1]->mPose.translation.z;
    }
    AxisConstraint* row;
    Shape* shape = 0;
    NvMaterialSpringDesc* spring = 0;
    u32 flags;
    f32 top = 0.0f;
    for (u32 i = 0; i < 2; i++) {
        Shape* candidate = patch->mpShapes[i];
        const NxMaterialDesc& desc = materialDesc(scene, candidate->mMaterialIndex, scene.mMaterials.mEnd - scene.mMaterials.mBegin);
        if (desc.flags & 4) {
            shape = candidate;
            spring = desc.spring;
            flags = desc.flags;
            if (shape->mType == 3) {
                f32 halfHeight = ((CapsuleShape*)shape)->mHalfHeight;
                top = halfHeight;
            }
            break;
        }
    }
    NxVec3 diff = nxVecMinus(*point, shape->mAbsPose.translation);
    NxVec3 up;
    up.x = shape->mAbsPose.rotation.m[0][1];
    up.y = shape->mAbsPose.rotation.m[1][1];
    up.z = shape->mAbsPose.rotation.m[2][1];
    f32 height = nxDot(up, diff);
    f32 depth = height - top + skinWidthOf(patch->mpShapes[0]) + skinWidthOf(patch->mpShapes[1]);
    row = (AxisConstraint*)&rows->rows[createAxisConstraint__18AxisConstraintPoolFv(rows)];
    f32 value = invDt * (depth + spring->targetValue);
    f32 a, b;
    implicitSpring__14AxisConstraintFfffRfRf(&a, &b, spring->spring, spring->damper, scene.mTimeStep);
    softRow(row, 0, body0, body1, &arm0, &arm1, (flags & 0x40) ? &up : normal, patch, value, 3.402823466e+38f, a, b);
    if (forceIndex) {
        setForceOffset(row, forceIndex);
    }
}

// the spring contacts' rows for an axis constraint pool: nothing in this build
extern "C" void processCarWheelContact__18NearPhasePairCacheFR18AxisConstraintPoolR5SceneR13FrictionPatchfRC6NxVec3RC6NxVec3ffUi(NearPhasePairCache* cache, AxisConstraintPool* pool, Scene& scene, FrictionPatch* patch,
                            const NxVec3* point, const NxVec3* normal, f32 separation, f32 frictionScale, f32 invDt,
                            u32 forceIndex)
{
}

// NPhaseContext's constructor (the thread context, NPhaseContext): the members' constructors in order, each
// collider's volume cache (OPCODE's: the touched list and the model cleared, the fat box / sphere / segment zero and the
// fat coefficient 1.1; the OBB's rotation the identity; the tree pair cache's ids 0 / 1), the second set of caches on
// the second container; then the caches' touched lists pointed at their containers and the owner kept
extern "C" NPhaseContext* __ct__13NPhaseContextFP5Scene(NPhaseContext* self, u32 owner)
{
    *(const void***)self = __vt__13NPhaseContext;
    __ct__Q27IceCore9ContainerFv(&self->mTriangleList);
    self->mTriggerPairsBegin = 0;
    self->mTriggerPairsEnd = 0;
    self->mTriggerPairsCapacityEnd = 0;
    __ct__Q26Opcode20HybridPlanesColliderFv(&self->mPlanesCollider);
    self->mPlanesCacheTouchedPrimitives = 0;
    self->mPlanesCacheModel = 0;
    __ct__Q26Opcode20HybridSphereColliderFv(&self->mSphereCollider);
    initSphereCache((sNPhaseSphereCache*)&self->mSphereCacheTouchedPrimitives);
    __ct__Q26Opcode17HybridLSSColliderFv(&self->mLssCollider);
    initLSSCache((sNPhaseLSSCache*)&self->mLssCacheTouchedPrimitives);
    __ct__Q26Opcode16AABBTreeColliderFv(&self->mTreeCollider);
    self->mTreeCacheModel0 = 0;
    self->mTreeCacheModel1 = 0;
    self->mTreeCacheId0 = 0;
    self->mTreeCacheId1 = 1;
    __ct__Q26Opcode17HybridOBBColliderFv(&self->mObbCollider);
    self->mObbCacheTouchedPrimitives = 0;
    self->mObbCacheModel = 0;
    self->mObbCacheFatCoeff = 1.1f;
    self->mObbCacheFatBoxCenterX = self->mObbCacheFatBoxCenterY = self->mObbCacheFatBoxCenterZ = 0.0f;
    self->mObbCacheFatBoxExtentsX = self->mObbCacheFatBoxExtentsY = self->mObbCacheFatBoxExtentsZ = 0.0f;
    memset(&self->mObbCacheFatBoxRot00, 0, 0x24);
    self->mObbCacheFatBoxRot00 = self->mObbCacheFatBoxRot11 = self->mObbCacheFatBoxRot22 = 1.0f;
    __ct__Q26Opcode18HybridAABBColliderFv(&self->mAabbCollider);
    initAABBCache((sNPhaseAABBCache*)&self->mAabbCacheTouchedPrimitives);
    __ct__Q26Opcode17HybridRayColliderFv(&self->mRayCollider);
    __ct__Q27IceCore14ContainerSizeTFv(&self->mQueryObjects[0]);
    __ct__Q27IceCore14ContainerSizeTFv(&self->mQueryObjects[1]);
    sNPhaseContainerPair* pair = (sNPhaseContainerPair*)&self->mQueryContainers[0];
    initContainerPair(pair);
    pair = (sNPhaseContainerPair*)&self->mQueryContainers[2];
    initContainerPair(pair);
    __ct__Q27IceCore9ContainerFv(&self->mQueryContainers[4]);
    sNPhaseQueries* queries = (sNPhaseQueries*)&self->mQueryScratch;
    initQueries(queries);
    queries->sphere.touched = (u32)&queries->touched;
    queries->aabb.touched = (u32)&queries->touched;
    queries->lss.touched = (u32)&queries->touched;
    queries->obb.touched = (u32)&queries->touched;
    self->mQueryObjectsBuffer = 0;
    self->mTriangleListBuffer = 0;
    self->mQueryScratchBuffer = 0;
    self->mPlanesCacheTouchedPrimitives = (u32)&self->mTriangleList;
    self->mSphereCacheTouchedPrimitives = (u32)&self->mTriangleList;
    self->mObbCacheTouchedPrimitives = (u32)&self->mTriangleList;
    self->mLssCacheTouchedPrimitives = (u32)&self->mTriangleList;
    self->mAabbCacheTouchedPrimitives = (u32)&self->mTriangleList;
    self->mpWordBuffer = 0;
    self->mBufferCapacity = 0;
    self->mWordBufferSize = 0;
    self->mpScene = owner;
    return self;
}

// NPhaseContext's deleting destructor: its four buffers freed, the count cleared, then the members
// reverse, the SDK allocator's free under the flag
extern "C" NPhaseContext* __dt__13NPhaseContextFv(NPhaseContext* self, int flag)
{
    if (self) {
        *(const void***)self = __vt__13NPhaseContext;
        if (self->mQueryObjectsBuffer) {
            gPxAllocator->free((void*)self->mQueryObjectsBuffer);
            self->mQueryObjectsBuffer = 0;
        }
        if (self->mTriangleListBuffer) {
            gPxAllocator->free((void*)self->mTriangleListBuffer);
            self->mTriangleListBuffer = 0;
        }
        if (self->mpWordBuffer) {
            gPxAllocator->free((void*)self->mpWordBuffer);
            self->mpWordBuffer = 0;
        }
        if (self->mQueryScratchBuffer) {
            gPxAllocator->free((void*)self->mQueryScratchBuffer);
            self->mQueryScratchBuffer = 0;
        }
        self->mBufferCapacity = 0;
        if ((sNPhaseQueries*)&self->mQueryScratch) {
            __dt__Q27IceCore14ContainerSizeTFv(&self->pad_768[0x10], -1);
            __dt__Q27IceCore14ContainerSizeTFv(&self->pad_768[0], -1);
            __dt__Q27IceCore9ContainerFv(&self->mQueryScratch, -1);
        }
        __dt__Q27IceCore9ContainerFv(&self->mQueryContainers[4], -1);
        destroyContainerPair((sNPhaseContainerPair*)&self->mQueryContainers[2]);
        destroyContainerPair((sNPhaseContainerPair*)&self->mQueryContainers[0]);
        PxContainerSizeT* list = &self->mQueryObjects[1];
        if (list) {
            __dt__Q27IceCore14ContainerSizeTFv(list, 0);
        }
        list = &self->mQueryObjects[0];
        if (list) {
            __dt__Q27IceCore14ContainerSizeTFv(list, 0);
        }
        __dt__Q26Opcode17HybridRayColliderFv(&self->mRayCollider, -1);
        __dt__Q26Opcode18HybridAABBColliderFv(&self->mAabbCollider, -1);
        __dt__Q26Opcode17HybridOBBColliderFv(&self->mObbCollider, -1);
        __dt__Q26Opcode16AABBTreeColliderFv(&self->mTreeCollider, -1);
        __dt__Q26Opcode17HybridLSSColliderFv(&self->mLssCollider, -1);
        __dt__Q26Opcode20HybridSphereColliderFv(&self->mSphereCollider, -1);
        __dt__Q26Opcode20HybridPlanesColliderFv(&self->mPlanesCollider, -1);
        destroyPairArray((NxArray<sNPhaseContextPair>*)&self->mTriggerPairsBegin);
        __dt__Q27IceCore9ContainerFv(&self->mTriangleList, -1);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// a thread context's shared buffers grown to at least capacity words (rounded up past the next 0x100): the
// word arrays cleared but one; then the containers share them
extern "C" void growBuffers__13NPhaseContextFUi(void* object, u32 capacity)
{
    NPhaseContext* self = (NPhaseContext*)object;
    if (capacity > self->mBufferCapacity) {
        self->mBufferCapacity = (capacity + 0x100) & ~0xFF;
        if (self->mpWordBuffer) {
            gPxAllocator->free((void*)self->mpWordBuffer);
            self->mpWordBuffer = 0;
        }
        self->mpWordBuffer = (u32)gPxAllocator->malloc(self->mBufferCapacity * 4, 0);
        memset((void*)self->mpWordBuffer, 0, self->mBufferCapacity * 4);
        self->mWordBufferSize = self->mBufferCapacity;
        if (self->mQueryObjectsBuffer) {
            gPxAllocator->free((void*)self->mQueryObjectsBuffer);
            self->mQueryObjectsBuffer = 0;
        }
        self->mQueryObjectsBuffer = (u32)gPxAllocator->malloc(self->mBufferCapacity * 4, 0);
        memset((void*)self->mQueryObjectsBuffer, 0, self->mBufferCapacity * 4);
        if (self->mTriangleListBuffer) {
            gPxAllocator->free((void*)self->mTriangleListBuffer);
            self->mTriangleListBuffer = 0;
        }
        self->mTriangleListBuffer = (u32)gPxAllocator->malloc(self->mBufferCapacity * 4, 0);
        memset((void*)self->mTriangleListBuffer, 0, self->mBufferCapacity * 4);
        if (self->mQueryScratchBuffer) {
            gPxAllocator->free((void*)self->mQueryScratchBuffer);
            self->mQueryScratchBuffer = 0;
        }
        self->mQueryScratchBuffer = (u32)gPxAllocator->malloc(self->mBufferCapacity * 4, 0);
    }
    self->mTriangleList.InitSharedBuffers(self->mBufferCapacity, (udword*)self->mTriangleListBuffer);
    ((IceCore::ContainerSizeT*)&self->mQueryObjects[0])->InitSharedBuffers(self->mBufferCapacity, (unsigned long*)self->mQueryObjectsBuffer);
    ((IceCore::ContainerSizeT*)&self->mQueryObjects[1])->InitSharedBuffers(self->mBufferCapacity, (unsigned long*)self->mQueryObjectsBuffer);
    ((IceCore::Container*)&self->mQueryScratch)->InitSharedBuffers(self->mBufferCapacity, (udword*)self->mQueryScratchBuffer);
}

// FrictionPatch's vtable
extern "C" void* __vt__13FrictionPatch[] = {
    0, 0, (void*)solve__8SolvableFf, (void*)zeroBias__8SolvableFv, (void*)notifyMaxForceExceeded__8SolvableFR14AxisConstraintf, (void*)applyImpulse__13FrictionPatchFfR14AxisConstraintf,
};

// NPhaseContext's vtable
extern "C" const void* __vt__13NPhaseContext[] = {
    0, 0, (void*)__dt__13NPhaseContextFv, 0,
};
