// An entry of a level's name list.
#ifndef GAME_CNAMEDENTRY_H
#define GAME_CNAMEDENTRY_H

#include "game/cPoolItem.h"
#include "game/cFxString8.h"
#include "game/cStringTemp.h"

class cGrowPoolListBase;

class cNamedEntry : public cPoolItem {
public:
    cNamedEntry(const cStringTemp& key, const cFxString8& name);
    virtual ~cNamedEntry();
    static void* operator new(unsigned long size, cGrowPoolListBase& list);    // the list's alloc
    static void operator delete(void*);         // gives the element back to the list that owns its node

  cStringTemp mKey;
  cFxString8 mName;
};

#endif
