// A pool visitor: hands every unit of the list to the aim (cAimTargetSearch).
#ifndef GAME_CAIMSEARCHVISITOR_H
#define GAME_CAIMSEARCHVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cAimTargetSearch.h"

class cAimSearchVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);                      // (part)

  cAimTargetSearch* mpAim;
};

#endif
