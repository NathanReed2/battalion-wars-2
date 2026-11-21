// Network message. Type id from cNetPickupRemoveMessageBase::getType.
#ifndef GAME_CNETPICKUPREMOVEMESSAGE_H
#define GAME_CNETPICKUPREMOVEMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetPickupRemoveMessageBase.h"

class cNetPickupRemoveMessage : public cNetObjectMessage, public cNetPickupRemoveMessageBase {
public:
    cNetPickupRemoveMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);

    static cNetPickupRemoveMessageBase& readNew(cBitStream* stream);
};

#endif
