// Network message. Type id from cNetSlotOccupantMessageBase::getType.
#ifndef GAME_CNETSLOTOCCUPANTMESSAGE_H
#define GAME_CNETSLOTOCCUPANTMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetSlotOccupantMessageBase.h"

class cNetSlotOccupantMessage : public cNetObjectMessage, public cNetSlotOccupantMessageBase {
public:
    cNetSlotOccupantMessage() : mbHolderIsObject(1), mHolderId(0xFF), mSlot(-1) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetSlotOccupantMessageBase& readNew(cBitStream* stream);

  u8 mbHolderIsObject;  // selects the ranges of the holder id and the slot
  u16 mHolderId;  // [0, 254] or [0, 2046]
  s8 mSlot;  // [0, 9] or [0, 3]
};

#endif
