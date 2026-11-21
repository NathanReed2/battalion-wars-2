// Network message. Type id from cNetDestroyableKillMessageBase::getType.
#ifndef GAME_CNETDESTROYABLEKILLMESSAGE_H
#define GAME_CNETDESTROYABLEKILLMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetDestroyableKillMessageBase.h"

class cNetDestroyableKillMessage : public cNetObjectMessage, public cNetDestroyableKillMessageBase {
public:
    cNetDestroyableKillMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetDestroyableKillMessageBase& readNew(cBitStream* stream);

  u16 mIndex;
};

#endif
