// Network message. Type id from cNetCutsceneSkipMessageBase::getType.
#ifndef GAME_CNETCUTSCENESKIPMESSAGE_H
#define GAME_CNETCUTSCENESKIPMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetCutsceneSkipMessageBase.h"

class cNetCutsceneSkipMessage : public cNetObjectMessage, public cNetCutsceneSkipMessageBase {
public:
    cNetCutsceneSkipMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetCutsceneSkipMessageBase& readNew(cBitStream* stream);

  u32 mState;  // [0, 2]: three values
};

#endif
