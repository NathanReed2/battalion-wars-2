// The pool lists' code, cPoolListRegistry.cpp's second file: fixed pool lists (cFixedPoolList),
// grow pool lists (cGrowPoolList) and the pooled elements' destructors.
#ifndef GAME_CPOOLLISTSIMPL_H
#define GAME_CPOOLLISTSIMPL_H

#include "game/cEffectHandle.h"
#include "game/cFixedPoolLists.h"
#include "game/cGrowPoolLists.h"
#include "game/cPoolElement.h"
#include "game/cPoolSort.h"
#include "game/sStatRow.h"
#include "game/cPoolListEntry.h"
#include "game/cWorldObjectPoolEntry.h"
#include "game/cPoolDeleteVisitor.h"
#include "game/cPickup.h"
#include "game/cWorldObject.h"
#include "game/cExplosion.h"
#include "game/cProjectile.h"
#include "game/cFlameProjectile.h"
#include "game/cScriptedEffect.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cZonePoolEntry.h"
#include "game/cNogoHintZonePoolEntry.h"
#include "game/cPoolEntry.h"
#include "game/cDestroyableObject.h"
#include "game/cWaypointPoolEntry.h"

// ---- cRenderableInterface's constant slots, an element's accept ----

int cRenderableInterface::drawsReflection() {
    return 0;
}

bool cRenderableInterface::isIndestructible() {
    return false;
}

int cRenderableInterface::getId() {
    return -1;
}

// The pooled elements (their classes belong to other units): this file holds their destructors.
#define POOLED_ELEMENT_DTOR(CLASS) CLASS::~CLASS() {}

#include "game/cCameraPoolEntry.h"

void cPoolListEntry::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visitPoolList(this);
}

// ---- fixed pool lists ----

// The list classes: include/game/cFixedPoolLists.h (cTypedFixedPoolList<T>). Here each list's destructor,
// deleteAll() and getElementSize().
#define FIXED_POOL_LIST_SIZE(LIST, ITEM)                                                                             \
    template <> u32 cTypedFixedPoolList<ITEM>::getElementSize() {                                                                               \
        return mElementSize;                                                                                   \
    }

#define FIXED_POOL_LIST_CODE(LIST, ITEM)                                                                       \
    template <> cTypedFixedPoolList<ITEM>::~cTypedFixedPoolList() {                                                                                            \
        if (mpNodes) {                                                                                         \
            deleteAll();                                                                                       \
        }                                                                                                      \
    }                                                                                                          \
    template <> void cTypedFixedPoolList<ITEM>::deleteAll() {                                                                                   \
        while (mRing.mpBegin != mRing.mpEnd) {                                                                 \
            ITEM* element = (ITEM*)mRing.mpBegin;                                                              \
            delete element;                                                                                    \
        }                                                                                                      \
    }

FIXED_POOL_LIST_SIZE(cDebrisPoolList, cDebrisPoolItem)
FIXED_POOL_LIST_SIZE(cProjectilePoolList, cProjectilePoolItem)
FIXED_POOL_LIST_SIZE(cFlameProjectilePoolList, cFlameProjectilePoolItem)
FIXED_POOL_LIST_SIZE(cExplosionPoolList, cExplosionPoolItem)
FIXED_POOL_LIST_SIZE(cPickupPoolList, cPickupPoolItem)
FIXED_POOL_LIST_SIZE(cScriptedEffectPoolList, cScriptedEffectPoolItem)
FIXED_POOL_LIST_SIZE(cUnitGroupPoolList, cUnitGroupPoolItem)

FIXED_POOL_LIST_CODE(cDebrisPoolList, cDebrisPoolItem)
FIXED_POOL_LIST_CODE(cProjectilePoolList, cProjectilePoolItem)
FIXED_POOL_LIST_CODE(cFlameProjectilePoolList, cFlameProjectilePoolItem)
FIXED_POOL_LIST_CODE(cExplosionPoolList, cExplosionPoolItem)
FIXED_POOL_LIST_CODE(cPickupPoolList, cPickupPoolItem)
FIXED_POOL_LIST_CODE(cUnitGroupPoolList, cUnitGroupPoolItem)
FIXED_POOL_LIST_CODE(cScriptedEffectPoolList, cScriptedEffectPoolItem)

#pragma sym off
template class cFixedPoolList<cScriptedEffectPoolItem>;
template class cFixedPoolList<cUnitGroupPoolItem>;
template class cFixedPoolList<cPickupPoolItem>;
template class cFixedPoolList<cExplosionPoolItem>;
template class cFixedPoolList<cFlameProjectilePoolItem>;
template class cFixedPoolList<cProjectilePoolItem>;
template class cFixedPoolList<cDebrisPoolItem>;
#pragma sym on

// ---- grow pool lists ----

// The element and list classes: include/game/cGrowPoolLists.h. Here each list's sort(), a specialisation
// declared before the instantiations.
#define GROW_POOL_LIST(ITEM)                                                                                   \
    template <>                                                                                                \
    void cGrowPoolList<ITEM>::sort() {                                                                         \
        SORT_BY_KEY(ITEM, this);                                                                               \
    }

#define GROW_POOL_LIST_SORT(ITEM) template <> void cGrowPoolList<ITEM>::sort();

GROW_POOL_LIST_SORT(cDestroyablePoolItem)
GROW_POOL_LIST_SORT(cInstallationPoolItem)
GROW_POOL_LIST_SORT(cSceneryClusterPoolItem)
GROW_POOL_LIST_SORT(cNogoHintZonePoolItem)
GROW_POOL_LIST_SORT(cCoastZonePoolItem)
GROW_POOL_LIST_SORT(cDamageZonePoolItem)
GROW_POOL_LIST_SORT(cMapZonePoolItem)
GROW_POOL_LIST_SORT(cPathObjectPoolItem)
GROW_POOL_LIST_SORT(cWaypointPoolItem)
GROW_POOL_LIST_SORT(cCameraPoolItem)
GROW_POOL_LIST_SORT(cGridBlockerPoolItem)
GROW_POOL_LIST_SORT(cUnitPoolItem)
GROW_POOL_LIST_SORT(cUpdateHandlePoolItem)
GROW_POOL_LIST_SORT(cWorldObjectPoolItem)

// push and remove of these three lists are instantiated by cGame; this unit only refers to them.
POOL_LIST_REFER_PUSH_REMOVE(cUnitPoolItem)
POOL_LIST_REFER_PUSH_REMOVE(cUpdateHandlePoolItem)
POOL_LIST_REFER_PUSH_REMOVE(cWorldObjectPoolItem)

#pragma sym off
template void cGrowPoolList<cPoolListRegistryItem>::forEach(cPoolVisitor* visitor);
template void cGrowPoolList<cUnitPoolItem>::forEach(cPoolVisitor* visitor);
template void cGrowPoolList<cUpdateHandlePoolItem>::forEach(cPoolVisitor* visitor);
#pragma sym on

#pragma sym off
template class cGrowPoolList<cDestroyablePoolItem>;
#pragma sym on
GROW_POOL_LIST(cDestroyablePoolItem)
#pragma sym off
template class cGrowPoolList<cInstallationPoolItem>;
#pragma sym on
GROW_POOL_LIST(cInstallationPoolItem)
#pragma sym off
template class cGrowPoolList<cSceneryClusterPoolItem>;
#pragma sym on
GROW_POOL_LIST(cSceneryClusterPoolItem)
#pragma sym off
template class cGrowPoolList<cNogoHintZonePoolItem>;
#pragma sym on
GROW_POOL_LIST(cNogoHintZonePoolItem)
#pragma sym off
template class cGrowPoolList<cCoastZonePoolItem>;
#pragma sym on
GROW_POOL_LIST(cCoastZonePoolItem)
#pragma sym off
template class cGrowPoolList<cDamageZonePoolItem>;
#pragma sym on
GROW_POOL_LIST(cDamageZonePoolItem)
#pragma sym off
template class cGrowPoolList<cMapZonePoolItem>;
#pragma sym on
GROW_POOL_LIST(cMapZonePoolItem)
#pragma sym off
template class cGrowPoolList<cPathObjectPoolItem>;
#pragma sym on
GROW_POOL_LIST(cPathObjectPoolItem)
#pragma sym off
template class cGrowPoolList<cWaypointPoolItem>;
#pragma sym on
GROW_POOL_LIST(cWaypointPoolItem)
#pragma sym off
template class cGrowPoolList<cUnitPoolItem>;
#pragma sym on
GROW_POOL_LIST(cUnitPoolItem)
#pragma sym off
template class cGrowPoolList<cCameraPoolItem>;
#pragma sym on
GROW_POOL_LIST(cCameraPoolItem)
#pragma sym off
template class cGrowPoolList<cGridBlockerPoolItem>;
#pragma sym on
GROW_POOL_LIST(cGridBlockerPoolItem)
#pragma sym off
template class cGrowPoolList<cUpdateHandlePoolItem>;
#pragma sym on
GROW_POOL_LIST(cUpdateHandlePoolItem)
#pragma sym off
template class cGrowPoolList<cWorldObjectPoolItem>;
#pragma sym on
GROW_POOL_LIST(cWorldObjectPoolItem)

// ---- pooled elements ----

// The pooled-element templates (cPoolEntry.h): defined here, instantiated with the unit's other elements.
template <class T> cPoolEntry<T>::~cPoolEntry() {}

template <class T> cPoolPartEntry<T>::~cPoolPartEntry() {}

POOLED_ELEMENT_DTOR(cPoolListEntry)
#pragma sym off
template class cPoolPartEntry<cDestroyableObject>;
#pragma sym on
cWorldObjectPoolEntry::~cWorldObjectPoolEntry() {}
POOLED_ELEMENT_DTOR(cGridBlockerPoolEntry)
POOLED_ELEMENT_DTOR(cInstallationPoolEntry)
POOLED_ELEMENT_DTOR(cPathObjectPoolEntry)
#pragma sym off
template class cPoolEntry<cWaypoint>;
template class cPoolEntry<cMapZone>;
template class cPoolEntry<cNogoHintZone>;
#pragma sym on
POOLED_ELEMENT_DTOR(cSceneryClusterPoolEntry)
cCameraPoolEntry::~cCameraPoolEntry() {}

#pragma sym off
template class cGrowPoolList<cPoolListRegistryItem>;
#pragma sym on
void cPoolListRegistry::sort() {
    SORT_BY_KEY(cPoolListRegistryItem, this);
}

// The fixed lists start empty.
template <class T>
inline cTypedFixedPoolList<T>::cTypedFixedPoolList() {
    clear();
}

#endif
