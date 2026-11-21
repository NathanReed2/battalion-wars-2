// Message with no members; cStrategicInstallation sends it when it revives a unit.
// Its type id is the one the handler (cDeathOrder) and the other senders use (event_ids.h).
#ifndef GAME_CUNITREVIVEDMESSAGE_H
#define GAME_CUNITREVIVEDMESSAGE_H

#include "game/net/cMsgQueue.h"
#include "game/net/event_ids.h"

class cUnitRevivedMessage {
public:
    static s32 typeId() { return getEventTypeId(gUnitRevivedMessageTypeIdGuard, gUnitRevivedMessageTypeId); }
    virtual void dispatch(cMsgQueue* queue) { msgQueueDispatch(queue, this, typeId()); }
};

#endif
