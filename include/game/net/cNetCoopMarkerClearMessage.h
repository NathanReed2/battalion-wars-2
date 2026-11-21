// Network message. Type id from cNetCoopMarkerClearMessageBase::getType.
#ifndef GAME_CNETCOOPMARKERCLEARMESSAGE_H
#define GAME_CNETCOOPMARKERCLEARMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetCoopMarkerClearMessageBase.h"

class cNetCoopMarkerClearMessage : public cNetObjectMessage, public cNetCoopMarkerClearMessageBase {
public:
    cNetCoopMarkerClearMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);

    static cNetCoopMarkerClearMessageBase& readNew(cBitStream* stream);
};

#endif
