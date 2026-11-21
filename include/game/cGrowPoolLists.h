// The fifteen grow pool lists of cPoolListRegistry: their element classes and list classes.
// The POOL_ITEM classes stand for the elements: sizeof = the element's size, and mData
// is not the element's layout. The real elements of the three lists cGame sorts: sPageEntry,
// cUpdateHandle, cWorldObjectPoolEntry.
// One definition for every unit that names them.
#ifndef GAME_CGROWPOOLLISTS_H
#define GAME_CGROWPOOLLISTS_H

#include "game/cPoolElement.h"

POOL_ITEM(cDestroyablePoolItem, 8)
POOL_ITEM(cInstallationPoolItem, 8)
POOL_ITEM(cSceneryClusterPoolItem, 8)
POOL_ITEM(cNogoHintZonePoolItem, 8)
POOL_ITEM(cCoastZonePoolItem, 8)
POOL_ITEM(cDamageZonePoolItem, 8)
POOL_ITEM(cMapZonePoolItem, 8)
POOL_ITEM(cPathObjectPoolItem, 8)
POOL_ITEM(cWaypointPoolItem, 8)
POOL_ITEM(cCameraPoolItem, 0xC)
POOL_ITEM(cGridBlockerPoolItem, 8)
POOL_ITEM(cUnitPoolItem, 0xC)
POOL_ITEM(cUpdateHandlePoolItem, 0xC)
POOL_ITEM(cWorldObjectPoolItem, 0xC)
POOL_ITEM(cPoolListRegistryItem, 8)

// Fourteen of the lists are cGrowPoolList<T> itself, as the level's lists (cLevelDescription.h).
// sort() is specialised per list in cPoolListRegistry.
// The one constructor (cGrowPoolList.h's, with the tag) is inline in cPoolListRegistry: it builds each list
// again with the tag it has.
typedef cGrowPoolList<cDestroyablePoolItem> cDestroyablePoolList;
typedef cGrowPoolList<cInstallationPoolItem> cInstallationPoolList;
typedef cGrowPoolList<cSceneryClusterPoolItem> cSceneryClusterPoolList;
typedef cGrowPoolList<cNogoHintZonePoolItem> cNogoHintZonePoolList;
typedef cGrowPoolList<cCoastZonePoolItem> cCoastZonePoolList;
typedef cGrowPoolList<cDamageZonePoolItem> cDamageZonePoolList;
typedef cGrowPoolList<cMapZonePoolItem> cMapZonePoolList;
typedef cGrowPoolList<cPathObjectPoolItem> cPathObjectPoolList;
typedef cGrowPoolList<cWaypointPoolItem> cWaypointPoolList;
typedef cGrowPoolList<cCameraPoolItem> cCameraPoolList;
typedef cGrowPoolList<cGridBlockerPoolItem> cGridBlockerPoolList;
typedef cGrowPoolList<cUnitPoolItem> cUnitPoolList;
typedef cGrowPoolList<cUpdateHandlePoolItem> cUpdateHandlePoolList;
typedef cGrowPoolList<cWorldObjectPoolItem> cWorldObjectPoolList;

// The registry lists: cPoolListEntry elements that name the unit's pools. A class of its own:
// its constructor is inline in cPoolListRegistry.
class cPoolListRegistry : public cGrowPoolList<cPoolListRegistryItem> {
public:
    cPoolListRegistry(cMemTag* tag);
    inline virtual void sort();                 // (cPoolListsImpl.h)
};

#endif
