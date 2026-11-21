// Local object event with a position, sent by the KNET receiver.
#ifndef GAME_CEXITCARRIERMESSAGE_H
#define GAME_CEXITCARRIERMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"
#include "game/net/cOrderMessage.h"

class cExitCarrierMessage : public cOrderMessage {
public:
    cExitCarrierMessage(const f32* position)
        : mPlayerController(0), mDirectionX(position[0]), mDirectionY(position[1]), mDirectionZ(position[2]), mDirectionW(position[3]), mJumpScale(1.0f), mbBackwards(0), mExitScale(0.0f), mbEject(0)
    {
        mFlag10 = 0;
    }
    cExitCarrierMessage(const f32* position, f32 value28, bool value2C, f32 value30, u8 value34)
        : mPlayerController(0), mDirectionX(position[0]), mDirectionY(position[1]), mDirectionZ(position[2]), mDirectionW(position[3]), mJumpScale(value28), mbBackwards(value2C), mExitScale(value30), mbEject(value34)
    {
        mFlag10 = 0;
    }
    ~cExitCarrierMessage() {}

    static int typeId()
    {
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    void send(cMsgQueue* queue) { msgQueueDispatch(queue, this, typeId()); }
    virtual void dispatch(void* listeners) { msgQueueDispatch(listeners, this, typeId()); }
    virtual void* create(cOrderUnit*, void*) const { return 0; }   // pure in cOrderMessage

  u32 mPlayerController;                          // cleared by the constructor
  f32 mDirectionX;
  f32 mDirectionY;
  f32 mDirectionZ;
  f32 mDirectionW;
  f32 mJumpScale;
  bool mbBackwards;                         // cOccupySeatOrder::onMessage hands the byte on as its bool flag
  f32 mExitScale;
  u8 mbEject;
};

#endif
