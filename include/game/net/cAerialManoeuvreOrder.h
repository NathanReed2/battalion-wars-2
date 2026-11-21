// cAerialManoeuvreOrder: the order that the base's handler for the message
// cAerialManoeuvreOrderMessage starts; it keeps the message's position.
#ifndef GAME_CAERIALMANOEUVREORDER_H
#define GAME_CAERIALMANOEUVREORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cAerialManoeuvreOrderMessage;

extern cMsgClassId gAerialManoeuvreOrderMsgClassId;                // handler list of this class (parent gOrderMsgClassId)

class cAerialManoeuvreOrder : public cOrder {
public:
    cAerialManoeuvreOrder(cOrderUnit*, int, int, const sVector4*, u32, f32);   // (owner, kind, a, position, b, c)
    virtual ~cAerialManoeuvreOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getOrderType() const;

    bool onMessage(cAerialManoeuvreOrderMessage* msg);              // a nearer message replaces the order's position

  int mManoeuvre;                          // the constructor's `a` (the message's manoeuvre); 0..8
  u8 pad_54[4];
  sVector4 mPosition;                  // the message's position
  u32 mManoeuvreId;                          // `b` (the message's mManoeuvreId)
  f32 mTimeLimit;                          // `c`: only a message below it replaces the order's data
  f32 mTimeLeft;                          // c again: counts it down by the frame time
  u8 pad_74[4];
};

#endif
