// Network message. Type id from cNetAirVehicleStateMessageBase::getType.
#ifndef GAME_CNETAIRVEHICLESTATEMESSAGE_H
#define GAME_CNETAIRVEHICLESTATEMESSAGE_H

#include "game/net/cNetUnitStateMessage.h"
#include "game/net/cNetAirVehicleStateMessageBase.h"
#include "game/net/sNetByteList.h"

class cNetAirVehicleStateMessage : public cNetUnitStateMessage, public cNetAirVehicleStateMessageBase {
public:
    cNetAirVehicleStateMessage() {
        for (int i = 0; i < 9; i++) {
            mSlotTargetIds.mTargetIds[i] = 0xFF;
        }
        mSlotTargetIds.mCount = 0;
    }
#ifdef NETGAME_MESSAGE_SLOTS_LATE
    ~cNetAirVehicleStateMessage();
#else
    ~cNetAirVehicleStateMessage() {}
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
    static cNetAirVehicleStateMessageBase& readNew(cBitStream* stream);

  u8 mbRolling;  // bool
  sNetByteList mSlotTargetIds;
  s32 mFlightState;
};

#endif
