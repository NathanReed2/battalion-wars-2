// Pooled elements that stand for one object: the pool item and a pointer to the object. Their members
// are defined in cPoolListRegistry and explicitly instantiated there.
#ifndef GAME_CPOOLENTRY_H
#define GAME_CPOOLENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"

// An element whose object the pool's visitors do not see (the visitor gets the element).
template <class T> class cPoolEntry : public cPoolItem {
public:
    cPoolEntry(T* object) : mpObject(object) {}
    virtual ~cPoolEntry();
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  T* mpObject;
};

// An element that hands the pool's visitors its object.
template <class T> class cPoolPartEntry : public cPoolItem {
public:
    cPoolPartEntry(T* object) : mpObject(object) {}
    virtual ~cPoolPartEntry();
    virtual void acceptVisitor(cPoolVisitor* visitor);
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  T* mpObject;
};

#endif
