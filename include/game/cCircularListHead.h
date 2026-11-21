// Base of a list head of two words (first/last). The destructor clears both; cObjectList derives from it.
#ifndef GAME_CCIRCULARLISTHEAD_H
#define GAME_CCIRCULARLISTHEAD_H

struct cCircularListHead {
    ~cCircularListHead();

  void* mFirst;
  void* mLast;
};

#endif
