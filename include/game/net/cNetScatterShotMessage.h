// Network message. Type id from cNetScatterShotMessageBase::getType.
#ifndef GAME_CNETSCATTERSHOTMESSAGE_H
#define GAME_CNETSCATTERSHOTMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetScatterShotMessageBase.h"

class cNetScatterShotMessage : public cNetObjectMessage, public cNetScatterShotMessageBase {
public:
    cNetScatterShotMessage() : mTargetObjectId(0xFF), mScatterX(0.0f), mScatterY(0.0f), mMuzzle(0), mSeat(0) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetScatterShotMessageBase& readNew(cBitStream* stream);

  u8 mTargetObjectId;
  f32 mScatterX;  // [-1, 1] in 4 bits
  f32 mScatterY;  // [-1, 1] in 4 bits
  u8 mMuzzle;  // [0, 7], sent only when not 0
  u8 mSeat;  // [0, 9], sent only when not 255
};

#endif
