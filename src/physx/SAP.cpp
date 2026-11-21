// SAP.cpp: the sweep-and-prune broad phase (the pair data, the end points and boxes).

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
// Observable.cpp
extern "C" sPxPairManagerEntry* PxIdPairTableInsert(PairManager* self, u32 id0, u32 id1, u32 value, int overwrite);

// The sweep and prune's pair lists (ICE's SAP_PairData in OPC_SweepAndPrune.cpp): per first id a chain of
// elements sorted by the second id, the elements taken from a pool and a free list.
struct SAP_Element : public IceCore::Allocateable {
    SAP_Element();  // empty; the pool's new[] constructs through it
    ~SAP_Element(); // the pool's delete[] destroys through it

  u32 mID;              // the pair's second id
  SAP_Element* mNext;  // the next element of the chain (or of the free list)
};

struct SAP_PairData {
  u32 mNbElements;               // the pool's capacity
  u32 mNbUsedElements;               // the pool's used elements
  SAP_Element* mElementPool;   // the pool
  SAP_Element* mFirstFree;   // the free list
  u32 mNbObjects;               // the first ids' count
  SAP_Element** mArray;  // the chains, per first id
};

extern "C" void sapPairDataRelease(SAP_PairData* self); // releases the lists
extern "C" SAP_Element* GetFreeElem__12SAP_PairDataFUiP11SAP_ElementPUl(SAP_PairData* self, u32 id, SAP_Element* next, u32* remap); // a free element

// The smaller id first (ICE's xor swap)
static inline void sapSortIds(u32& id0, u32& id1)
{
    if (id0 > id1) {
        id0 ^= id1;
        id1 ^= id0;
        id0 ^= id1;
    }
}

// ICE's Remap: a pool pointer moved with the pool
static inline void sapRemap(SAP_Element*& element, u32 delta)
{
    if (element) {
        element = (SAP_Element*)((u32)element + delta);
    }
}

// What the broad phase hands the sweep and prune's pair walk: the pruners' objects, the pair table, the near phase
// core, the scene and its time stamp
struct sPxSAPPrunedObjects {
  u32 nbStatic;
  u32 nbDynamic;
  u32 nbTotal;
  Opcode::Prunable** staticObjects;
  Opcode::Prunable** dynamicObjects;
};

struct sPxSAPPairContext {
  sPxSAPPrunedObjects* infos;
  PairManager* table;
  NPhaseCore* nphase;
  Scene* scene;
  int timeStamp;               // the scene's step time stamp
};

extern "C" void onRawPair__10BroadPhaseFUiP5Shape(BroadPhase* object, u32 id, Shape* shape); // Articulation.cpp

// A pruned object's shape by index (the static ones first), written into the caller's variable
static inline void sapShape(const sPxSAPPrunedObjects* infos, u32 id, Shape*& shape)
{
    if (id < infos->nbStatic) {
        shape = (Shape*)infos->staticObjects[id]->mUserData;
    } else {
        shape = (Shape*)infos->dynamicObjects[id - infos->nbStatic]->mUserData;
    }
}

// ICE's sweep and prune's end point and box (OPC_SweepAndPrune.cpp): arrays from new[], released with delete[] (ICE's
// allocator, inline)
class SAP_EndPoint {
public:
    SAP_EndPoint() {}
    static void* operator new[](unsigned long size, IceCore::MemoryType type) { return GetAllocator()->malloc(size, type); }
    static void operator delete[](void* memory) { GetAllocator()->free(memory); }

    udword GetBoxID() const { return Data >> 1; }
    BOOL IsMax() const { return Data & 1; }

    void InsertAfter(SAP_EndPoint* element)
    {
        if (this != element && this != element->Next) {
            if (Previous) {
                Previous->Next = Next;
            }
            if (Next) {
                Next->Previous = Previous;
            }
            Next = element->Next;
            if (Next) {
                Next->Previous = this;
            }
            element->Next = this;
            Previous = element;
        }
    }

    void InsertBefore(SAP_EndPoint* element)
    {
        if (this != element && this != element->Previous) {
            if (Previous) {
                Previous->Next = Next;
            }
            if (Next) {
                Next->Previous = Previous;
            }
            Previous = element->Previous;
            element->Previous = this;
            Next = element;
            if (Previous) {
                Previous->Next = this;
            }
        }
    }

  f32 Value;
  SAP_EndPoint* Previous;
  SAP_EndPoint* Next;
    udword Data;
};

class SAP_Box {
public:
    SAP_Box() {}
    static void* operator new[](unsigned long size, IceCore::MemoryType type) { return GetAllocator()->malloc(size, type); }
    static void operator delete[](void* memory) { GetAllocator()->free(memory); }

  SAP_EndPoint* Min[3];
  SAP_EndPoint* Max[3];
};

// ICE's SweepAndPrune (OPC_SweepAndPrune.cpp), made by the broad phase
class SweepAndPrune : public IceCore::Allocateable {
public:
    SweepAndPrune();

  SAP_PairData mPairs;
  udword mNbObjects;
  SAP_Box* mBoxes;
  SAP_EndPoint* mList[3];
};

// ---- the scene's queries on the broad phase's pruning engine: the overlaps, the cull, the ray casts ----

#include "physx/NxToIce.h"

#include "physx/OpcodeCollider.h"

#include "physx/OpcodeBoxPruning.h"

// ICE's Pairs: a Container of id pairs
class Pairs : public IceCore::Container {
public:
    udword GetNbPairs() const { return GetNbEntries() >> 1; }
    const udword* GetPair(udword i) const { return &GetEntries()[i + i]; }
};

// ICE's test of a box against a sweep and prune box's end points (its own form: the box through GetMin / GetMax)
static inline BOOL Intersect(const IceMaths::AABB& a, const SAP_Box& b)
{
    if (b.Max[0]->Value < a.GetMin(0) || a.GetMax(0) < b.Min[0]->Value || b.Max[1]->Value < a.GetMin(1) ||
        a.GetMax(1) < b.Min[1]->Value || b.Max[2]->Value < a.GetMin(2) || a.GetMax(2) < b.Min[2]->Value) {
        return FALSE;
    }
    return TRUE;
}

extern "C" bool sapIsShapePairFiltered(Shape* shape0, Shape* shape1, Scene* scene);

// the lists empty
extern "C" SAP_PairData* __ct__12SAP_PairDataFv(SAP_PairData* self)
{
    self->mNbElements = 0;
    self->mNbUsedElements = 0;
    self->mElementPool = 0;
    self->mFirstFree = 0;
    self->mNbObjects = 0;
    self->mArray = 0;
    return self;
}

// the destructor (Release, then ICE's allocator under the flag)
extern "C" SAP_PairData* __dt__12SAP_PairDataFv(SAP_PairData* self, int flag)
{
    if (self) {
        sapPairDataRelease(self);
        if (flag > 0) {
            GetAllocator()->free(self);
        }
    }
    return self;
}

// ICE's Release: the counts cleared, the pool deleted and the chains freed
extern "C" void sapPairDataRelease(SAP_PairData* self)
{
    self->mNbElements = 0;
    self->mNbUsedElements = 0;
    self->mNbObjects = 0;
    if (self->mElementPool) {
        delete[] self->mElementPool;
        self->mElementPool = 0;
    }
    if (self->mArray) {
        GetAllocator()->free(self->mArray);
        self->mArray = 0;
    }
}

SAP_Element::~SAP_Element()
{
}

// the chains for count first ids allocated and cleared (the old lists released first)
extern "C" bool Init__12SAP_PairDataFUi(SAP_PairData* self, u32 count)
{
    sapPairDataRelease(self);
    if (!count) {
        return false;
    }
    self->mArray = (SAP_Element**)GetAllocator()->malloc(count * sizeof(SAP_Element*), (IceCore::MemoryType)0x3F);
    if (!self->mArray) {
        return false;
    }
    memset(self->mArray, 0, count * sizeof(SAP_Element*));
    self->mNbObjects = count;
    return true;
}

// ICE's GetFreeElem: an element (the free list's first, else the pool's next, the pool doubled first when it is
// full: every pointer into it moved by the pool's move, which remap gets) holding id and next
extern "C" SAP_Element* GetFreeElem__12SAP_PairDataFUiP11SAP_ElementPUl(SAP_PairData* self, u32 id, SAP_Element* next, u32* remap)
{
    if (remap) {
        *remap = 0;
    }
    SAP_Element* element;
    if (self->mFirstFree) {
        element = self->mFirstFree;
        self->mFirstFree = self->mFirstFree->mNext;
    } else {
        if (self->mNbUsedElements == self->mNbElements) {
            self->mNbElements = self->mNbElements ? (self->mNbElements << 1) : 2;
            SAP_Element* pool = new ((IceCore::MemoryType)0x21) SAP_Element[self->mNbElements];
            if (self->mNbUsedElements) {
                memcpy(pool, self->mElementPool, self->mNbUsedElements * sizeof(SAP_Element));
            }
            {
                u32 delta = (u32)pool - (u32)self->mElementPool;
                for (u32 i = 0; i < self->mNbUsedElements; i++) {
                    sapRemap(pool[i].mNext, delta);
                }
                for (u32 i = 0; i < self->mNbObjects; i++) {
                    sapRemap(self->mArray[i], delta);
                }
                sapRemap(self->mFirstFree, delta);
                sapRemap(next, delta);
                if (remap) {
                    *remap = delta;
                }
            }
            if (self->mElementPool) {
                delete[] self->mElementPool;
                self->mElementPool = 0;
            }
            self->mElementPool = pool;
        }
        element = &self->mElementPool[self->mNbUsedElements++];
    }
    element->mID = id;
    element->mNext = next;
    return element;
}

SAP_Element::SAP_Element()
{
}

// a pair added in its first id's chain (kept sorted; the chain's pointer moved by the pool's remap)
extern "C" void AddPair__12SAP_PairDataFUiUi(SAP_PairData* self, u32 id0, u32 id1)
{
    sapSortIds(id0, id1);
    if (id0 >= self->mNbObjects) {
        return;
    }
    SAP_Element* current = self->mArray[id0];
    if (!current) {
        self->mArray[id0] = GetFreeElem__12SAP_PairDataFUiP11SAP_ElementPUl(self, id1, 0, 0);
    } else if (current->mID > id1) {
        self->mArray[id0] = GetFreeElem__12SAP_PairDataFUiP11SAP_ElementPUl(self, id1, current, 0);
    } else {
        while (current->mNext) {
            if (current->mNext->mID > id1) {
                break;
            }
            current = current->mNext;
        }
        if (current->mID == id1) {
            return;
        }
        u32 delta;
        SAP_Element* element = GetFreeElem__12SAP_PairDataFUiP11SAP_ElementPUl(self, id1, current->mNext, &delta);
        if (delta && current) {
            current = (SAP_Element*)((u32)current + delta);
        }
        current->mNext = element;
    }
}

// a pair removed from its first id's chain, the element onto the free list
extern "C" void RemovePair__12SAP_PairDataFUiUi(SAP_PairData* self, u32 id0, u32 id1)
{
    sapSortIds(id0, id1);
    if (id0 >= self->mNbObjects) {
        return;
    }
    SAP_Element* current = self->mArray[id0];
    if (!current) {
        return;
    }
    if (current->mID == id1) {
        self->mArray[id0] = current->mNext;
        current->mNext = self->mFirstFree;
        self->mFirstFree = current;
    } else {
        while (current->mNext) {
            if (current->mNext->mID > id1) {
                return;
            }
            if (current->mNext->mID == id1) {
                SAP_Element* next = current->mNext;
                current->mNext = next->mNext;
                next->mNext = self->mFirstFree;
                self->mFirstFree = next;
                return;
            }
            current = current->mNext;
        }
    }
}

// the sweep and prune's pairs: a pair of two pruned shapes that passes gets its table entry (made by
// the near phase core once) appended to the core's list (a full one is emptied first); a pair with one of the
// broad phase's own boxes goes to onRawPair
extern "C" void DumpPairs__12SAP_PairDataCFPv(SAP_PairData* self, sPxSAPPairContext* context)
{
    const sPxSAPPrunedObjects* infos = context->infos;
    PairManager* table = context->table;
    NPhaseCore* nphase = context->nphase;
    for (u32 i = 0; i < self->mNbObjects; i++) {
        for (SAP_Element* element = self->mArray[i]; element; element = element->mNext) {
            u32 id0 = i;
            u32 id1 = element->mID;
            if (id0 > id1) {
                u32 tmp = id1;
                id1 = id0;
                id0 = tmp;
            }
            Shape* shape0;
            sapShape(infos, id0, shape0);
            if (id1 >= infos->nbTotal) {
                onRawPair__10BroadPhaseFUiP5Shape(&context->scene->mBroadPhase, id1 - infos->nbTotal, shape0);
            } else {
                Shape* shape1;
                sapShape(infos, id1, shape1);
                if (!sapIsShapePairFiltered(shape0, shape1, context->scene)) {
                    sPxPairManagerEntry* entry =
                        PxIdPairTableInsert(table, shape0->mId & 0xFFFF, shape1->mId & 0xFFFF, 0, 0);
                    if (!entry->mValue) {
                        entry->mValue = (u32)nphase->insertPair(*shape0, *shape1);
                    }
                    u32 value = entry->mValue;
                    if (nphase->mTouchBuffCount >= nphase->mTouchBuffCapacity) {
                        nphase->flushTouchBuff();
                    }
                    ((u32*)nphase->mpTouchBuff)[nphase->mTouchBuffCount] = value;
                    nphase->mTouchBuffCount++;
                }
            }
        }
    }
}

SweepAndPrune::SweepAndPrune()
{
    __ct__12SAP_PairDataFv(&mPairs);
    mNbObjects = 0;
    mBoxes = 0;
    mList[0] = mList[1] = mList[2] = 0;
}

// the destructor: the boxes and the three axes' end points deleted, the pairs destroyed, ICE's allocator under
// the flag
extern "C" SweepAndPrune* __dt__13SweepAndPruneFv(SweepAndPrune* self, int flag)
{
    if (self) {
        if (self->mBoxes) {
            delete[] self->mBoxes;
            self->mBoxes = 0;
        }
        for (udword i = 0; i < 3; i++) {
            if (self->mList[i]) {
                delete[] self->mList[i];
                self->mList[i] = 0;
            }
        }
        __dt__12SAP_PairDataFv(&self->mPairs, -1);
        if (flag > 0) {
            GetAllocator()->free(self);
        }
    }
    return self;
}

// the pairs' walk
extern "C" void GetPairs__13SweepAndPruneCFPv(SAP_PairData* self, sPxSAPPairContext* context)
{
    DumpPairs__12SAP_PairDataCFPv(self, context);
}

// ICE's SweepAndPrune::Init: per axis, the boxes' end points sorted (RadixSort) and linked into a list, each box
// pointed at its two; then the starting pairs from a complete box pruning (axes x, z, y), each overlapping pair added
// when either of its objects is flagged (all when there are no flags)
extern "C" bool Init__13SweepAndPruneFUiPPCQ28IceMaths4AABBPCb(SweepAndPrune* self, udword nbObjects, const IceMaths::AABB** boxes, const u8* flags)
{
    if (!nbObjects || !boxes) {
        return false;
    }
    self->mNbObjects = nbObjects;
    if (self->mBoxes) {
        delete[] self->mBoxes;
        self->mBoxes = 0;
    }
    self->mBoxes = new ((IceCore::MemoryType)0x22) SAP_Box[nbObjects];
    f32* data = (f32*)GetAllocator()->malloc(nbObjects * (2 * sizeof(f32)), (IceCore::MemoryType)0);
    for (udword axis = 0; axis < 3; axis++) {
        if (self->mList[axis]) {
            delete[] self->mList[axis];
            self->mList[axis] = 0;
        }
        self->mList[axis] = new ((IceCore::MemoryType)0x23) SAP_EndPoint[nbObjects * 2];
        for (udword i = 0; i < nbObjects; i++) {
            data[i * 2 + 0] = *(&boxes[i]->mMin.x + axis);
            data[i * 2 + 1] = *(&boxes[i]->mMax.x + axis);
        }
        IceCore::RadixSort sorter;
        const udword* sorted = sorter.Sort(data, nbObjects * 2).mRanks;
        SAP_EndPoint* previousEndPoint = 0;
        for (udword i = 0; i < nbObjects * 2; i++) {
            udword sortedIndex = *sorted++;
            f32 sortedCoord = data[sortedIndex];
            udword boxIndex = sortedIndex >> 1;
            SAP_EndPoint* currentEndPoint = &self->mList[axis][sortedIndex];
            currentEndPoint->Previous = previousEndPoint;
            currentEndPoint->Next = 0;
            if (previousEndPoint) {
                previousEndPoint->Next = currentEndPoint;
            }
            currentEndPoint->Value = sortedCoord;
            currentEndPoint->Data = (boxIndex << 1) | (sortedIndex & 1);
            if (currentEndPoint->Data & 1) {
                self->mBoxes[boxIndex].Max[axis] = currentEndPoint;
            } else {
                self->mBoxes[boxIndex].Min[axis] = currentEndPoint;
            }
            previousEndPoint = currentEndPoint;
        }
    }
    Init__12SAP_PairDataFUi(&self->mPairs, nbObjects);
    {
        Pairs pairs;
        Opcode::Axes axes;
        axes.mAxis0 = 0;
        axes.mAxis1 = 2;
        axes.mAxis2 = 1;
        Opcode::CompleteBoxPruning(nbObjects, boxes, pairs, axes);
        for (udword i = 0; i < pairs.GetNbPairs(); i++) {
            const udword* pair = pairs.GetPair(i);
            udword id0 = pair[0];
            udword id1 = pair[1];
            if (id0 != id1 && boxes[id0]->Intersect(*boxes[id1])) {
                udword flag0 = flags ? flags[id0] : 1;
                udword flag1 = flags ? flags[id1] : 1;
                if (flag0 || flag1) {
                    AddPair__12SAP_PairDataFUiUi(&self->mPairs, id0, id1);
                }
            }
        }
    }
    if (data) {
        GetAllocator()->free(data);
    }
    return true;
}

// ICE's SweepAndPrune::UpdateObject: per axis, the box's min and max end points moved to their new values along
// the sorted list; a min passing a max to the left (or a max passing a min to the right) starts an overlap, the other way
// ends one
extern "C" bool UpdateObject__13SweepAndPruneFUiRCQ28IceMaths4AABB(SweepAndPrune* self, udword i, const IceMaths::AABB& box)
{
    for (udword axis = 0; axis < 3; axis++) {
        {
            SAP_EndPoint* const currentMin = self->mBoxes[i].Min[axis];
            const f32 limit = *(&box.mMin.x + axis);
            if (limit == currentMin->Value) {
            } else if (limit < currentMin->Value) {
                currentMin->Value = limit;
                const udword id0 = currentMin->GetBoxID();
                SAP_EndPoint* newPos = currentMin;
                SAP_EndPoint* tmp;
                while ((tmp = newPos->Previous) && tmp->Value > limit) {
                    newPos = tmp;
                    if (newPos->IsMax()) {
                        const udword id1 = newPos->GetBoxID();
                        if (id0 != id1 && Intersect(box, self->mBoxes[id1])) {
                            AddPair__12SAP_PairDataFUiUi(&self->mPairs, id0, id1);
                        }
                    }
                }
                currentMin->InsertBefore(newPos);
            } else {
                currentMin->Value = limit;
                const udword id0 = currentMin->GetBoxID();
                SAP_EndPoint* newPos = currentMin;
                SAP_EndPoint* tmp;
                while ((tmp = newPos->Next) && tmp->Value < limit) {
                    newPos = tmp;
                    if (newPos->IsMax()) {
                        const udword id1 = newPos->GetBoxID();
                        if (id0 != id1) {
                            RemovePair__12SAP_PairDataFUiUi(&self->mPairs, id0, id1);
                        }
                    }
                }
                currentMin->InsertAfter(newPos);
            }
        }
        {
            SAP_EndPoint* const currentMax = self->mBoxes[i].Max[axis];
            const f32 limit = *(&box.mMax.x + axis);
            if (limit == currentMax->Value) {
            } else if (limit > currentMax->Value) {
                currentMax->Value = limit;
                const udword id0 = currentMax->GetBoxID();
                SAP_EndPoint* newPos = currentMax;
                SAP_EndPoint* tmp;
                while ((tmp = newPos->Next) && tmp->Value < limit) {
                    newPos = tmp;
                    if (!newPos->IsMax()) {
                        const udword id1 = newPos->GetBoxID();
                        if (id0 != id1 && Intersect(box, self->mBoxes[id1])) {
                            AddPair__12SAP_PairDataFUiUi(&self->mPairs, id0, id1);
                        }
                    }
                }
                currentMax->InsertAfter(newPos);
            } else {
                currentMax->Value = limit;
                const udword id0 = currentMax->GetBoxID();
                SAP_EndPoint* newPos = currentMax;
                SAP_EndPoint* tmp;
                while ((tmp = newPos->Previous) && tmp->Value > limit) {
                    newPos = tmp;
                    if (!newPos->IsMax()) {
                        const udword id1 = newPos->GetBoxID();
                        if (id0 != id1) {
                            RemovePair__12SAP_PairDataFUiUi(&self->mPairs, id0, id1);
                        }
                    }
                }
                currentMax->InsertBefore(newPos);
            }
        }
    }
    return true;
}
