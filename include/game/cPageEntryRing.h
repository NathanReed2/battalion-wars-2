// The ring of a page's entries: a list that keeps its entries in a ring of its own.
// It makes no entries (alloc gives 0); the count and the use count behind it overlay the free sentinel.
#ifndef GAME_CPAGEENTRYRING_H
#define GAME_CPAGEENTRYRING_H

#include "game/cPoolList.h"
class sPageEntry;

class cPageEntryRing {
public:
    cPageEntryRing();
    virtual void* alloc(int);                   // gives 0
    virtual void free(void* element);           // takes the entry out of the ring
    virtual void forEach(cPoolVisitor* visitor);
    virtual int getUsed() { return mEntryCount; }
    virtual u32 getFree();                      // gives 0
    virtual void deleteAll();
    virtual u32 getElementSize();               // gives 0
    virtual void push(void* element);
    virtual void remove(void* element);         // calls free
    virtual void swapAdjacent(void* first, void* second);
#ifndef CPAGEMANAGER_LATE_DTORS
    virtual ~cPageEntryRing() {}
#else
    inline virtual ~cPageEntryRing();
#endif

    bool isEmpty() const { return mpFirst == mpEnd; }

  sPageEntry* mpFirst;                 // first entry; end() when empty
  sPageEntry* mpEnd;                   // end()
  sPoolNode mUsed;                     // sentinel of the ring
  int mEntryCount;                          // entries in the ring
  s32 mRefCount;                       // the counted pointers that hold the page
};

#endif
