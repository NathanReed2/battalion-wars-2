// A raw read range of a stream entry: the element of the pool list cStreamReadRangeList.
#ifndef GAME_CSTREAMREADRANGE_H
#define GAME_CSTREAMREADRANGE_H

#include "game/cPoolItem.h"
#include "game/cFixedPoolListBase.h"

class cStreamReadRange : public cPoolItem {
public:
    cStreamReadRange();
    virtual ~cStreamReadRange();
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  int mFile;                           // game file handle
  u32 mStart;
  u32 mEnd;
};

#endif
