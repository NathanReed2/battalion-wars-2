// A file named by a level's resource list: the element of the grow pool lists cGrowPoolList<cResourceRef>.
#ifndef GAME_CRESOURCEREF_H
#define GAME_CRESOURCEREF_H

#include "game/cPoolItem.h"
#include "game/cFxString8.h"

class cGrowPoolListBase;

class cResourceRef : public cPoolItem {
public:
    cResourceRef(const cFxString8& name);
    virtual ~cResourceRef();
    static void* operator new(unsigned long size, cGrowPoolListBase& list);    // the list's alloc
    static void operator delete(void*);         // gives the element back to the list that owns its node
    cFxString8 getName() const;

  cFxString8 mName;
};

#endif
