// Message: one pointer, sent by cSurfaceVehicle when the unit touches another.
// Its type id statics are inline, as cObjectInReachMessage's.
#ifndef GAME_CUNITTOUCHMESSAGE_H
#define GAME_CUNITTOUCHMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // msgQueueDispatch, gNetTypeCounter

class cPhysicsObject;

class cUnitTouchMessage {
public:
    cUnitTouchMessage(cPhysicsObject* other) : mpOther(other) {}
    static int typeId() {
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* queue) {
        msgQueueDispatch(queue, this, typeId());
    }

    cPhysicsObject* mpOther;
};

#endif
