// A list node of a unit group: one unit of the group. The nodes live in a 16 KB heap of their own,
// "UnitGroupItem Heap", that the first group creates and the last one frees (cReflectedUnitGroup).
#ifndef GAME_CUNITGROUPITEM_H
#define GAME_CUNITGROUPITEM_H

#include "game/cPoolItem.h"

class cUnit;

class cUnitGroupItem : public cPoolItem {
public:
    cUnitGroupItem(cUnit* unit);
    virtual ~cUnitGroupItem();

    static void createHeap();                           // once, while the budget is still -1
    static void destroyHeap();
    static void* operator new(unsigned long size);      // takes size off the budget
    static void operator delete(void* item);            // gives the block's size back

  cUnitGroupItem* mpNext;
  cUnit* mpUnit;
  s32 mId;                         // the unit's id (cObjectHeader::mId), what remove() looks for
};

#endif
