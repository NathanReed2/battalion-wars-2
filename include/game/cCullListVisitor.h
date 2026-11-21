// A pool visitor that puts every world object with a model into the open drawable lists
// (gOpenCullListA, and gOpenCullListB when the object asks for it); builds it on the stack.
#ifndef GAME_CCULLLISTVISITOR_H
#define GAME_CCULLLISTVISITOR_H

#include "game/cPoolVisitor.h"

class cCullListVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);              // (part)
};

#endif
