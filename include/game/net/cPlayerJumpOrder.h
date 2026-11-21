// cPlayerJumpOrder: an action object run by a behaviour's action list. Base cJumpOrder.
#ifndef GAME_CPLAYERJUMPORDER_H
#define GAME_CPLAYERJUMPORDER_H

#include "game/gtypes.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cJumpOrder.h"
#include "game/net/cActionStack.h"

struct sVector4;

class cOutOfBoundsMessage;

extern cMsgClassId gPlayerJumpOrderMsgClassId;                    // handler list of this class (parent: gJumpOrderMsgClassId, the base's list)

class cPlayerJumpOrder : public cJumpOrder {
public:
    cPlayerJumpOrder(cOrderUnit* owner, const f32* rect, bool a, cReflect* b, f32 time, cMovingUnit* c)
        : cJumpOrder(owner, rect, a, b, time, c) {}
    virtual ~cPlayerJumpOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    bool onOutOfBoundsMessage(cOutOfBoundsMessage* msg);          // leaves the message to the base class
};

extern "C" {
bool carrierQueryStoreCarrierWithSeat(sVector4* sphere, void* user);
}

#endif
