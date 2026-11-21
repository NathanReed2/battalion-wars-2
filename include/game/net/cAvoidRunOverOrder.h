// An entity behaviour for a unit that was run over: the unit
// moves away from its goal until the delay after the message cRunOverWarningMessage has run out.
#ifndef GAME_CAVOIDRUNOVERORDER_H
#define GAME_CAVOIDRUNOVERORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cRunOverWarningMessage;

extern cMsgClassId gAvoidRunOverOrderMsgClassId;                // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cAvoidRunOverOrder : public cOrder {
public:
    cAvoidRunOverOrder(cOrderUnit* owner);
    virtual ~cAvoidRunOverOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getOrderType() const;
    virtual int allowsFollowerUpdate();

    bool onRunOver(cRunOverWarningMessage* msg);
};

#endif
