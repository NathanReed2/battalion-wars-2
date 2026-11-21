// Data shared by the pool lists of cPoolListRegistry: a ring of used elements and a ring of free ones. Every element is
// preceded by a node; the lists hand out pointers to the element just behind the node.
#ifndef GAME_CPOOLLIST_H
#define GAME_CPOOLLIST_H

#include "game/cPoolNode.h"

struct sPoolRing;

// The two rings of a list.
struct sPoolRing {
    // The node of an element.
    static sPoolNode* nodeOf(void* element) { return (sPoolNode*)element - 1; }

    // Takes a node out of its ring.
    static void unlink(sPoolNode* node) {
        node->mpPrev->mpNext = node->mpNext;
        node->mpNext->mpPrev = node->mpPrev;
    }

    // Puts a node at the front of the ring with the given sentinel.
    static void linkFront(sPoolNode* ring, sPoolNode* node) {
        ring->mpNext->mpPrev = node;
        node->mpNext = ring->mpNext;
        node->mpPrev = ring;
        ring->mpNext = node;
    }

    bool isEmpty() const { return mpBegin == mpEnd; }

    // The element pointer the ring starts at after the first node of the used ring changed.
    void setBegin() {
        if (mUsed.mpNext == &mUsed) {
            mpBegin = &mFree;
        } else {
            mpBegin = mUsed.mpNext + 1;
        }
    }

  void* mpBegin;               // first used element; mpEnd when empty
  void* mpEnd;                 // the sentinel's element: &mFree
  sPoolNode mUsed;             // sentinel of the ring of used elements
  sPoolNode mFree;             // sentinel of the ring of free elements
};

#endif
