// An entry of the list of objects the player can pick: doubly linked, taken from a named freelist.
// sPool, sHead and sCount are only read and cleared here.
#ifndef GAME_CDETECTLIST_H
#define GAME_CDETECTLIST_H

#include "game/gtypes.h"

class cFreelist;

class cDetectList {
public:
    ~cDetectList();                                     // unlinks; deletes when the flag is set
    static void operator delete(void* entry);           // gives the entry back to sPool
    static void destroy(cDetectList* entry);            // delete entry
    static void clear();                                // deletes the pool
    static void deleteAll();
    static cDetectList* find(const s32& id);            // the entry for an object id

  cDetectList* mPrev;
  cDetectList* mNext;
  f32 mWeight;                             // half of it is the marker's priority
  f32 mDistance;                           // against 83.3, the other half of the priority
  u32 mKind;                               // copied to cDetectMarker::mKind
  s32 mTarget;                             // object id

    static cFreelist* sPool;
    static cDetectList* sHead;
    static s32 sCount;
};

#endif
