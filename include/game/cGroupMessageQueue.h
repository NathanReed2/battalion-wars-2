// The message queue of a unit group. The orders and AI messages
// that scripts send to a group arrive here and are handed on to the queue of every unit of the group (cGroupMessageQueue).
#ifndef GAME_CGROUPMESSAGEQUEUE_H
#define GAME_CGROUPMESSAGEQUEUE_H

#include "game/net/cMsgQueue.h"
#include "game/net/cMsgNode.h"

struct sUnitGroupData;
class cMsgClassId;
class cAttackTargetOrderMessage;
class cFollowObjectOrderMessage;
class cEnterVehicleOrderMessage;
class cGoToAreaOrderMessage;
class cEnterCapturePointOrderMessage;
class cAIAttackStyleMessage;
class cAIMoveStyleMessage;
class cFollowWaypointOrderMessage;

extern cMsgClassId gGroupMessageQueueMsgClassId;                // this queue's class descriptor (parent gMsgQueueMsgClassId)

class cGroupMessageQueue : public cMsgQueue {
public:
    cGroupMessageQueue(sUnitGroupData*);                   // inline in sUnitGroupData's constructor
    virtual ~cGroupMessageQueue();
    virtual void* getClassId();

    // The handlers registered for the eight message classes; each forwards its message to the units.
    MSG_HANDLER(cGroupMessageQueue, cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cAIAttackStyleMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cAIMoveStyleMessage, onMessage)
    MSG_HANDLER(cGroupMessageQueue, cFollowWaypointOrderMessage, onMessage)

    // Every message class has dispatch(queue) as its first virtual (cMsgQueue.h NET_MSG_DISPATCH): the message is
    // delivered to the queue of each unit of the group. The classes share no base, hence the void*.
    void forward(void*);

  sUnitGroupData* mpGroup;         // the group the queue belongs to
};

#endif
