// Network message. Type id from cNetThrowUnitMessageBase::getType.
#ifndef GAME_CNETTHROWUNITMESSAGE_H
#define GAME_CNETTHROWUNITMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetThrowUnitMessageBase.h"

class cNetThrowUnitMessage : public cNetObjectMessage, public cNetThrowUnitMessageBase {
public:
    cNetThrowUnitMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetThrowUnitMessageBase& readNew(cBitStream* stream);

  u8 mUnitId;
  u32 : 32;  // the message copies skip it
  f32 mImpulseX;  // [-128, 127] in 16 bits
  f32 mImpulseY;  // [0, 63] in 16 bits
  f32 mImpulseZ;  // [-128, 127] in 16 bits
  f32 mImpulseW;  // not sent; copied by the receiver
};

#endif
