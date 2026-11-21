// Network message. Type id from cNetPickupDropMessageBase::getType.
#ifndef GAME_CNETPICKUPDROPMESSAGE_H
#define GAME_CNETPICKUPDROPMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/sVector4.h"
#include "game/net/cNetPickupDropMessageBase.h"

class cNetPickupDropMessage : public cNetObjectMessage, public cNetPickupDropMessageBase {
public:
    cNetPickupDropMessage() : mBaseIndex(0xFF), mPosition(gOrigin), mVelocity(gOrigin), mbAirDrop(0) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetPickupDropMessageBase& readNew(cBitStream* stream);

  u8 mBaseIndex;
  u32 : 32;  // not copied by the message's copy
  sVector4 mPosition;  // x, y, z raw (w not sent)
  sVector4 mVelocity;  // x, y, z in [-31, 31], 8 bits (w not sent)
  u8 mbAirDrop;  // bool
  u32 : 32;  // padding
};

#endif
