// Message class with one virtual, the dispatch,
// and no members: the troop's movement controller posts it to its unit when the unit
// falls more than two units below the probe start; the behaviours cVictoryDanceOrder, cDeathOrder and cOccupySeatOrder
// handle it.
#ifndef GAME_CFALLINGMESSAGE_H
#define GAME_CFALLINGMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // msgQueueDispatch
#include "game/net/event_ids.h"              // getEventTypeId, the id's guard gFallingMessageTypeIdGuard and id gFallingMessageTypeId

class cFallingMessage {
public:
    static s32 typeId() { return getEventTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
    virtual void dispatch(void* queue);          // defined in cTroopMovementController
};

#endif
