// Network message. Type id from cNetDamageMessageBase::getType.
#ifndef GAME_CNETDAMAGEMESSAGE_H
#define GAME_CNETDAMAGEMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetDamageMessageBase.h"

class cNetDamageMessage : public cNetObjectMessage, public cNetDamageMessageBase {
public:
    cNetDamageMessage() : mDamage(0.0f) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetDamageMessageBase& readNew(cBitStream* stream);

  f32 mDamage;  // raw
  u8 mAttackerId;  // 8 bits
};

#endif
