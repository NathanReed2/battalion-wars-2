// CollisionMap.cpp: the trigger pairs and the collision map.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// copy with the end bound first, through its own pointer
template <class T>
static inline void copyBack(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

template <class T>
static inline void destroy(T* first, T* last)
{
    while (first != last) {
        first->~T();
        first++;
    }
}

// append's form with the size and capacity through NxArray's members
template <class T, class A>
static inline void growSized(NxArray<T, A>& array, u32 capacity)
{
    if (array.capacity() < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyBack(block, array.mEnd, array.mBegin);
        destroy(array.mBegin, array.mEnd);
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = block + capacity;
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void appendSized(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        growSized(array, (array.size() + 1) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}

template <class T, class A>
static inline void replaceWithLast(NxArray<T, A>& array, u32 index)
{
    if (index != (u32)(array.mEnd - array.mBegin) - 1) {
        array.mBegin[index] = array.mEnd[-1];
    }
    array.mEnd--;
}

extern "C" void* memset(void* dst, int c, u32 n);

typedef void (*PxPairContact)(Shape* a, Shape* b, void* c, void* d);
typedef int (*PxPairOverlap)(Shape* a, Shape* b, void* d);

// The near phase's pair list (the context's pair array)
struct sNearPairsCtx {
    u8 pad[0x2C];
    NxArray<sPxTriggerShapePair> pairs;
};
static inline void listPair(void* d, Shape* first, Shape* second)
{
    sPxTriggerShapePair pair;
    pair.mpTriggerShape = (u32)first;
    pair.mpOtherShape = (u32)second;
    appendSized(((sNearPairsCtx*)d)->pairs, pair);
}

enum PxPairEventType { kPairStart = 1, kPairEnd = 2, kPairTouch = 4 };

// A pair event of the near phase: the two shapes and the notify flag (1 start, 2 end, 4 touch)
struct sPxPairEvent {
  Shape* mpTriggerShape;
  Shape* mpOtherShape;
  PxPairEventType meEventType;

    sPxPairEvent(Shape* a, Shape* b, PxPairEventType type)
        : mpTriggerShape(a)
        , mpOtherShape(b)
        , meEventType(type)
    {
    }
};

class NPhaseContext;
typedef int (*PxPairTest)(Shape* a, Shape* b, NPhaseContext* context);

// The power of two above x (all the bits below its highest set, plus one)
static inline u32 nextPowerOfTwo(u32 x)
{
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

// A run of words set to one value (ICE's StoreDwords)
static inline void storeDwords(u32* dest, u32 nb, u32 value)
{
    while (nb--) {
        *dest++ = value;
    }
}

// A shape pair's hash: the two shapes' ids in one word, Thomas Wang's 32-bit mix
static inline u32 pairHash(Shape* a, Shape* b)
{
    int key = (a->mId & 0xFFFF) | (b->mId << 16);
    key += ~(key << 15);
    key ^= key >> 10;
    key += key << 3;
    key ^= key >> 6;
    key += ~(key << 11);
    key ^= key >> 16;
    return key;
}

static inline bool pairDiffers(sPxTriggerShapePair& pair, sPxTriggerShapePair& other)
{
    return pair.mpTriggerShape != other.mpTriggerShape || pair.mpOtherShape != other.mpOtherShape;
}

extern "C" void contactBoxBoxICE(BoxShape* a, BoxShape* b, NearPhasePairCache* cache);
extern "C" bool triggerBoxCapsule(BoxShape* boxShape, CapsuleShapeCore* capsule);
extern "C" void contactBoxCapsule(BoxShape* box, Shape* shape, NearPhasePairCache* cache, void* context);
extern "C" void shapePairCollide(CollisionMap* self, Shape* a, Shape* b, void* c, void* d);
extern "C" void triggerPairsUpdate(CollisionMap* self, TriggerPairs* pairs, NxArray<sPxPairEvent>* events, NPhaseContext* context);
extern "C" bool triggerBoxBox(BoxShape* a, BoxShape* b);
extern "C" void purge__12TriggerPairsFP5Shape(void* object, u32 id);
extern "C" void update__12CollisionMapFb();
extern "C" void doCCDMotion__12CollisionMapCFPC5ShapePC5ShapeR5Scene();
extern "C" CollisionMap* __ct__12CollisionMapFv(CollisionMap* self);
extern "C" CollisionMap* __dt__12CollisionMapFv(CollisionMap* self, int flag);

// the SDK's NX_Swap (Foundation Nx.h)
template <class Type> inline void NX_Swap(Type& a, Type& b)
{
    const Type c = a;
    a = b;
    b = c;
}

// ---- the SDK object's (gCollisionMap) constructor and destructor ----

extern "C" const void* __vt__12CollisionMap[]; // the SDK object's table

// the constructor (the arrays empty, the pointers to them)
TriggerPairs::TriggerPairs()
{
    NxArray<sPxTriggerShapePair>* current = &mPairsA;
    NxArray<sPxTriggerShapePair>* other = &mPairsB;
    mpPreviousPairs = current;
    mpCurrentPairs = other;
    mpPreviousPairs = current;
    mpCurrentPairs = other;
}

// the destructor (the arrays')
TriggerPairs::~TriggerPairs() {}

// every pair of the current list with the id removed (the last moved into its place)
extern "C" void purge__12TriggerPairsFP5Shape(void* object, u32 id)
{
    TriggerPairs* self = (TriggerPairs*)object;
    u32 count = self->mpPreviousPairs->size();
    sPxTriggerShapePair* pairs = self->mpPreviousPairs->mBegin;
    for (u32 i = 0; i != count;) {
        const sPxTriggerShapePair& pair = pairs[i];
        if (pair.mpTriggerShape == id || pair.mpOtherShape == id) {
            self->mpPreviousPairs->replaceWithLast(i);
            count--;
        } else {
            i++;
        }
    }
}

// the SDK object's constructor: the table pointer, then its two [10][10] tables by the shapes' types (0 plane,
// 1 sphere, 2 box, 3 capsule, 6 mesh, 7 height field, 9 compound) cleared and filled: the contact functions, then the
// overlap tests
extern "C" CollisionMap* __ct__12CollisionMapFv(CollisionMap* self)
{
    *(const void**)self = __vt__12CollisionMap;
    memset(self->mContactFunctions, 0, sizeof(self->mContactFunctions));
    self->mContactFunctions[0][1] = (void*)contactPlaneSphere;
    self->mContactFunctions[0][2] = (void*)contactPlaneBox;
    self->mContactFunctions[0][3] = (void*)contactPlaneCapsule;
    self->mContactFunctions[0][9] = (void*)contactPlaneCompound;
    self->mContactFunctions[1][1] = (void*)contactSphereSphere;
    self->mContactFunctions[1][2] = (void*)contactSphereBox;
    self->mContactFunctions[1][3] = (void*)contactSphereCapsule;
    self->mContactFunctions[1][7] = (void*)contactSphereHeightField;
    self->mContactFunctions[1][9] = (void*)contactSphereCompound;
    self->mContactFunctions[2][2] = (void*)contactBoxBoxICE;
    self->mContactFunctions[2][3] = (void*)contactBoxCapsule;
    self->mContactFunctions[2][7] = (void*)contactBoxHeightField;
    self->mContactFunctions[2][9] = (void*)contactBoxCompound;
    self->mContactFunctions[3][3] = (void*)contactCapsuleCapsule;
    self->mContactFunctions[3][7] = (void*)contactCapsuleHeightField;
    self->mContactFunctions[3][9] = (void*)contactCapsuleCompound;
    self->mContactFunctions[7][9] = (void*)contactHeightFieldCompound;
    self->mContactFunctions[9][9] = (void*)contactCompoundCompound;
    memset(self->mOverlapTests, 0, sizeof(self->mOverlapTests));
    self->mOverlapTests[0][1] = (void*)triggerPlaneSphere;
    self->mOverlapTests[0][2] = (void*)triggerPlaneBox;
    self->mOverlapTests[0][3] = (void*)triggerPlaneCapsule;
    self->mOverlapTests[0][9] = (void*)triggerPlaneCompound;
    self->mOverlapTests[1][1] = (void*)triggerSphereSphere;
    self->mOverlapTests[1][2] = (void*)triggerSphereBox;
    self->mOverlapTests[1][3] = (void*)triggerSphereCapsule;
    self->mOverlapTests[1][7] = (void*)triggerSphereHeightField;
    self->mOverlapTests[1][9] = (void*)triggerSphereCompound;
    self->mOverlapTests[2][2] = (void*)triggerBoxBox;
    self->mOverlapTests[2][3] = (void*)triggerBoxCapsule;
    self->mOverlapTests[2][7] = (void*)triggerBoxHeightField;
    self->mOverlapTests[2][9] = (void*)triggerBoxCompound;
    self->mOverlapTests[3][3] = (void*)triggerCapsuleCapsule;
    self->mOverlapTests[3][7] = (void*)triggerCapsuleHeightField;
    self->mOverlapTests[3][9] = (void*)triggerCapsuleCompound;
    self->mOverlapTests[6][9] = (void*)triggerMeshCompound;
    self->mOverlapTests[7][9] = (void*)triggerHeightFieldCompound;
    return self;
}

// empty
extern "C" void update__12CollisionMapFb() {}

// the SDK object's deleting destructor (the SDK allocator's free under the flag)
extern "C" CollisionMap* __dt__12CollisionMapFv(CollisionMap* self, int flag)
{
    if (self && flag > 0) {
        gPxAllocator->free(self);
    }
    return self;
}
extern "C" void doCCDMotion__12CollisionMapCFPC5ShapePC5ShapeR5Scene() {}

// a broad-phase pair to the near phase: the shapes ordered by type (the lower first). Neither with
// flags & 7: the SDK object's contact function for the two types. Otherwise (both with flags only under parameter 0x36)
// its overlap test; overlapping, the pair goes on the context's list (the shape with flags & 7 first), or for a group
// (type 9) each child that passes the filter and its own overlap test
extern "C" void shapePairCollide(CollisionMap* self, Shape* a, Shape* b, void* c, void* d)
{
    NxShapeType typeB = b->getType();
    NxShapeType typeA = a->getType();
    if (typeA > typeB) {
        Shape* t = a;
        a = b;
        b = t;
    }
    if ((a->mShapeFlags & 7) || (b->mShapeFlags & 7)) {
        if (!(a->mShapeFlags & 7) || !(b->mShapeFlags & 7) ||
            ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_PARAM_36) != 0.0f) {
        PxPairOverlap test = (PxPairOverlap)self->overlapFor(a, b);
        if (test && test(a, b, d)) {
            if (b->mShapeFlags & 7) {
                Shape* t = a;
                a = b;
                b = t;
            }
            Shape* first = a;
            Shape* second = b;
            if (second->mType == NX_SHAPE_COMPOUND) {
                int count = second->getNbShapes();
                Shape** children = ((CompoundShapeCore*)second)->mChildren.mBegin;
                while (count--) {
                    Shape* child = *children++;
                    if (needContacts__13NPhaseContextFRC5ShapeRC5Shape(d, first, child)) {
                        Shape* childLo = first;
                        Shape* childHi = child;
                        NxShapeType typeHi = childHi->getType();
                        NxShapeType typeLo = childLo->getType();
                        if (typeLo > typeHi) {
                            Shape* t = childLo;
                            childLo = childHi;
                            childHi = t;
                        }
                        PxPairOverlap childTest = (PxPairOverlap)self->overlapFor(childLo, childHi);
                        if (childTest && childTest(childLo, childHi, d)) {
                            if (childHi->mShapeFlags & 7) {
                                Shape* t = childLo;
                                childLo = childHi;
                                childHi = t;
                            }
                            listPair(d, childLo, childHi);
                        }
                    }
                }
            } else {
                listPair(d, first, second);
            }
        }
        }
    } else {
        PxPairContact contact = (PxPairContact)self->contactFor(a, b);
        if (contact) {
            contact(a, b, c, d);
        }
    }
}

// the trigger pair lists brought up to date: the previous list's pairs hashed (a table of the next power of two on the
// stack); each pair of the current list found there is marked kept (touch event under flag 4), else is new (start event
// under flag 1); each previous pair not kept is tested again through the SDK object's table by the shapes' types:
// still touching, it goes on to the current list (the shape with flags & 7 first; touch event under flag 4), else an end
// event under flag 2; then the lists change places and the old one is emptied
// (NPhaseCoreSingle::updateTriggerCallbackBuffer's worker: the flags are the SDK's NX_TRIGGER_ON_ENTER / LEAVE / STAY)
extern "C" void triggerPairsUpdate(CollisionMap* self, TriggerPairs* pairs, NxArray<sPxPairEvent>* events,
                            NPhaseContext* context)
{
    u32 count;
    sPxTriggerShapePair* previous = pairs->mpPreviousPairs->mBegin;
    count = pairs->mpPreviousPairs->size();
    u32 tableSize = nextPowerOfTwo(count);
    u32* table = (u32*)__alloca(tableSize * sizeof(u32));
    storeDwords(table, tableSize, 0xFFFFFFFF);
    u32* next = (u32*)__alloca(count * sizeof(u32));
    u32 mask = tableSize - 1;
    for (u32 i = 0; i < count; i++) {
        u32 h = pairHash((Shape*)previous[i].mpTriggerShape, (Shape*)previous[i].mpOtherShape) & mask;
        next[i] = table[h];
        table[h] = i;
    }

    int currentCount;
    sPxTriggerShapePair* current;
    current = pairs->mpCurrentPairs->mBegin;
    currentCount = pairs->mpCurrentPairs->size();
    u8* kept = (u8*)__alloca(count);
    memset(kept, 0, count);
    while (currentCount--) {
        u32 i = table[pairHash((Shape*)current->mpTriggerShape, (Shape*)current->mpOtherShape) & mask];
        while (i != 0xFFFFFFFF && pairDiffers(previous[i], *current)) {
            i = next[i];
        }
        if (i == 0xFFFFFFFF) {
            if (((Shape*)current->mpTriggerShape)->mShapeFlags & 1) {
                events->pushBack(sPxPairEvent((Shape*)current->mpTriggerShape, (Shape*)current->mpOtherShape, kPairStart));
            }
        } else {
            kept[i] = 1;
            if (((Shape*)current->mpTriggerShape)->mShapeFlags & 4) {
                events->pushBack(sPxPairEvent((Shape*)current->mpTriggerShape, (Shape*)current->mpOtherShape, kPairTouch));
            }
        }
        current++;
    }

    while (count--) {
        if (*kept++ == 0) {
            bool lost = true;
            Shape* lo = (Shape*)previous->mpTriggerShape;
            Shape* hi = (Shape*)previous->mpOtherShape;
            if (lo->mType > hi->mType) {
                Shape* t = lo;
                lo = hi;
                hi = t;
            }
            PxPairTest test = (PxPairTest)self->overlapFor(lo, hi);
            if (test && test(lo, hi, context)) {
                if (hi->mShapeFlags & 7) {
                    Shape* t = lo;
                    lo = hi;
                    hi = t;
                }
                sPxTriggerShapePair touching;
                touching.mpTriggerShape = (u32)lo;
                touching.mpOtherShape = (u32)hi;
                pairs->mpCurrentPairs->pushBack(touching);
                if (lo->mShapeFlags & 4) {
                    events->pushBack(sPxPairEvent(lo, hi, kPairTouch));
                }
                lost = false;
            }
            if (lost && (((Shape*)previous->mpTriggerShape)->mShapeFlags & 2)) {
                events->pushBack(sPxPairEvent((Shape*)previous->mpTriggerShape, (Shape*)previous->mpOtherShape, kPairEnd));
            }
        }
        previous++;
    }

    // the lists swapped, the old one emptied (its pairs' destructors are empty)
    NX_Swap(pairs->mpPreviousPairs, pairs->mpCurrentPairs);
    clear(*pairs->mpCurrentPairs);
}

// the collision map's vtable
extern "C" const void* __vt__12CollisionMap[] = {
    0, 0, (void*)__dt__12CollisionMapFv, 0,
};
