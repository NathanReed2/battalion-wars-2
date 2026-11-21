// Network message. Type id from cNetCharacterStateMessageBase::getType.
#ifndef GAME_CNETCHARACTERSTATEMESSAGE_H
#define GAME_CNETCHARACTERSTATEMESSAGE_H

#include "game/net/cNetUnitStateMessage.h"
#include "game/net/cNetCharacterStateMessageBase.h"

class cNetCharacterStateMessage : public cNetUnitStateMessage, public cNetCharacterStateMessageBase {
public:
    cNetCharacterStateMessage() : mCharacterMode(0) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetCharacterStateMessageBase& readNew(cBitStream* stream);

  s32 mCharacterMode;
};

#endif
