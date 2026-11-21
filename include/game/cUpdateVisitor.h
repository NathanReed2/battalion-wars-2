// A pool visitor that hands every part it is given to the part's update (the world
// objects' and the handles' forwarded call). The lists build it on the stack.
#ifndef GAME_CUPDATEVISITOR_H
#define GAME_CUPDATEVISITOR_H

#include "game/cPoolVisitor.h"

class cUpdateVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);
};

#endif
