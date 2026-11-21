// The node in front of every element of the pool lists (cPoolList.h). Data only, for the headers that need the node
// without cPoolList.h's inline functions.
#ifndef GAME_CPOOLNODE_H
#define GAME_CPOOLNODE_H

#include "game/gtypes.h"

struct sPoolNode {
  sPoolNode* mpNext;
  sPoolNode* mpPrev;
  void* mpOwner;                       // the list; an element's operator delete gives it back through this
    u32 mSize;                    // bytes of node plus element (growable lists)
};

// What a node's owner is seen as: the list, whose slot 1 takes an element back.
class cPoolOwner {
public:
    virtual void* alloc(int);
    virtual void free(void*);
};

#endif
