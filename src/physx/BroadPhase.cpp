// BroadPhase.cpp: the broad phase.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

template <class T>
static inline void destroy(T* first, T* last)
{
    while (first != last) {
        first->~T();
        first++;
    }
}

template <class T, class A>
static inline void replaceWithLast(NxArray<T, A>& array, u32 index)
{
    if (index != (u32)(array.mEnd - array.mBegin) - 1) {
        array.mBegin[index] = array.mEnd[-1];
    }
    array.mEnd--;
}

// The box-box contact routine's 3x3, row major
class ROT {
public:
    ROT() {}
    // member by member
    ROT& operator=(const ROT& o)
    {
        m[0][0] = o.m[0][0];
        m[0][1] = o.m[0][1];
        m[0][2] = o.m[0][2];
        m[1][0] = o.m[1][0];
        m[1][1] = o.m[1][1];
        m[1][2] = o.m[1][2];
        m[2][0] = o.m[2][0];
        m[2][1] = o.m[2][1];
        m[2][2] = o.m[2][2];
        return *this;
    }
    ROT(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22)
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
    }

    // the rows
    ROT(const IceMaths::Point& r0, const IceMaths::Point& r1, const IceMaths::Point& r2)
    {
        m[0][0] = r0.x;
        m[0][1] = r0.y;
        m[0][2] = r0.z;
        m[1][0] = r1.x;
        m[1][1] = r1.y;
        m[1][2] = r1.z;
        m[2][0] = r2.x;
        m[2][1] = r2.y;
        m[2][2] = r2.z;
    }

  f32 m[3][3];
};

// R times v (each row of R against v)
static inline IceMaths::PointValue operator*(const ROT& R, const IceMaths::PointValue& v)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[0][1] + v.z * R.m[0][2],
                                v.x * R.m[1][0] + v.y * R.m[1][1] + v.z * R.m[1][2],
                                v.x * R.m[2][0] + v.y * R.m[2][1] + v.z * R.m[2][2]);
}

// v times R (each column of R against v)
static inline IceMaths::PointValue operator*(const IceMaths::Point& v, const ROT& R)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[1][0] + v.z * R.m[2][0],
                                v.x * R.m[0][1] + v.y * R.m[1][1] + v.z * R.m[2][1],
                                v.x * R.m[0][2] + v.y * R.m[1][2] + v.z * R.m[2][2]);
}
extern "C" int getCCDSkeleton__5ShapeCFv(const Shape* self);               // Joint

// ---- the broad phase: ICE's pruning engine as its base, the pair table, the sweep and prune for continuous
// collision ----

// The pair callback the scene's descriptor gives; slot 2 takes the raw pair (the first shape's block, the second
// shape)
class NvUserRawBoundsReport {
public:
    virtual void onBroadPhaseBegin();
    virtual void onBroadPhaseEnd();
    virtual void onRawPair(void* first, Shape* second);
    virtual void onPairsDone(); // after the sweep and prune's pairs
};

// BroadPhase as its members read it (the base typed)
struct BroadPhaseView : public Opcode::PruningEngine {
  void* mpSweepAndPrune;                // the sweep and prune
  PairManager mPairManager;       // the pair table
  NPhaseCore* mpNPhaseCore;       // the near phase core
  NxBounds3 mSceneBounds;            // the scene's bounds (empty: none)
  u32 mDynamicPrunerIndex;                  // the dynamic shapes' pruner (1 with bounds, 2 without)
  int mNarrowPhaseFlags;
  IceCore::ContainerSizeT mDirtyShapes;
  NxArray<void*> mRawBounds;       // by shape id (onRawPair)
  NvUserRawBoundsReport* mpRawBoundsReport;      // the pair callback (from the scene descriptor)
};

// The near phase's shape pair as the purge reads it
struct sPxPurgeShapePair {
  u32 nextInBodyContactList;
  Shape* shape0;
  Shape* shape1;
};

extern "C" void* __dt__13SweepAndPruneFv(void* sap, int flag);                                // the sweep and prune's deleting destructor
extern "C" bool Init__Q26Opcode13PruningEngineFUiUiQ26Opcode11PruningType(Opcode::PruningEngine* engine, udword nbFirst, udword nb, udword index); // IceDynamicPruner2
extern "C" int PxIdPairTableRemove(PairManager* self, u32 id0, u16 id1, u32* value); // Observable

// NxBounds3::setEmpty, inline
static inline void boundsSetEmpty(NxBounds3& bounds)
{
    bounds.min.x = 3.402823466e+38f;
    bounds.min.y = 3.402823466e+38f;
    bounds.min.z = 3.402823466e+38f;
    bounds.max.x = NX_MIN_REAL;
    bounds.max.y = NX_MIN_REAL;
    bounds.max.z = NX_MIN_REAL;
}

// The base's and the members' constructors and destructors, called as the compiler calls them
extern "C" Opcode::PruningEngine* __ct__Q26Opcode13PruningEngineFv(Opcode::PruningEngine* self);
extern "C" void* __dt__Q26Opcode13PruningEngineFv(Opcode::PruningEngine* self, int flag);
extern "C" IceCore::ContainerSizeT* __ct__Q27IceCore14ContainerSizeTFv(IceCore::ContainerSizeT* self);
extern "C" void* __dt__Q27IceCore14ContainerSizeTFv(IceCore::ContainerSizeT* self, int flag);
extern "C" void __ct__11PairManagerFv(PairManager* self);                       // the pair table's constructor
extern "C" PairManager* __dt__11PairManagerFv(PairManager* self, int flags); // its destructor
extern "C" void release__10BroadPhaseFv(BroadPhase* object);

// the pair table's pairs purged through the near phase core (all / the obsolete ones)
extern "C" int purgePairCallback__FP18ShapeInstancePair2Pv(sPxPurgeShapePair* pair, void* table);

// the static and the dynamic pruners' shape counts and first shapes, the total (PruningInfos)
struct PruningInfos {
  u32 nbStatic;
  u32 nbDynamic;
  u32 nbTotal;
  Opcode::Prunable** staticObjects;
  Opcode::Prunable** dynamicObjects;
};

extern "C" bool SetPruningSection__Q26Opcode8PrunableFQ26Opcode14PruningSection(Opcode::Prunable* object, int value); // IceDynamicPruner2

// A shape's pruning object, a compound shape (type 9) as the group view, the sweep and prune dropped (the
// shapes changed: builds it again)
static inline Opcode::Prunable& prunableOf(Shape* shape)
{
    return *(Opcode::Prunable*)shape->mPrunable;
}

static inline CompoundShapeCore* compoundOf(Shape* shape)
{
    return shape->mType == 9 ? (CompoundShapeCore*)shape : 0;
}

static inline void dropSweepAndPrune(BroadPhaseView* self)
{
    if (self->mpSweepAndPrune) {
        __dt__13SweepAndPruneFv(self->mpSweepAndPrune, 1);
        self->mpSweepAndPrune = 0;
    }
}

// the body of the add, as an inline
static inline void addChildToPruner(BroadPhaseView* self, Shape* shape, bool dynamic)
{
    dropSweepAndPrune(self);
    prunableOf(shape).SetPrunerIndex(dynamic ? self->mDynamicPrunerIndex : 0);
    SetPruningSection__Q26Opcode8PrunableFQ26Opcode14PruningSection(&prunableOf(shape), 0);
    self->AddObject(prunableOf(shape));
}

// the mode is given for a shape (an enum: an int ternary of two constants becomes the branchless select)
enum PrunableMode { kPrunableSingle = 1, kPrunableCompound = 2 };

// a container's entries
static inline unsigned long* entriesOf(const BroadPhaseView* view)
{
    return view->mDirtyShapes.mEntries;
}

// BroadPhase::RawBounds: its inlines
inline BroadPhase::RawBounds::RawBounds() { boundsSetEmpty(mBounds); }
inline void* BroadPhase::RawBounds::operator new(unsigned long size) { return gPxAllocator->malloc(size, 0xFD); }
inline void BroadPhase::RawBounds::operator delete(void* block) { gPxAllocator->free(block); }

extern "C" void UpdateObject__13SweepAndPruneFUiRCQ28IceMaths4AABB(void* sap, u32 id, const NxBounds3* bounds); // a box of the sweep and prune updated

extern "C" void preparePairs__10BroadPhaseFR5Scene(BroadPhase* object, Scene* scene);

// ICE's sweep and prune (OPC_SweepAndPrune.cpp)
class SweepAndPrune : public IceCore::Allocateable {
public:
    SweepAndPrune();

  u8 mStorage[0x2C];
};

extern "C" void Init__13SweepAndPruneFUiPPCQ28IceMaths4AABBPCb(void* sap, u32 nb, const IceMaths::AABB** boxes, const u8* flags); // built from the boxes
extern "C" void GetPairs__13SweepAndPruneCFPv(void* sap, void* context);                                     // its pairs

// What is handed: the shapes, the pair table, the near phase core, the scene and its time stamp
struct sPxPreparePairsContext {
  PruningInfos* infos;
  PairManager* table;
  NPhaseCore* nphase;
  Scene* scene;
  int timeStamp;               // the scene's step time stamp
};

ROT operator/(const ROT& a, const ROT& b);
extern "C" u32 getNbShapes__13CompoundShapeCFv(const CompoundShapeCore* self);
extern "C" BroadPhase* __ct__10BroadPhaseFv(BroadPhase* object);
extern "C" BroadPhase* __dt__10BroadPhaseFv(BroadPhase* object, int flag);
extern "C" void release__10BroadPhaseFv(BroadPhase* object);
extern "C" int init__10BroadPhaseFPC9NxBounds3UiUiP10NPhaseCore(BroadPhase* object, u32 a, int nbStatic, int nbDynamic, NPhaseCoreSingle* nphase);
extern "C" void purgeAllPairs__10BroadPhaseFv(BroadPhase* object);
extern "C" void purgeObsoletePairs__10BroadPhaseFv(BroadPhase* object);
extern "C" int purgePairCallback__FP18ShapeInstancePair2Pv(sPxPurgeShapePair* pair, void* table);
extern "C" u32 getNbStaticShapes__10BroadPhaseCFv(const BroadPhase* object);
extern "C" u32 getNbStaticSubShapes__10BroadPhaseCFv(const BroadPhase* object);
extern "C" u32 getNbDynamicShapes__10BroadPhaseCFv(const BroadPhase* object);
extern "C" u32 getNbDynamicSubShapes__10BroadPhaseCFv(const BroadPhase* object);
extern "C" Shape* getStaticShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i);
extern "C" Shape* getDynamicShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i);
extern "C" Shape* getStaticSubShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i);
extern "C" void onRawPair__10BroadPhaseFUiP5Shape(BroadPhase* object, u32 id, Shape* shape);
extern "C" void getPruningInfos__10BroadPhaseFR12PruningInfos(BroadPhase* object, PruningInfos* infos);
extern "C" void addSubShape__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool dynamic);
extern "C" void addActor__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool dynamic);
extern "C" void purgeObsoletePairs__10BroadPhaseFR5Shape(BroadPhase* object, Shape* shape);
extern "C" void removeActor__10BroadPhaseFR5Shape(BroadPhase* object, Shape* shape);
extern "C" BroadPhase::RawBounds* addRawBounds__10BroadPhaseFRC9NxBounds3(BroadPhase* object, const NxBounds3* bounds);
extern "C" void removeRawBounds__10BroadPhaseFR11NvRawBounds(BroadPhase* object, BroadPhase::RawBounds* box);
extern "C" void updateBroadPhase__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool swept);
extern "C" void broadPhaseFindContacts(BroadPhase* object, Scene* scene);
extern "C" void broadPhaseDoCCDMotions(BroadPhase* object, Scene* scene);
extern "C" void deleteAllShapes__10BroadPhaseFv(BroadPhase* object);
extern "C" void preparePairs__10BroadPhaseFR5Scene(BroadPhase* object, Scene* scene);

// the constructor
extern "C" BroadPhase* __ct__10BroadPhaseFv(BroadPhase* object)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    __ct__Q26Opcode13PruningEngineFv(self);
    self->mpSweepAndPrune = 0;
    __ct__11PairManagerFv(&self->mPairManager);
    boundsSetEmpty(self->mSceneBounds);
    self->mDynamicPrunerIndex = 2;
    self->mNarrowPhaseFlags = 0;
    __ct__Q27IceCore14ContainerSizeTFv(&self->mDirtyShapes);
    self->mRawBounds.mBegin = 0;
    self->mRawBounds.mEnd = 0;
    self->mRawBounds.mCapacityEnd = 0;
    self->mpRawBoundsReport = 0;
    return object;
}

// the deleting destructor
extern "C" BroadPhase* __dt__10BroadPhaseFv(BroadPhase* object, int flag)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    if (self) {
        release__10BroadPhaseFv(object);
        self->mRawBounds.~NxArray();
        __dt__Q27IceCore14ContainerSizeTFv(&self->mDirtyShapes, -1);
        __dt__11PairManagerFv(&self->mPairManager, -1);
        __dt__Q26Opcode13PruningEngineFv(self, 0);
        if (flag > 0) {
            GetAllocator()->free(self);
        }
    }
    return object;
}

// set up for the scene: its bounds (the dynamic shapes in pruner 1 inside them, in pruner 2 without), the
// pruners' sizes, the near phase core
extern "C" int init__10BroadPhaseFPC9NxBounds3UiUiP10NPhaseCore(BroadPhase* object, u32 a, int nbStatic, int nbDynamic, NPhaseCoreSingle* nphase)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    const NxBounds3* bounds = (const NxBounds3*)a; // the scene's maximum bounds (none: 0)
    self->mpSweepAndPrune = 0;
    self->mpNPhaseCore = nphase;
    if (bounds) {
        self->mSceneBounds = *bounds;
        self->mDynamicPrunerIndex = 1;
        self->mWorldBox.mMin.x = self->mSceneBounds.min.x;
        self->mWorldBox.mMin.y = self->mSceneBounds.min.y;
        self->mWorldBox.mMin.z = self->mSceneBounds.min.z;
        self->mWorldBox.mMax.x = self->mSceneBounds.max.x;
        self->mWorldBox.mMax.y = self->mSceneBounds.max.y;
        self->mWorldBox.mMax.z = self->mSceneBounds.max.z;
    } else {
        boundsSetEmpty(self->mSceneBounds);
        self->mDynamicPrunerIndex = 2;
    }
    Init__Q26Opcode13PruningEngineFUiUiQ26Opcode11PruningType(self, nbStatic, nbDynamic, self->mDynamicPrunerIndex);
    self->mNarrowPhaseFlags = 0;
    return 1;
}

// the shapes' blocks by id freed, the list emptied, the near phase core forgotten, the sweep and prune deleted
extern "C" void release__10BroadPhaseFv(BroadPhase* object)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    for (u32 i = 0; i < self->mRawBounds.size(); i++) {
        NxArray<void*>::deallocate(self->mRawBounds[i]);
    }
    destroy(self->mRawBounds.mBegin, self->mRawBounds.mEnd);
    self->mRawBounds.mEnd = self->mRawBounds.mBegin;
    self->mpNPhaseCore = 0;
    if (self->mpSweepAndPrune) {
        __dt__13SweepAndPruneFv(self->mpSweepAndPrune, 1);
        self->mpSweepAndPrune = 0;
    }
}

// a compound shape's child into the static pruner or the dynamic one
extern "C" void addSubShape__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool dynamic)
{
    addChildToPruner((BroadPhaseView*)object, shape, dynamic);
}

// a box made, numbered and listed (NxArray::pushBack, the SDK's)
extern "C" BroadPhase::RawBounds* addRawBounds__10BroadPhaseFRC9NxBounds3(BroadPhase* object, const NxBounds3* bounds)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    dropSweepAndPrune(self);
    BroadPhase::RawBounds* box = new BroadPhase::RawBounds;
    box->mBounds = *bounds;
    box->mIndex = self->mRawBounds.size();
    self->mRawBounds.pushBack((void*)box);
    return box;
}

// a box out of the list (the last one takes its place and its index), deleted
extern "C" void removeRawBounds__10BroadPhaseFR11NvRawBounds(BroadPhase* object, BroadPhase::RawBounds* box)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    dropSweepAndPrune(self);
    if (box->mIndex + 1 != self->mRawBounds.size()) {
        ((BroadPhase::RawBounds*)self->mRawBounds.back())->mIndex = box->mIndex;
    }
    self->mRawBounds.replaceWithLast(box->mIndex);
    NxArray<void*>::deallocate(box);
}

// a raw pair from the sweep and prune to the pair callback (the first shape by id)
extern "C" void onRawPair__10BroadPhaseFUiP5Shape(BroadPhase* object, u32 id, Shape* shape)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    void* first = self->mRawBounds[id];
    if (self->mpRawBoundsReport) {
        self->mpRawBoundsReport->onRawPair(first, shape);
    }
}

// a shape in (a compound one's children with it), and into the shape list
extern "C" void addActor__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool dynamic)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    dropSweepAndPrune(self);
    int index = dynamic ? self->mDynamicPrunerIndex : 0;
    shape->mBroadPhase = (int)self;
    CompoundShapeCore* compound = compoundOf(shape);
    prunableOf(shape).SetPrunerIndex(index);
    SetPruningSection__Q26Opcode8PrunableFQ26Opcode14PruningSection(&prunableOf(shape), compound ? kPrunableCompound : kPrunableSingle);
    self->AddObject(prunableOf(shape));
    if (compoundOf(shape)) {
        CompoundShapeCore* group = (CompoundShapeCore*)shape;
        u32 nb = group->getNbShapes();
        Shape** children = group->mChildren.mBegin;
        for (u32 i = 0; i < nb; i++) {
            addSubShape__10BroadPhaseFR5Shapeb(object, *children, dynamic);
            children++;
        }
    }
    self->mDirtyShapes.Add((unsigned long)shape);
}

// the compound shape's children's count
extern "C" u32 getNbShapes__13CompoundShapeCFv(const CompoundShapeCore* self)
{
    return self->mChildren.size();
}

// a shape out (a compound one's children with it)
extern "C" void removeActor__10BroadPhaseFR5Shape(BroadPhase* object, Shape* shape)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    purgeObsoletePairs__10BroadPhaseFR5Shape(object, shape);
    self->RemoveObject(prunableOf(shape));
    if (compoundOf(shape)) {
        CompoundShapeCore* group = (CompoundShapeCore*)shape;
        u32 nb = group->getNbShapes();
        Shape** children = group->mChildren.mBegin;
        for (u32 i = 0; i < nb; i++) {
            self->RemoveObject(prunableOf(*children));
            children++;
        }
    }
    dropSweepAndPrune(self);
    shape->mBroadPhase = 0;
}

// a pair out of the pair table (the two shapes' ids)
extern "C" int purgePairCallback__FP18ShapeInstancePair2Pv(sPxPurgeShapePair* pair, void* table)
{
    return PxIdPairTableRemove((PairManager*)table, (u16)pair->shape0->mId, (u16)pair->shape1->mId, 0);
}

// a shape's pairs purged through the near phase core, the shape out of the shape list
extern "C" void purgeObsoletePairs__10BroadPhaseFR5Shape(BroadPhase* object, Shape* shape)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    self->mpNPhaseCore->purgeShapePairs((NPhasePairCallback)purgePairCallback__FP18ShapeInstancePair2Pv, &self->mPairManager, shape);
    udword nb = self->mDirtyShapes.mCurNbEntries;
    unsigned long* entry = entriesOf(self);
    for (udword i = 0; i < nb; i++) {
        if (*entry == (unsigned long)shape) {
            self->mDirtyShapes.DeleteIndex(i);
            return;
        }
        entry++;
    }
}

// a shape whose box changed given its box again in the sweep and prune: the body's swept
// bounds when asked and there is a continuous collision skeleton, else its world bounds; the shape's index there is its
// handle in its pool after the pool's sub shapes, after the static shapes for a dynamic one
extern "C" void updateBroadPhase__10BroadPhaseFR5Shapeb(BroadPhase* object, Shape* shape, bool swept)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    if (shape->mUpdateFlags & 2) {
        shape->mUpdateFlags &= ~2;
        NxBounds3 sweptBounds;
        boundsSetEmpty(sweptBounds);
        const NxBounds3* bounds;
        if (swept) {
            Body* body = shape->mBody;
            if (body && getCCDSkeleton__5ShapeCFv(shape) && body->getSweptBounds(sweptBounds)) {
                bounds = &sweptBounds;
            } else {
                updateWorldBounds(shape);
                bounds = (const NxBounds3*)&shape->mBoundsMin;
            }
        } else {
            updateWorldBounds(shape);
            bounds = (const NxBounds3*)&shape->mBoundsMin;
        }
        if (self->mpSweepAndPrune) {
            Opcode::Prunable& prunable = prunableOf(shape);
            u32 id = prunable.mHandle;
            id -= prunable.mPruner->mNbObjects;
            if (prunable.mPrunerIndex) {
                Opcode::Pruner* pruner = self->mPruners[0];
                if (pruner) {
                    id += pruner->mNbSingleObjects + pruner->mNbCompoundObjects;
                }
            }
            UpdateObject__13SweepAndPruneFUiRCQ28IceMaths4AABB(self->mpSweepAndPrune, id, bounds);
        }
    }
}

extern "C" void getPruningInfos__10BroadPhaseFR12PruningInfos(BroadPhase* object, PruningInfos* infos)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[0];
    if (pruner) {
        infos->nbStatic = pruner->mNbSingleObjects + pruner->mNbCompoundObjects;
        infos->staticObjects = pruner->mObjects + pruner->mNbObjects;
    } else {
        infos->nbStatic = 0;
        infos->staticObjects = 0;
    }
    pruner = self->mPruners[self->mDynamicPrunerIndex];
    if (pruner) {
        infos->nbDynamic = pruner->mNbSingleObjects + pruner->mNbCompoundObjects;
        infos->dynamicObjects = pruner->mObjects + pruner->mNbObjects;
    } else {
        infos->nbDynamic = 0;
        infos->dynamicObjects = 0;
    }
    infos->nbTotal = infos->nbStatic + infos->nbDynamic;
}

// the shapes' boxes updated (swept with continuous collision on), the sweep and prune built when there is none
// (the static shapes, the dynamic ones flagged 1, the broad phase's own boxes), then its pairs, the pair callback's slot 3
extern "C" void preparePairs__10BroadPhaseFR5Scene(BroadPhase* object, Scene* scene)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    bool swept = ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_CONTINUOUS_CD) != 0.0f;
    udword count = self->mDirtyShapes.mCurNbEntries;
    unsigned long* entries = self->mDirtyShapes.mEntries;
    while (count--) {
        updateBroadPhase__10BroadPhaseFR5Shapeb(object, (Shape*)*entries++, swept);
    }
    self->mDirtyShapes.Reset();
    if (!self->mpSweepAndPrune) {
        self->mpSweepAndPrune = new ((IceCore::MemoryType)2) SweepAndPrune;
        PruningInfos infos;
        getPruningInfos__10BroadPhaseFR12PruningInfos(object, &infos);
        u32 nb = infos.nbTotal + self->mRawBounds.size();
        const IceMaths::AABB** boxes = (const IceMaths::AABB**)__alloca(nb * sizeof(const IceMaths::AABB*));
        u8* flags = (u8*)__alloca(nb);
        for (u32 i = 0; i < infos.nbStatic; i++) {
            boxes[i] = prunableOf((Shape*)infos.staticObjects[i]->mUserData).GetWorldAABB();
            flags[i] = 0;
        }
        for (u32 i = 0; i < infos.nbDynamic; i++) {
            boxes[infos.nbStatic + i] = prunableOf((Shape*)infos.dynamicObjects[i]->mUserData).GetWorldAABB();
            flags[infos.nbStatic + i] = 1;
        }
        for (u32 i = 0; i < self->mRawBounds.size(); i++) {
            boxes[infos.nbTotal + i] = (const IceMaths::AABB*)&((BroadPhase::RawBounds*)self->mRawBounds[i])->mBounds;
            flags[infos.nbTotal + i] = 0;
        }
        Init__13SweepAndPruneFUiPPCQ28IceMaths4AABBPCb(self->mpSweepAndPrune, nb, boxes, flags);
    }
    if (self->mpSweepAndPrune) {
        PruningInfos infos;
        getPruningInfos__10BroadPhaseFR12PruningInfos(object, &infos);
        sPxPreparePairsContext context;
        context.infos = &infos;
        context.table = &self->mPairManager;
        context.nphase = self->mpNPhaseCore;
        context.scene = scene;
        context.timeStamp = scene->mTimeStamp;
        GetPairs__13SweepAndPruneCFPv(self->mpSweepAndPrune, &context);
        if (self->mpRawBoundsReport) {
            self->mpRawBoundsReport->onPairsDone();
        }
    }
}

// the sweep and prune's pairs between the near phase core's slots 2 / 3 or 4 / 5, flag 1
// of the broad phase's flags set meanwhile
extern "C" void broadPhaseFindContacts(BroadPhase* object, Scene* scene)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    self->mpNPhaseCore->beginNarrowPhase();
    preparePairs__10BroadPhaseFR5Scene(object, scene);
    self->mNarrowPhaseFlags |= 1;
    self->mpNPhaseCore->narrowPhase();
    self->mNarrowPhaseFlags &= ~1;
}

extern "C" void broadPhaseDoCCDMotions(BroadPhase* object, Scene* scene)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    self->mpNPhaseCore->beginCCDPhase();
    preparePairs__10BroadPhaseFR5Scene(object, scene);
    self->mNarrowPhaseFlags |= 1;
    self->mpNPhaseCore->doCCDMotions();
    self->mNarrowPhaseFlags &= ~1;
}

extern "C" void purgeAllPairs__10BroadPhaseFv(BroadPhase* object)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    self->mpNPhaseCore->purgeAllPairs((NPhasePairCallback)purgePairCallback__FP18ShapeInstancePair2Pv, &self->mPairManager);
}

extern "C" void purgeObsoletePairs__10BroadPhaseFv(BroadPhase* object)
{
    BroadPhaseView* self = (BroadPhaseView*)object;
    self->mpNPhaseCore->purgeObsoletePairs((NPhasePairCallback)purgePairCallback__FP18ShapeInstancePair2Pv, &self->mPairManager);
}

// the shapes (pruner 0 the static ones, the scene's dynamic pruner the others); each pool keeps its
// sub shapes first, then the shapes
extern "C" u32 getNbStaticShapes__10BroadPhaseCFv(const BroadPhase* object)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[0];
    u32 nb = 0;
    if (pruner) {
        nb += pruner->mNbSingleObjects + pruner->mNbCompoundObjects;
    }
    return nb;
}

extern "C" u32 getNbStaticSubShapes__10BroadPhaseCFv(const BroadPhase* object)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[0];
    u32 nb = 0;
    if (pruner) {
        nb += pruner->mNbObjects + pruner->mNbSingleObjects;
    }
    return nb;
}

extern "C" u32 getNbDynamicShapes__10BroadPhaseCFv(const BroadPhase* object)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[self->mDynamicPrunerIndex];
    u32 nb = 0;
    if (pruner) {
        nb += pruner->mNbSingleObjects + pruner->mNbCompoundObjects;
    }
    return nb;
}

extern "C" u32 getNbDynamicSubShapes__10BroadPhaseCFv(const BroadPhase* object)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[self->mDynamicPrunerIndex];
    u32 nb = 0;
    if (pruner) {
        nb += pruner->mNbObjects + pruner->mNbSingleObjects;
    }
    return nb;
}

extern "C" Shape* getStaticShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[0];
    Opcode::Prunable** objects = pruner ? pruner->mObjects + pruner->mNbObjects : 0;
    return (Shape*)objects[i]->mUserData;
}

extern "C" Shape* getDynamicShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[self->mDynamicPrunerIndex];
    Opcode::Prunable** objects = pruner ? pruner->mObjects + pruner->mNbObjects : 0;
    return (Shape*)objects[i]->mUserData;
}

extern "C" Shape* getStaticSubShape__10BroadPhaseCFUi(const BroadPhase* object, u32 i)
{
    const BroadPhaseView* self = (const BroadPhaseView*)object;
    Opcode::Pruner* pruner = self->mPruners[0];
    Opcode::Prunable** objects = pruner ? pruner->mObjects : 0;
    return (Shape*)objects[i]->mUserData;
}

// every shape released (slot 0), the static ones first; the lists copied first (each release leaves the
// broad phase)
extern "C" void deleteAllShapes__10BroadPhaseFv(BroadPhase* object)
{
    u32 nb = getNbStaticShapes__10BroadPhaseCFv(object);
    Shape** shapes = (Shape**)__alloca(nb * sizeof(Shape*));
    for (u32 i = 0; i < nb; i++) {
        shapes[i] = getStaticShape__10BroadPhaseCFUi(object, i);
    }
    for (u32 i = 0; i < nb; i++) {
        shapes[i]->release();
    }
    u32 nbDynamic = getNbDynamicShapes__10BroadPhaseCFv(object);
    Shape** dynamicShapes = (Shape**)__alloca(nbDynamic * sizeof(Shape*));
    for (u32 i = 0; i < nbDynamic; i++) {
        dynamicShapes[i] = getDynamicShape__10BroadPhaseCFUi(object, i);
    }
    for (u32 i = 0; i < nbDynamic; i++) {
        dynamicShapes[i]->release();
    }
}
