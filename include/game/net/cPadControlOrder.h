// Base of the unit behaviours that read the player's controller. Its five
// handlers are tails of the base's default handlers; cSurfaceVehicleControlOrder and others derive from it.
#ifndef GAME_CPADCONTROLORDER_H
#define GAME_CPADCONTROLORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cPlayerController.h"
#include "game/net/cMsgNode.h"

class cPassengerLeftMessage;
class cProjectileDodgeEvent;
class cUnloadPassengersOrderMessage;
class cOutOfBoundsMessage;
class cFallingMessage;

extern cMsgClassId gPadControlOrderMsgClassId;                    // handler list of this class (parent: the base's list gOrderMsgClassId)

class cPadControlOrder : public cOrder {
public:
    cPadControlOrder(cOrderUnit* owner, int kind);
    virtual ~cPadControlOrder() {}
    virtual void updateWeapons(cPlayerController*, int);          // empty
    virtual void* getClassId() { return &gPadControlOrderMsgClassId; }
    virtual bool update(f32);
    virtual int getOrderType() const { return 0x17; }
    virtual void applyAimInput(cPlayerController*);
    virtual int handleActionButton(cPlayerController*);
    virtual int getControlMode();
    virtual bool canLeave();                            // false while the controller has a target and is active

    MSG_HANDLER(cPadControlOrder, cOutOfBoundsMessage, onOutOfBoundsMessage)
    MSG_HANDLER(cPadControlOrder, cPassengerLeftMessage, onPassengerLeftMessage)
    MSG_HANDLER(cPadControlOrder, cFallingMessage, onFallingMessage)
    MSG_HANDLER(cPadControlOrder, cProjectileDodgeEvent, onProjectileDodgeMessage)
    MSG_HANDLER(cPadControlOrder, cUnloadPassengersOrderMessage, onUnloadPassengersOrderMessage)
};

#endif
