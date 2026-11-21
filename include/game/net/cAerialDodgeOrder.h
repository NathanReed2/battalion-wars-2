// cAerialDodgeOrder: a timed order (an aircraft's
// dodge, update); its one message handler ignores the message.
#ifndef GAME_CAERIALDODGEORDER_H
#define GAME_CAERIALDODGEORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cIncomingProjectileMessage;

extern cMsgClassId gAerialDodgeOrderMsgClassId;                // handler list of this class (parent gOrderMsgClassId)

class cAerialDodgeOrder : public cOrder {
public:
    cAerialDodgeOrder(cOrderUnit*, int);                  // (owner, value)
    virtual ~cAerialDodgeOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getOrderType() const;

    bool onMessage(cIncomingProjectileMessage* msg);              // ignored

  int mpThreat;                          // the constructor's second argument: a unit
  f32 mDodgeEndTime;                          // the constructor stores 1.0 + the clock (orderGetTime); the dodge ends once the clock reaches it
};

#endif
