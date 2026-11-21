// A pool visitor that passes the message queue of every unit to another visitor.
#ifndef GAME_CUNITMSGQUEUEVISITOR_H
#define GAME_CUNITMSGQUEUEVISITOR_H

#include "game/gtypes.h"
#include "game/cPoolVisitor.h"

class cUnitMsgQueueVisitor : public cPoolVisitor {
public:
    virtual void visit(void* part);

  cPoolVisitor* mpNext;            // the visitor that receives each queue
};

#endif
