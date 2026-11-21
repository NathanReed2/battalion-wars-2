// A unit AI message (SetUnitAI), sent through a unit's or group's message
// queue; its dispatch slot takes a type id on first use like the net messages (NET_MSG_DISPATCH).
#ifndef GAME_CAIMOVESTYLEMESSAGE_H
#define GAME_CAIMOVESTYLEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cAIMoveStyleMessage {
public:
    cAIMoveStyleMessage(u32 value) : mValue(value) {}
    NET_MSG_DISPATCH()

  u32 mValue;
};

#endif
