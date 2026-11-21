// scriptBindings: NumItemsInWorld's visitor, counts the units of the given kinds whose material part
// is above 0.
#ifndef GAME_CITEMCOUNTVISITOR_H
#define GAME_CITEMCOUNTVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cReflect.h"

class cItemCountVisitor : public cPoolVisitor {
public:
    cItemCountVisitor(u32 kinds) : mKinds(kinds), mCount(0) {}
    virtual void visit(void* part);

  u32 mKinds;                                  // a mask of's kinds
  u32 mCount;
};

#endif
