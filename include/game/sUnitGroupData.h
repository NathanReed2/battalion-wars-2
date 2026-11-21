// The group object a unit group handle (sUnitGroup.h) refers to, with its message queue: apart from the handle, so the
// units' header (cUnit.h holds a handle) does not complete cMsgHandler.
#ifndef GAME_SUNITGROUPDATA_H
#define GAME_SUNITGROUPDATA_H

#include "game/gtypes.h"
#include "game/cPoolItem.h"
#include "game/cGroupMessageQueue.h"

class cUnit;
class cUnitGroupFilter;
class cUnitGroupItem;

// The group object a handle refers to: the units in a singly linked list, how many
// handles refer to it, and the message queue the orders sent to the group arrive in.
struct sUnitGroupData : public cPoolItem {
    sUnitGroupData();
    virtual ~sUnitGroupData();                       // the pool gives the block back
    static void operator delete(void*);

    int addRef(int);                                 // the handle count, returns the new one
    void add(cUnit*);                                // unless it is a member already
    void remove(cUnit*);                             // every item for the unit
    u32 getCount();
    u32 getTotalHealth();                            // the units' health, rounded down to whole numbers
    u8 getHealthPercentage();                        // the units' health percentages averaged
    cUnitGroupItem* find(cUnit*);                    // the item for the unit's id, or 0
    cUnit* getFirst();                               // first unit (sets the cursor), 0 when empty
    cUnit* getNext();                                // next unit (advances the cursor), 0 at the end
    u32 applyFilter(cUnitGroupFilter*, int);         // counts the units the filter matches
    void setScript(int);

  u32 mCount;                                          // items in the list
  int mRefCount;
  cUnitGroupItem* mpCursor;                            // the item getFirst / getNext stopped at
  cUnitGroupItem* mpFirst;                             // newest item first
  u32 mpScript;                                          // cleared by the constructor, not read here
  cGroupMessageQueue mMessages;                              // the message queue
};

#endif
