// Message: one pointer, an object in the unit's reach (posted to the unit's own queue; cOrder
// and cTakePickupOrder collect the pickup).
// typeId() holds the type id's statics.
#ifndef GAME_COBJECTINREACHMESSAGE_H
#define GAME_COBJECTINREACHMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // msgQueueDispatch, gNetTypeCounter

class cMovingUnit;

class cObjectInReachMessage {
public:
    cObjectInReachMessage(cMovingUnit* unit) : mpUnit(unit) {}
    static int typeId() {
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* queue) {
        msgQueueDispatch(queue, this, typeId());
    }

    cMovingUnit* mpUnit;
};

#endif
