// Network message. Type id from cNetSlotVacateMessageBase::getType.
#ifndef GAME_CNETSLOTVACATEMESSAGE_H
#define GAME_CNETSLOTVACATEMESSAGE_H

#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetSlotVacateMessageBase.h"

class cNetSlotVacateMessage : public cNetObjectMessage, public cNetSlotVacateMessageBase {
public:
    cNetSlotVacateMessage() : mbHolderIsObject(1), mHolderId(0xFF), mSlot(-1), mbNotifyHolder(0) {}
    static int typeId() {                              // one id per class: dispatch and the handler tables read it
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* ctx) {
        msgQueueDispatch(ctx, this, typeId());
    }
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    static cNetSlotVacateMessageBase& readNew(cBitStream* stream);

  u8 mbHolderIsObject;  // selects the ranges of the holder id and the slot
  u16 mHolderId;  // [0, 254] or [0, 2046]
  s8 mSlot;  // [0, 9] or [0, 3]
  u8 mbNotifyHolder;  // bool
};

#endif
