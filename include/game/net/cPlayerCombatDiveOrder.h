// A cCombatDiveOrder behaviour of the player's unit with two message handlers.
#ifndef GAME_CPLAYERCOMBATDIVEORDER_H
#define GAME_CPLAYERCOMBATDIVEORDER_H

#include "game/gtypes.h"
#include "game/net/cCombatDiveOrder.h"
#include "game/net/cMsgNode.h"

class cOutOfBoundsMessage;
class cFallingMessage;

extern cMsgClassId gPlayerCombatDiveOrderMsgClassId;                // handler list of this class (parent: gCombatDiveOrderMsgClassId, the base's list)

class cPlayerCombatDiveOrder : public cCombatDiveOrder {
public:
    cPlayerCombatDiveOrder(cOrderUnit* owner, bool value) : cCombatDiveOrder(owner, value) {}
    virtual ~cPlayerCombatDiveOrder();
    virtual void* getClassId();
    virtual bool update(f32);                         // the pad's turn, then the base update
    virtual f32 getDamageScale(int) const;
    virtual int getOrderType() const;

    MSG_HANDLER(cPlayerCombatDiveOrder, cOutOfBoundsMessage, onOutOfBoundsMessage)  // leaves the message to the base class
    MSG_HANDLER(cPlayerCombatDiveOrder, cFallingMessage, onFallingMessage)  // starts a cPlayerJumpOrder action
};

#endif
