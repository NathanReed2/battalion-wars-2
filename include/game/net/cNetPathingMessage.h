// Network message. Type id from cNetPathingMessageBase::getType.
#ifndef GAME_CNETPATHINGMESSAGE_H
#define GAME_CNETPATHINGMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetPathingMessageBase.h"

class cNetPathingMessage : public cNetObjectMessage, public cNetPathingMessageBase {
public:
    cNetPathingMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);

    static cNetPathingMessageBase& readNew(cBitStream* stream);
};

#endif
