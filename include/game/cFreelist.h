// A named freelist: fixed-size elements chained through their first word.
#ifndef GAME_CFREELIST_H
#define GAME_CFREELIST_H

#include "game/gtypes.h"

class cFreelist {
public:
  u8* mpMemory;                // the block; -1 when the list has no elements
  u8* mpElements;              // divides an element's offset from here by mElementSize
  u8* mpLast;                  // the last element
  u8* mpFree;                  // first free element
  u32 mElementSize;
  u32 mCount;                   // reports mCount - mFreeCount as the elements in use; waits until they are equal
  u32 mBlockSize;              // mCount * mElementSize + 15, what allocates
  const char* mpName;
  int mHeap;                   // passed to the allocation and the release
  int mKind;
  u32 mFreeCount;               // allocates only while it is not 0
  int mMostUsed;               // most elements in use at once
  void (*mpFullCallback)(cFreelist*);     // sets it; called when finds no element
  u32 mFullCount;              // times found none
};

typedef void (*cFreelistFullCallback)(cFreelist*);
typedef void (*cFreelistVisitor)(void*, int);        // calls it with (element, argument)

extern "C" {
cFreelist* freelistCreate(void*, u32, u32, int, const char*, int);   // (slot, element size, count, heap, name, kind)
cFreelist* freelistDestroy(void*, int);                               // (list, free the object too)
void freelistForEach(void*, cFreelistVisitor, int);                   // (list, callback, argument)
void freelistSetFullCallback(cFreelist* freelist, cFreelistFullCallback callback);
// callers pass lists as void* (pool pointers of several types); defined in cLog
void* freelistTake(void* list, int reserve);
void freelistRelease(cFreelist*, void*);
cFreelist* freelistGetByIndex(int index);
}

#endif
