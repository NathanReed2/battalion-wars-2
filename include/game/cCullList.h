// A fixed-capacity list of world-object interfaces (cPoolListRegistry), four instances of different sizes.
// A pooled drawable (cWorldObjectPoolEntry::acceptVisitor) puts its target in two of them
// while the lists are open; cull() runs the entries that are in view.
#ifndef GAME_CCULLLIST_H
#define GAME_CCULLLIST_H

#include "game/gtypes.h"
#include "game/cRenderableInterface.h"

class cCullList {
public:
    cCullList();
    ~cCullList();
    void init(int);                     // allocates the entries (the capacity)
    void clear();
    void reset();
    void cull();

    void add(cRenderableInterface*);      // (inline there): while there is room

  u32 mCount;
  u32 mCapacity;
  cRenderableInterface** mpItems;
};

#endif
