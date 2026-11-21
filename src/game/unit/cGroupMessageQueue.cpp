// The message queue of a unit group: it hands every order and AI message sent to the group on to the queue of each unit of the group.
#include "game/cGroupMessageQueue.h"
#include "game/sUnitGroupData.h"
#include "game/cUnit.h"
#include "game/net/cMsgNode.h"
#include "game/net/event_ids.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cAIAttackStyleMessage.h"
#include "game/net/cAIMoveStyleMessage.h"

// slot 0 of every message class
struct sDispatchableMessage {
    virtual void dispatch(cMsgQueue* queue) = 0;
};

bool cGroupMessageQueue::onMessage(cAttackTargetOrderMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cFollowObjectOrderMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cEnterVehicleOrderMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cGoToAreaOrderMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cFollowWaypointOrderMessage* message) {
    forward(message);
    return true;
}

void cGroupMessageQueue::forward(void* message) {
    for (cUnit* unit = mpGroup->getFirst(); unit; unit = mpGroup->getNext()) {
        static_cast<sDispatchableMessage*>(message)->dispatch(&static_cast<cMsgQueue&>(*unit));
    }
}

bool cGroupMessageQueue::onMessage(cEnterCapturePointOrderMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cAIAttackStyleMessage* message) {
    forward(message);
    return true;
}

bool cGroupMessageQueue::onMessage(cAIMoveStyleMessage* message) {
    forward(message);
    return true;
}

cMsgClassId gGroupMessageQueueMsgClassId(&gMsgQueueMsgClassId);

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself: the id is evaluated inside the constructor, after the member pointer is
// bound.
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// The message classes' type ids: the guard and id statics of each class (event_ids.h; the AI messages keep theirs in typeId()).
template <> inline s32 msgTypeId<cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline s32 msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cAIAttackStyleMessage>() { return cAIAttackStyleMessage::typeId(); }
template <> inline s32 msgTypeId<cAIMoveStyleMessage>() { return cAIMoveStyleMessage::typeId(); }
template <> inline s32 msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }

// the handlers of the eight message classes
static cMsgNode<cGroupMessageQueue, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cAIAttackStyleMessage> sAIAttackStyleMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cAIMoveStyleMessage> sAIMoveStyleMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
static cMsgNode<cGroupMessageQueue, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gGroupMessageQueueMsgClassId, &cGroupMessageQueue::onMessage);
