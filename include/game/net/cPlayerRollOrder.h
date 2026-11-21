// A behaviour that plays its owner's animation state 0x11 (0x12
// when reversed) once and ends when the animation is over; its two messages replace it by other actions.
#ifndef GAME_CPLAYERROLLORDER_H
#define GAME_CPLAYERROLLORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cSteepSlopeMessage;
class cFallingMessage;
class cHillSlideOrder;

extern cMsgClassId gOrderMsgClassId;                // handler list of the base class cOrder
extern cMsgClassId gPlayerRollOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cPlayerRollOrder : public cOrder {
public:
    cPlayerRollOrder(cOrderUnit* owner, bool reversed, cReflect* target);
    virtual ~cPlayerRollOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getOrderType() const;

    MSG_HANDLER(cPlayerRollOrder, cSteepSlopeMessage, onSteepSlopeMessage)
    MSG_HANDLER(cPlayerRollOrder, cFallingMessage, onFallingMessage)

    cHillSlideOrder* createAction();                   // the action starts

    // the animation state the owner is put in (0x11 / 0x12)
    int getAnimState() const {
        int state = 0x11;
        if (mReversed) {
            state = 0x12;
        }
        return state;
    }

  u8 mReversed;                        // the caller's value was negative
  u8 pad_51[7];
};

#endif
