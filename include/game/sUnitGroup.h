// A unit group as the scripts hold it: a reference-counted handle (Lua's "unitgroup" userdata, a
// member of cReflectedUnitGroup, the group member of the events). Functions of sUnitGroup.
#ifndef GAME_SUNITGROUP_H
#define GAME_SUNITGROUP_H

#include "game/gtypes.h"

#include "game/net/cMsgQueue.h"
#include "game/cPoolItem.h"
#include "game/cUnitGroupManager.h"

struct sUnitGroupData;               // sUnitGroupData.h: the group object
class cUnit;
class cUnitGroupFilter;
class cUnitGroupItem;

struct sUnitGroup {
    sUnitGroup() : mpGroup(0) {}
    sUnitGroup(sUnitGroupData*);
    sUnitGroup(const sUnitGroup&);
    ~sUnitGroup();
    void operator=(const sUnitGroup&);
    void addUnit(cUnit*);
    void removeUnit(cUnit*);
    u32 getCount();                                         // the number of units
    u32 getHealth();                                        // the units' health
    u8 getHealthPercentage();
    cUnit* getFirst();                                      // first unit (0 at the end)
    cUnit* getNext();
    u32 applyFilter(cUnitGroupFilter*, int);                // runs the filter over the units; returns the matches
    void setScript(int);

  sUnitGroupData* mpGroup;
};

extern sUnitGroup gEmptyUnitGroup;
// A handle on a new group object when the pool has more than 3 free nodes or the int is set, else an
// empty handle
extern "C" sUnitGroup unitGroupCreate(const void*, int);

#endif
