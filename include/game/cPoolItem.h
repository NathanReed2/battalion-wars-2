#ifndef GAME_CPOOLITEM_H
#define GAME_CPOOLITEM_H

#include "game/gtypes.h"
#include "game/cPoolVisitor.h"

// The root class of the pool elements.
class cPoolItem {
public:
#ifndef CPAGEMANAGER_LATE_DTORS
    virtual ~cPoolItem() {}                             // deleting destructor, deletes through the owner of the node
#else
    inline virtual ~cPoolItem();
#endif
    static void operator delete(void* element);         // the fixed pool list's free (cPoolItemDelete.h)
    virtual void acceptVisitor(cPoolVisitor* visitor) {
        visitor->visitItem(this);
    }
    virtual void updateSortKey();
    virtual u32 getSortKey() {
        return 0;
    }
};

#include "game/cPoolItemDelete.h"

#endif
