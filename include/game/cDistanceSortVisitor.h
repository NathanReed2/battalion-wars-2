// A pool visitor that puts the units and destroyable objects it is given into a cBucketSortQueue queue,
// weighted by their distance.
#ifndef GAME_CDISTANCESORTVISITOR_H
#define GAME_CDISTANCESORTVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/gtypes.h"

class cReflect;
class cBucketSortQueue;

class cDistanceSortVisitor : public cPoolVisitor {
public:
    cDistanceSortVisitor(cBucketSortQueue*);            // inline in cPoolListRegistry
    virtual void visit(void*);              // (part)
    virtual void visitPoolList(void*);              // (element)
    void addWeighted(cReflect*, f32);       // inline in cPoolListRegistry (object, distance)

  cBucketSortQueue* mpQueue;
  u8 pad_08[8];
};

#endif
