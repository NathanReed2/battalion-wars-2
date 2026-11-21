// A submarine's dive (1) or
// surface (0) message (SubmarineDive, SubmarineSurface). The dispatch is a global function of cWaterVehicle.
#ifndef GAME_CSUBMARINEDIVEMESSAGE_H
#define GAME_CSUBMARINEDIVEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"
#include "game/net/event_ids.h"

extern s8 gSubmarineDiveMessageTypeIdGuard;                    // the type id's guard
extern s32 gSubmarineDiveMessageTypeId;                   // the type id

class cSubmarineDiveMessage {
public:
    cSubmarineDiveMessage(u8 dive) : mDive(dive) {}
    static s32 typeId() { return getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId); }
    virtual void dispatch(cMsgQueue* queue);

  u8 mDive;
};

#endif
