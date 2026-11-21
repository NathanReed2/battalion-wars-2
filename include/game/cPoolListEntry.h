// A pooled element: the pool item and the pool list it stands for. Four grow pool lists of
// this type register the pools; accept calls the visitor's visitPoolList with the element.
#ifndef GAME_CPOOLLISTENTRY_H
#define GAME_CPOOLLISTENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"

class cPoolListEntry : public cPoolItem {
public:
    cPoolListEntry(void* pool) : mpPool(pool) {}
    virtual ~cPoolListEntry();
    virtual void acceptVisitor(cPoolVisitor* visitor);
    static void* operator new(unsigned long size, cGrowPoolListBase& list) { return list.alloc(size); }
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  void* mpPool;                // a fixed or a grow pool list
};

#endif
