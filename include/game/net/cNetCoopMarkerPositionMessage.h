// Network message. Type id from cNetCoopMarkerPositionMessageBase::getType.
#ifndef GAME_CNETCOOPMARKERPOSITIONMESSAGE_H
#define GAME_CNETCOOPMARKERPOSITIONMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetCoopMarkerPositionMessageBase.h"

class cNetCoopMarkerPositionMessage : public cNetObjectMessage, public cNetCoopMarkerPositionMessageBase {
public:
    cNetCoopMarkerPositionMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetCoopMarkerPositionMessageBase& readNew(cBitStream* stream);

  f32 mPositionX;  // x, [-2048, 2048] in 16 bits
  f32 mPositionY;  // y, [0, 1024] in 16 bits
  f32 mPositionZ;  // z, [-2048, 2048] in 16 bits
  f32 mPositionW;  // not sent; copied by the receiver
};

#endif
