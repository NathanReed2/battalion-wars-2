// Message object sent to a unit's message queue (one virtual; built on the stack).
// The virtual delivers the message under a fresh id.
#ifndef GAME_CDAMAGEDMESSAGE_H
#define GAME_CDAMAGEDMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"      // msgQueueDispatch (delivers the message to the queue), gNetTypeCounter

class cNetObject;

class cDamagedMessage {
public:
    cDamagedMessage() : mAmount(0.0f), mpSource(0), mFlag14(0), mFlag15(1), mFlag16(1) {}
    cDamagedMessage(cNetObject* source, u8 flag16)
        : mAmount(0.0f), mpSource(source), mFlag14(1), mFlag15(1), mFlag16(flag16) {}
    cDamagedMessage(bool local);                          // (cBraceOrder defines it: flag 15 is the owner's !mRemote)
    cDamagedMessage(cNetObject* source, bool flag14, bool flag15);   // inline in cCharacter
    cDamagedMessage(cNetObject* source, bool flag14, bool flag15, f32 amount);   // inline in cUnit
    static int typeId() {                   // the handler tables read it too
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void send(void* queue)
#ifndef CAIRVEHICLE_COPIES_LATE
    {
        msgQueueDispatch(queue, this, typeId());
    }
#else
    ;
#endif

  float mAmount;
  cNetObject* mpSource;        // 0 here; the other object
  u8 mFlag14;
  u8 mFlag15;
  u8 mFlag16;
};

#endif
