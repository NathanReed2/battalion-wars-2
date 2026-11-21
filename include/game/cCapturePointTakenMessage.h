// The message a capture point sends to the message queues within 40 of it when a unit takes it (through
// msgQueueVisitObjectsInRadius): the taking unit's army. Its type id pair belongs to
// cUnit, which registers the handler (gCapturePointTakenMessageTypeIdGuard / gCapturePointTakenMessageTypeId).
#ifndef GAME_CCAPTUREPOINTTAKENMESSAGE_H
#define GAME_CCAPTUREPOINTTAKENMESSAGE_H

#include "game/cMsgQueueVisitor.h"

class cCapturePointTakenMessage : public cMsgQueueVisitor {
public:
    cCapturePointTakenMessage(s32 army) : mArmy(army) {}
    virtual void visit(cMsgQueue* queue);   // dispatches itself to the queue under its type id

  s32 mArmy;                    // the taking unit's mOwnerArmy
};

#endif
