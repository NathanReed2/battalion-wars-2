// Network message. Type id from cNetCoopMarkerAnswerMessageBase::getType.
#ifndef GAME_CNETCOOPMARKERANSWERMESSAGE_H
#define GAME_CNETCOOPMARKERANSWERMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessageBase.h"

class cNetCoopMarkerAnswerMessage : public cNetObjectMessage, public cNetCoopMarkerAnswerMessageBase {
public:
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetCoopMarkerAnswerMessageBase& readNew(cBitStream* stream);

  u8 mbAgree;  // bool
};

#endif
