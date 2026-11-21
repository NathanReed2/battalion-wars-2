// Network message. Type id from cNetMotionMessageBase::getType.
#ifndef GAME_CNETMOTIONMESSAGE_H
#define GAME_CNETMOTIONMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/sNetVec3.h"
#include "game/net/cNetMotionMessageBase.h"

class cNetMotionMessage : public cNetObjectMessage, public cNetMotionMessageBase {
public:
    cNetMotionMessage() {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetMotionMessageBase& readNew(cBitStream* stream);

  sNetVec3 mPosition;  // x, z in [-2048, 2048], y in [0, 1024], 16 bits each; copied as words
  f32 mHeading;  // [-pi, pi] in 8 bits
  sNetVec3 mVelocity;  // [-100, 100] in 16 bits each
};

#endif
