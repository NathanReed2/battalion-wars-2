// An item of a page: the pooled record that puts a unit into the ring of a page. Its
// node (cPoolList.h) lies just before it; deleting it gives it back to the list that owns the node.
#ifndef GAME_SPAGEENTRY_H
#define GAME_SPAGEENTRY_H

#include "game/cFixedPoolListBase.h"
#include "game/cPageItem.h"

class cPageEntryFixedPoolList;

class sPageEntry : public cPoolItem {
public:
    sPageEntry(cPageItem* item);
    virtual void acceptVisitor(cPoolVisitor* visitor) {         // hands the unit to the visitor
        visitor->visit(mpItem);
    }
    virtual void updateSortKey() {                              // caches the unit's sort key
        mSortKey = mpItem->getUnitSortKey();
    }
    virtual u32 getSortKey() {
        return mSortKey;
    }
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cPageItem* mpItem;
  u32 mSortKey;                              // the unit's sort key
};

#endif
