// A pool visitor that hands every unit of the object list two units and a flag.
#ifndef GAME_CFORWARDTOBOTTOMACTIONVISITOR_H
#define GAME_CFORWARDTOBOTTOMACTIONVISITOR_H

#include "game/cPoolVisitor.h"

class cOrderUnit;

class cForwardToBottomActionVisitor : public cPoolVisitor {
public:
    cForwardToBottomActionVisitor(cOrderUnit* first, cOrderUnit* second, bool flag) : mpFirst(first), mpSecond(second), mFlag(flag) {}    // inline
    virtual void visit(void*);                      // (part)

  cOrderUnit* mpFirst;
  cOrderUnit* mpSecond;
  u8 mFlag;
};

#endif
