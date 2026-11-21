// Network message. Type id from cNetWaterVehicleStateMessageBase::getType.
#ifndef GAME_CNETWATERVEHICLESTATEMESSAGE_H
#define GAME_CNETWATERVEHICLESTATEMESSAGE_H

#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessageBase.h"

class cNetWaterVehicleStateMessage : public cNetSurfaceVehicleStateMessage, public cNetWaterVehicleStateMessageBase {
public:
    cNetWaterVehicleStateMessage() : mbDive(0), mbBeached(0) {}
#ifdef NETGAME_MESSAGE_SLOTS_LATE
    ~cNetWaterVehicleStateMessage();
#else
    ~cNetWaterVehicleStateMessage() {}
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
    static cNetWaterVehicleStateMessageBase& readNew(cBitStream* stream);

  u8 mbDive;  // bool
  u8 mbBeached;  // bool
};

#endif
