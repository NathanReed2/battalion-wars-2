// The visit loop of a grow pool list whose class the caller names.
#ifndef GAME_POOL_VISIT_H
#define GAME_POOL_VISIT_H

#include "game/cGrowPoolList.h"
#include "game/cPoolList.h"
#include "game/cPoolVisitor.h"

// The list's iterator; a walk takes its first element from the iterator poolBegin returns by value.
template <class T>
struct cPoolIterator {
    T* mpElement;
    cPoolIterator(T* element) : mpElement(element) {}
    T* operator*() const { return mpElement; }
};

template <class T>
static inline cPoolIterator<T> poolBegin(cGrowPoolList<T>& list) { return cPoolIterator<T>((T*)list.mRing.mpBegin); }

// Visits every element of the list with the visitor; the loop sits in the caller.
template <class T>
static inline void visitAll(cGrowPoolList<T>& list, cPoolVisitor* visitor) {
    T* it = *poolBegin(list);
    T* end = (T*)list.mRing.mpEnd;
    if (!list.isEmpty()) {
        do {
            T* cur = it;
            it = (T*)(sPoolRing::nodeOf(cur)->mpNext + 1);
            cur->acceptVisitor(visitor);
        } while (it != end);
    }
}

#endif
