// Network message. Type id from cNetAirVehicleMotionMessageBase::getType.
#ifndef GAME_CNETAIRVEHICLEMOTIONMESSAGE_H
#define GAME_CNETAIRVEHICLEMOTIONMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetAirVehicleMotionMessageBase.h"
#include "game/net/sNetVec4.h"

class cNetAirVehicleMotionMessage : public cNetObjectMessage, public cNetAirVehicleMotionMessageBase {
public:
    cNetAirVehicleMotionMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetAirVehicleMotionMessageBase& readNew(cBitStream* stream);

  sNetVec4 mPosition;  // x, y, z; w is 1
  sNetVec4 mVelocity;  // x, y, z; w is 1
  f32 mRotation[4];  // four floats, copied as words
};

#endif
