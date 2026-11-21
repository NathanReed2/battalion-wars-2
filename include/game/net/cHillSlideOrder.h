// A behaviour that plays its owner's animation state 5 with a weight ramping over time
// and ends it with state 10; it rumbles the owner's controller while it runs. Handler list (one message).
#ifndef GAME_CHILLSLIDEORDER_H
#define GAME_CHILLSLIDEORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cSteepSlopeMessage;

extern "C" {
int unitPlayAnimation(void* block, u32 state);
}

extern cMsgClassId gOrderMsgClassId;                // handler list of the base class cOrder
extern cMsgClassId gHillSlideOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cHillSlideOrder : public cOrder {
public:
    cHillSlideOrder(cOrderUnit* owner);
    virtual ~cHillSlideOrder();
    virtual void* getClassId();
    virtual bool update(f32 dt);
    virtual bool mayRecordPosition();                            // returns false
    virtual int getLinkGroup();
    virtual int getOrderType() const;

    bool onSteepSlopeMessage(cSteepSlopeMessage* msg);          // leaves the message to the base class

  f32 mTime;                           // seconds since it started: dt is added each update
  u8 pad_54[4];
};

#endif
