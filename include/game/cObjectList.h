// A circular list of reflected objects, linked through the first two words of cObjectHeader. The two words of the head
// stand in for a node at the head's own address: an empty list points both at itself.
#ifndef GAME_COBJECTLIST_H
#define GAME_COBJECTLIST_H

#include "game/cCircularListHead.h"

class cObjectHeader;

class cObjectList {
public:
    cObjectList();
    ~cObjectList();                         // unlinks every node, then the base
    bool pushFront(cObjectHeader*);         // always true
    void remove(cObjectHeader*);            // unlinks the node

  cCircularListHead mHead;
};

#endif
