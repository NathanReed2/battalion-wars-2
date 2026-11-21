// Network message. Type id from cNetCoopMarkerPlaceMessageBase::getType.
#ifndef GAME_CNETCOOPMARKERPLACEMESSAGE_H
#define GAME_CNETCOOPMARKERPLACEMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessageBase.h"

class cNetCoopMarkerPlaceMessage : public cNetObjectMessage, public cNetCoopMarkerPlaceMessageBase {
public:
    cNetCoopMarkerPlaceMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetCoopMarkerPlaceMessageBase& readNew(cBitStream* stream);

  u8 mMarkedObjectId;
};

#endif
