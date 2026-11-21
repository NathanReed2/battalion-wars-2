// A pool visitor that calls a per-unit virtual of every unit it is given.
#ifndef GAME_CPOSTPHYSICSUPDATEVISITOR_H
#define GAME_CPOSTPHYSICSUPDATEVISITOR_H

#include "game/cPoolVisitor.h"

class cPostPhysicsUpdateVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);
    virtual void visitPoolList(void*);
};

#endif
