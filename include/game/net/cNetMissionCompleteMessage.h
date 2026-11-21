// Network message. Type id from cNetMissionCompleteMessageBase::getType.
#ifndef GAME_CNETMISSIONCOMPLETEMESSAGE_H
#define GAME_CNETMISSIONCOMPLETEMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetMissionCompleteMessageBase.h"

class cNetMissionCompleteMessage : public cNetObjectMessage, public cNetMissionCompleteMessageBase {
public:
    cNetMissionCompleteMessage() : mPlayer(0xFF), mbWon(0), mReasonForDefeat(0xFFFF) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetMissionCompleteMessageBase& readNew(cBitStream* stream);

  u8 mPlayer;  // [0, 3]: 2-bit value
  u8 mbWon;  // bool
  u16 mReasonForDefeat;  // 16 bits
};

#endif
