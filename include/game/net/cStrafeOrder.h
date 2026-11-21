// A short behaviour of a unit: it starts a direction on the animation block and ends after a delay
// (or when the unit is blocked, or has a controller); on message it starts the order cJumpOrder. Handler list.
#ifndef GAME_CSTRAFEORDER_H
#define GAME_CSTRAFEORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cIncomingProjectileMessage;
class cFallingMessage;

extern cMsgClassId gStrafeOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cStrafeOrder : public cOrder {
public:
    cStrafeOrder(cOrderUnit* owner, sVector4 direction, f32 time);
    virtual ~cStrafeOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual bool mayRecordPosition();                            // false
    virtual int getOrderType() const;

    MSG_HANDLER(cStrafeOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)  // leaves the message to the base class
    MSG_HANDLER(cStrafeOrder, cFallingMessage, onFallingMessage)  // starts the order cJumpOrder in the unit's action list
};

#endif
