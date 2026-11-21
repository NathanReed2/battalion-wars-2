// The game's pools and per-frame drawable lists: the file's globals (profile rows, drawable lists, fixed and grow pool lists)
// with its static initialiser, the pool set-up and shutdown of cGame, the pool visitors, and after the
// __sinit the pool lists' own code.

// The pools' externs (cPathObjectPool.h, cGridBlockerPool.h) are not included.
#include "game/cObject.h"
#include "game/cAnimatedModel.h"
#include "game/cDestroyableObject.h"
#include "game/cFixedPoolLists.h"
#include "game/cGrowPoolLists.h"
#include "game/pool_visit.h"
#include "game/cMemTag.h"
#include "game/cReflect.h"
#include "game/cUnit.h"
#include "game/cCullList.h"
#include "game/cUpdateVisitor.h"
// The element and visitor classes
#include "game/cPoolListEntry.h"
#pragma sym on
#include "game/cWorldObjectPoolEntry.h"
#pragma sym off
#pragma sym on
#include "game/cPoolDeleteVisitor.h"
#pragma sym off
#include "game/cGridBlockerPoolEntry.h"
#include "game/cInstallationPoolEntry.h"
#include "game/cPathObjectPoolEntry.h"
#include "game/cSceneryClusterPoolEntry.h"
#pragma sym on
#include "game/cCameraPoolEntry.h"
#pragma sym off
#include "game/cPostPhysicsUpdateVisitor.h"
#include "game/cCullListVisitor.h"
#include "game/cDistanceSortVisitor.h"
#include "game/cFrustum.h"
#include "game/cBucketSortQueue.h"
#include "game/cWorldObject.h"
#include "game/sLockedCache.h"
#include "game/sStatRow.h"
#include "game/net/libc.h"
#include "revolution/OS.h"
#include "game/net/placement_new.h"
#include "game/sHeapArena.h"

#include "game/cPoolListRegistry.h"
#include "game/cRenderTarget.h"

extern int gCurrentMemoryFrame;                        // 1 or 2 while a level is being set up
extern cMemTag gGameTag;                    // the game's heap tag
extern cMemTag gLevelTag;                    // the level's tag (cGame allocates the world with it)

inline cPoolListRegistry::cPoolListRegistry(cMemTag* tag) {
    mRing.mpEnd = mRing.mpBegin = 0;
    mRing.mUsed.mpPrev = mRing.mUsed.mpNext = 0;
    mRing.mUsed.mpOwner = 0;
    mRing.mUsed.mSize = 0;
    mRing.mFree.mpPrev = mRing.mFree.mpNext = 0;
    mRing.mFree.mpOwner = 0;
    mRing.mFree.mSize = 0;
    mTotal = 0;
    mCount = 0;
    mpTag = tag;
    mHeapId = 0;
    mRing.mFree.mpNext = &mRing.mFree;
    mRing.mFree.mpPrev = &mRing.mFree;
    mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mUsed.mpPrev = &mRing.mUsed;
    mRing.mpEnd = mRing.mpBegin = &mRing.mFree;
}

// ---- globals ----

// 11 rows of profile samples
sStatRow gFrameStatRows[11];

// the lists of drawables: the first two take what the first group of pools gives, the others the second group's
cCullList gCullListFirstA;
cCullList gCullListFirstB;
cCullList gCullListSecondA;
cCullList gCullListSecondB;

cDebrisPoolList gDebrisPoolList;
cProjectilePoolList gProjectilePoolList;
cFlameProjectilePoolList gFlameProjectilePoolList;
cExplosionPoolList gExplosionPoolList;
cPickupPoolList gPickupPoolList;
cUnitGroupPoolList gUnitGroupPoolList;
cScriptedEffectPoolList gScriptedEffectPoolList;

cWorldObjectPoolList gWorldObjectPoolList(&gLevelTag);
cUpdateHandlePoolList gUpdateHandlePoolList(&gLevelTag);
cUnitPoolList gUnitPoolList(&gLevelTag);
cGridBlockerPoolList gGridBlockerPoolList(&gLevelTag);
cCameraPoolList gCameraPoolList(&gLevelTag);
cWaypointPoolList gWaypointPoolList(&gLevelTag);
cPathObjectPoolList gPathObjectPoolList(&gLevelTag);
cMapZonePoolList gMapZonePoolList(&gLevelTag);
cDamageZonePoolList gDamageZonePoolList(&gLevelTag);
cCoastZonePoolList gCoastZonePoolList(&gLevelTag);
cNogoHintZonePoolList gNogoHintZonePoolList(&gLevelTag);
cSceneryClusterPoolList gSceneryClusterPoolList(&gLevelTag);
cInstallationPoolList gInstallationPoolList(&gLevelTag);
cDestroyablePoolList gDestroyableObjectPoolList(&gLevelTag);
cUpdateHandlePoolList gPausedUpdateHandlePoolList(&gLevelTag);

// the pools to delete or draw, by group
cPoolListRegistry gPoolRegistryAll(&gGameTag);
cPoolListRegistry gPoolGroup1(&gGameTag);
cPoolListRegistry gPoolGroup2(&gGameTag);
cPoolListRegistry gPoolGroup3(&gGameTag);

u8 gCullListsFilling;                                // set while the lists take drawables
cCullList* gOpenCullListA;                     // the two lists the pooled drawables add themselves to
cCullList* gOpenCullListB;

// ---- the lists of drawables ----

cCullList::cCullList() {
    mCount = 0;
    mCapacity = 0;
    mpItems = 0;
}

cCullList::~cCullList() {}

void cCullList::init(int capacity) {
    mpItems = (cRenderableInterface**)heapAlloc(capacity * 4, gCurrentMemoryFrame, 2);
    mCapacity = capacity;
    clear();
}

void cCullList::clear() {
    mCount = 0;
    memset(mpItems, 0, mCapacity * 4);
}

void cCullList::reset() {
    clear();
}

// The frustum test of a model's sphere; a view whose mode is 0 does not see the model.
static inline int seenInView(cAnimatedModel* model, sLockedCache* cache) {
    u32 flags = model->mFlags;
    int view = cache->getView();
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view))) {
        flags = flags >> (view * 2);
        flags &= 3;
        if (!flags) {
            return flags;
        }
        return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
    }
    return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
}

// runs the entries whose model is in view
void cCullList::cull() {
    cRenderableInterface** it;
    u32 count = mCount;
    it = mpItems;
    sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
    for (u32 i = 0; i < count; it++, i++) {
        cRenderableInterface* entry = *it;
        cAnimatedModel* model = entry->getModel();
        if (model) {
            int seen = seenInView(model, cache);
            if (!seen) {
                continue;
            }
            model->mVisibleFlags |= 0x10;
            model->mVisibleCode = seen;
        }
        entry->draw();
    }
}

// ---- cWorldObjectPoolEntry ----

void cWorldObjectPoolEntry::draw() {
    mpTarget->draw();
}

inline void cCullList::add(cRenderableInterface* entry) {
    if (mCount < mCapacity) {
        mpItems[mCount] = entry;
        mCount++;
    }
}

// puts the element's object into the open lists
void cWorldObjectPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    cRenderableInterface* target = mpTarget;
    gOpenCullListA->add(target);
    if (target->drawsReflection()) {
        gOpenCullListB->add(target);
    }
}

// the callback of the queue makes
extern "C" void objectDrawHudMarkerIfUnit(cReflect* object, int) {   // the queue passes (object, arg)
    if (object->isKindOf(&cUnit::sClass)) {
        unitDrawHudMarker((cUnit*)object);
    }
}

// ---- the pools ----

// Clears the 11 rows of profile samples.
static inline void clearStatRows() {
    for (int row = 0; row < 11; row++) {
        for (int i = 0; i < 16; i++) {
            gFrameStatRows[row].mSamples[i] = 0;
        }
        gFrameStatRows[row].mMax = 0;
        gFrameStatRows[row].mAverage = 0;
        gFrameStatRows[row].mSlot = 0;
    }
}

// Makes the nodes of a fixed pool list in a block of the heap and links them all into the free ring (the same code as
// cTroopVoiceMessageQueuePool's constructor,). The element size is the pooled class's.
static inline void createFixedPool(cFixedPoolListBase& pool, int count, u32 elementSize) {
    cMemTag& heap = gGameTag;
    pool.mAlignment = 0x10;
    pool.mElementSize = (sizeof(sPoolNode) + elementSize + pool.mAlignment) & ~pool.mAlignment;
    u32 bytes = count * pool.mElementSize;
    heapAlignTop(pool.mAlignment, heap.mValue, 10);
    char* block = (char*)operator new[](bytes, heap, 0);
    pool.mpNodes = (sPoolNode*)block;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            sPoolNode* next = (sPoolNode*)(block + pool.mElementSize);
            sPoolNode* prev = (sPoolNode*)(block - pool.mElementSize);
            node->mpNext = next;
            node->mpPrev = prev;
            node->mpOwner = &pool;
            node->mSize = elementSize;
        }
        i++;
        block += pool.getElementSize();
    }
    pool.mRing.mFree.mpPrev = node;
    pool.mRing.mFree.mpNext = pool.mpNodes;
    pool.mRing.mFree.mpNext->mpPrev = &pool.mRing.mFree;
    pool.mRing.mFree.mpPrev->mpNext = &pool.mRing.mFree;
    pool.mRing.mUsed.mpNext = &pool.mRing.mUsed;
    pool.mRing.mUsed.mpPrev = &pool.mRing.mUsed;
    pool.mRing.mpBegin = &pool.mRing.mFree;
    pool.mRing.mpEnd = &pool.mRing.mFree;
    pool.mTotal = count;
    pool.mCount = 0;
}

extern "C" void poolsInit() {
    createFixedPool(gDebrisPoolList, 100, 0xF0);
    createFixedPool(gProjectilePoolList, 400, 0x198);
    createFixedPool(gFlameProjectilePoolList, 400, 0x1D0);
    createFixedPool(gExplosionPoolList, 200, 0x1D0);
    createFixedPool(gPickupPoolList, 100, 0x198);
    createFixedPool(gScriptedEffectPoolList, 25, 0xB8);
    createFixedPool(gUnitGroupPoolList, 35, 0x20);
    new (gPoolRegistryAll) cPoolListEntry(&gDebrisPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gProjectilePoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gFlameProjectilePoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gExplosionPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gWorldObjectPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gUpdateHandlePoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gUnitPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gGridBlockerPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gPathObjectPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gMapZonePoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gDamageZonePoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gSceneryClusterPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gCameraPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gPickupPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gScriptedEffectPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gUnitGroupPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gInstallationPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gDestroyableObjectPoolList);
    new (gPoolRegistryAll) cPoolListEntry(&gPausedUpdateHandlePoolList);
    new (gPoolGroup2) cPoolListEntry(&gPathObjectPoolList);
    new (gPoolGroup1) cPoolListEntry(&gWorldObjectPoolList);
    new (gPoolGroup1) cPoolListEntry(&gDebrisPoolList);
    new (gPoolGroup1) cPoolListEntry(&gProjectilePoolList);
    new (gPoolGroup1) cPoolListEntry(&gPickupPoolList);
    new (gPoolGroup1) cPoolListEntry(&gFlameProjectilePoolList);
    new (gPoolGroup1) cPoolListEntry(&gExplosionPoolList);
    new (gPoolGroup3) cPoolListEntry(&gUpdateHandlePoolList);
    new (gPoolGroup3) cPoolListEntry(&gCameraPoolList);
    new (gPoolGroup3) cPoolListEntry(&gDebrisPoolList);
    new (gPoolGroup3) cPoolListEntry(&gProjectilePoolList);
    new (gPoolGroup3) cPoolListEntry(&gFlameProjectilePoolList);
    new (gPoolGroup3) cPoolListEntry(&gExplosionPoolList);
    new (gPoolGroup3) cPoolListEntry(&gPickupPoolList);
    new (gPoolGroup3) cPoolListEntry(&gScriptedEffectPoolList);
    cullListsInit();
    clearStatRows();
}

// ---- the end of a level: delete what the pools hold ----

// Each list is built again in place with the tag it already has.
extern "C" void poolsDeleteAll() {
    cPoolDeleteVisitor deleter;
    visitAll(gPoolRegistryAll, &deleter);                               // its slot 2 tells the 19 registered pools to deleteAll()
    new (&gUnitPoolList) cUnitPoolList(gUnitPoolList.mpTag);
    new (&gGridBlockerPoolList) cGridBlockerPoolList(gGridBlockerPoolList.mpTag);
    new (&gCameraPoolList) cCameraPoolList(gCameraPoolList.mpTag);
    new (&gPathObjectPoolList) cPathObjectPoolList(gPathObjectPoolList.mpTag);
    new (&gWaypointPoolList) cWaypointPoolList(gWaypointPoolList.mpTag);
    new (&gMapZonePoolList) cMapZonePoolList(gMapZonePoolList.mpTag);
    new (&gDamageZonePoolList) cDamageZonePoolList(gDamageZonePoolList.mpTag);
    new (&gCoastZonePoolList) cCoastZonePoolList(gCoastZonePoolList.mpTag);
    new (&gNogoHintZonePoolList) cNogoHintZonePoolList(gNogoHintZonePoolList.mpTag);
    new (&gSceneryClusterPoolList) cSceneryClusterPoolList(gSceneryClusterPoolList.mpTag);
    new (&gInstallationPoolList) cInstallationPoolList(gInstallationPoolList.mpTag);
    new (&gDestroyableObjectPoolList) cDestroyablePoolList(gDestroyableObjectPoolList.mpTag);
    new (&gWorldObjectPoolList) cWorldObjectPoolList(gWorldObjectPoolList.mpTag);
    new (&gUpdateHandlePoolList) cUpdateHandlePoolList(gUpdateHandlePoolList.mpTag);
    new (&gPausedUpdateHandlePoolList) cUpdateHandlePoolList(gPausedUpdateHandlePoolList.mpTag);
    clearStatRows();
    cullListsReset();
    cullListsClear();
}

// ---- the lists of drawables, per frame ----

extern "C" void cullListsClear() {
    gCullListFirstA.clear();
    gCullListFirstB.clear();
    gCullListSecondA.clear();
    gCullListSecondB.clear();
}

extern "C" void cullListsInit() {
    gCullListFirstA.init(0x2000);
    gCullListFirstB.init(0x400);
    gCullListSecondA.init(0x400);
    gCullListSecondB.init(0x100);
}

extern "C" void cullListsReset() {
    gCullListFirstA.reset();
    gCullListFirstB.reset();
    gCullListSecondA.reset();
    gCullListSecondB.reset();
}

extern "C" void cullListsFillFromPools() {
    gCullListsFilling = 1;
    gOpenCullListA = &gCullListFirstA;
    gOpenCullListB = &gCullListFirstB;
    cCullListVisitor firstGroup;
    visitAll(gPoolGroup1, &firstGroup);
    gOpenCullListA = &gCullListSecondA;
    gOpenCullListB = &gCullListSecondB;
    cCullListVisitor secondGroup;
    visitAll(gPoolGroup2, &secondGroup);
    gOpenCullListA = 0;
    gOpenCullListB = 0;
}

extern "C" void cullListsClose() {
    cullListsClear();
    gCullListsFilling = 0;
}

extern "C" void cullListsCullFirst() {
    gCullListFirstA.cull();
}

extern "C" void cullListsCullSecondAndFourth() {
    gCullListSecondB.cull();
    gCullListFirstB.cull();
}

extern "C" void cullListsCullThird() {
    gCullListSecondA.cull();
}

// ---- visitors over the pools ----

extern "C" void poolGroup3UpdateAll() {
    cUpdateVisitor visitor;
    visitAll(gPoolGroup3, &visitor);
}

extern "C" void unitPoolPostPhysicsUpdateAll() {
    cPostPhysicsUpdateVisitor visitor;
    visitAll(gUnitPoolList, &visitor);
}

extern "C" void pausedUpdateHandlesUpdateAll() {
    cUpdateVisitor visitor;
    visitAll(gPausedUpdateHandlePoolList, &visitor);
}

inline cDistanceSortVisitor::cDistanceSortVisitor(cBucketSortQueue* queue) : mpQueue(queue) {}

extern "C" void objectsRunByDistance() {
    cBucketSortQueue* queue = new cBucketSortQueue(1, objectDrawHudMarkerIfUnit, 0x40, 0.0f, 64.0f);
    if (queue) {
        cDistanceSortVisitor visitor(queue);
        cUnitPoolItem* end;
        cUnitPoolItem* it = *poolBegin(gUnitPoolList);
        end = (cUnitPoolItem*)gUnitPoolList.mRing.mpEnd;
        if (!gUnitPoolList.isEmpty()) {
            do {
                cUnitPoolItem* cur = it;
                it = (cUnitPoolItem*)(sPoolRing::nodeOf(cur)->mpNext + 1);
                cur->acceptVisitor(&visitor);
            } while (it != end);
        }
        delete queue;
    }
}

// ---- pooled elements: accept(visitor) hands the visitor the object the element stands for ----

void cCameraPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpOwner);
}

void cSceneryClusterPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpOwner);
}

void cGridBlockerPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpOwner);
}

void cPathObjectPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpOwner);
}

void cInstallationPoolEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpOwner);
}

// the interface's key function
void cUpdatable::postPhysicsUpdate() {}

// forwards slot 67 to the object the element stands for
int cCameraPoolEntry::onUpdate() {
    return ((cWorldObject*)mpOwner)->onUpdate();
}

// ---- visitors ----

// the element registers a pool (cPoolListEntry): its elements are visited too
void cDistanceSortVisitor::visitPoolList(void* element) {
    ((cGrowPoolListBase*)((cPoolListEntry*)element)->mpPool)->forEach(this);
}

// objects between 0.8 and 200 away (the camera distance the object keeps) go into the queue; the weight grows with it
inline void cDistanceSortVisitor::addWeighted(cReflect* object, f32 distance) {
    if (distance < 200.0f && distance > 0.8f) {
        mpQueue->add(object, 64.0f - 1.0f / (0.01953125f * distance), 0);
    }
}

void cDistanceSortVisitor::visit(void* part) {
    cReflect* object = (cReflect*)part;
    if (object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = (cUnit*)part;
        if ((unit->mDrawFlags & 0x800) || (unit->mDrawFlags & 0x1000)) {
            addWeighted(unit, unit->mCameraDistance);
        }
    } else if (object->isKindOf(&cDestroyableObject::sClass)) {
        cDestroyableObject* destroyable = (cDestroyableObject*)part;
        if (destroyable->mNumCoverSlots && objectIsLive(destroyable)) {
            addWeighted(destroyable, destroyable->mCameraDistance);
        }
    }
}

// puts a world object with a model in the open lists
void cCullListVisitor::visit(void* part) {
    cWorldObject* object = (cWorldObject*)part;
    if (object->getModel()) {
        cRenderableInterface* target = object;
        gOpenCullListA->add(target);
        if (target->drawsReflection()) {
            gOpenCullListB->add(target);
        }
    }
}

// as cDistanceSortVisitor::visitPoolList
void cPostPhysicsUpdateVisitor::visitPoolList(void* element) {
    ((cGrowPoolListBase*)((cPoolListEntry*)element)->mpPool)->forEach(this);
}

// virtual 217 of the unit (slotC1 of cUpdatable in cBuildingImp / cUnit)
void cPostPhysicsUpdateVisitor::visit(void* part) {
    ((cUnit*)part)->postPhysicsUpdate();
}

#pragma sym on
#include "game/cPoolListsImpl.h"
