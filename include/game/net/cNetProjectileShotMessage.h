// Network message. Type id from cNetProjectileShotMessageBase::getType.
#ifndef GAME_CNETPROJECTILESHOTMESSAGE_H
#define GAME_CNETPROJECTILESHOTMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetProjectileShotMessageBase.h"
#include "game/sVector4.h"
#include "game/net/sNetVec4.h"

class cNetProjectileShotMessage : public cNetObjectMessage, public cNetProjectileShotMessageBase {
public:
    cNetProjectileShotMessage() : mTargetObjectId(0xFF), mVelocityX(0.0f), mVelocityY(0.0f), mVelocityZ(0.0f), mVelocityW(0.0f), mMuzzle(0), mSeat(0), mDamageFactor(1.0f), mChargeScale(1.0f), mPowerLimit(1.0f) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetProjectileShotMessageBase& readNew(cBitStream* stream);

  u8 mTargetObjectId;
  u32 : 32;  // the message copies skip it
  f32 mVelocityX;  // raw
  f32 mVelocityY;  // raw
  f32 mVelocityZ;  // raw
  f32 mVelocityW;  // raw
  u8 mMuzzle;  // [0, 7], sent only when not 0
  u8 mSeat;  // [0, 9], sent only when not 255
  u8 mbHasLaunchPosition;  // true: the launch position is sent, false: it is gOrigin
  u32 : 32;  // the message copies skip it
  sNetVec4 mLaunchPosition;  // x, y, z; w is 1
  f32 mDamageFactor;  // raw
  f32 mChargeScale;  // raw
  f32 mPowerLimit;  // raw
};

#endif
