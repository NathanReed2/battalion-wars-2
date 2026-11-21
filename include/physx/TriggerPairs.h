// The near phase core's pair lists: two arrays of shape
// pairs and a pointer to each (the previous step's first).
#ifndef PHYSX_TRIGGERPAIRS_H
#define PHYSX_TRIGGERPAIRS_H

#include "physx/NxArray.h"

struct sPxTriggerShapePair {
  u32 mpTriggerShape;
  u32 mpOtherShape;
};

class TriggerPairs {
public:
    TriggerPairs();
    ~TriggerPairs();

  NxArray<sPxTriggerShapePair>* mpPreviousPairs;
  NxArray<sPxTriggerShapePair>* mpCurrentPairs;
  NxArray<sPxTriggerShapePair> mPairsA;
  NxArray<sPxTriggerShapePair> mPairsB;
};

#endif
