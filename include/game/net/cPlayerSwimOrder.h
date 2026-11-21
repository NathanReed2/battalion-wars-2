// A behaviour that puts the unit's animation into state 0xE and keeps it
// there while the pad steers the unit. Two message handlers.
#ifndef GAME_CPLAYERSWIMORDER_H
#define GAME_CPLAYERSWIMORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cSteepSlopeMessage;
class cOutOfBoundsMessage;

extern cMsgClassId gPlayerSwimOrderMsgClassId;                // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cPlayerSwimOrder : public cOrder {
public:
    cPlayerSwimOrder(cOrderUnit* owner);
    virtual ~cPlayerSwimOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual f32 getDamageScale(int state) const;              // 0.0f while the animation is in state 0xF, except for state 0xC
    virtual int getOrderType() const;

    MSG_HANDLER(cPlayerSwimOrder, cSteepSlopeMessage, onSteepSlopeMessage)  // leaves the message to the base class
    MSG_HANDLER(cPlayerSwimOrder, cOutOfBoundsMessage, onOutOfBoundsMessage)  // leaves the message to the base class
};

#endif
