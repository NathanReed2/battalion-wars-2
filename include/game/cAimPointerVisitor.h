// A pool visitor: hands every unit of the list to the aim (cAimTargetSearch) with two words.
#ifndef GAME_CAIMPOINTERVISITOR_H
#define GAME_CAIMPOINTERVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cAimTargetSearch.h"

class cAimPointerVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);                      // (part)

  cAimTargetSearch* mpAim;
  u32 mPointerX;
  u32 mPointerY;
};

#endif
