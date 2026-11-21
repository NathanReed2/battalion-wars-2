// Network message. Type id from cNetGroundVehicleStateMessageBase::getType.
#ifndef GAME_CNETGROUNDVEHICLESTATEMESSAGE_H
#define GAME_CNETGROUNDVEHICLESTATEMESSAGE_H

#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessageBase.h"

class cNetGroundVehicleStateMessage : public cNetSurfaceVehicleStateMessage, public cNetGroundVehicleStateMessageBase {
public:
    cNetGroundVehicleStateMessage() {}
#ifdef NETGAME_MESSAGE_SLOTS_LATE
    ~cNetGroundVehicleStateMessage();
#else
    ~cNetGroundVehicleStateMessage() {}
#endif
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);

    static cNetGroundVehicleStateMessageBase& readNew(cBitStream* stream);
};

#endif
