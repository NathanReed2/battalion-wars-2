// Network message about a unit running over a character, sent by the vehicle controllers and
// the collision response.
#ifndef GAME_CRUNOVERWARNINGMESSAGE_H
#define GAME_CRUNOVERWARNINGMESSAGE_H

#include "game/cEntity.h"
#include "game/net/cNetObjectMessage.h"      // msgQueueDispatch (delivers the message to the channel), gNetTypeCounter
#include "game/net/event_ids.h"         // getEventTypeId, the id and its guard

class cRunOverWarningMessage {
public:
    cRunOverWarningMessage(cEntity* sender) : mSender(sender) {}
    virtual void dispatch(void* channel) {
        msgQueueDispatch(channel, this, getEventTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId));
    }

  cEntity* mSender;     // the unit
};

#endif
