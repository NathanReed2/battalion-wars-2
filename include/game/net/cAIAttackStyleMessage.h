// A unit AI message (SetUnitAI), sent through a unit's or group's message
// queue; its dispatch slot takes a type id on first use like the net messages (NET_MSG_DISPATCH).
#ifndef GAME_CAIATTACKSTYLEMESSAGE_H
#define GAME_CAIATTACKSTYLEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cAIAttackStyleMessage {
public:
    cAIAttackStyleMessage(u32 value) : mValue(value) {}
    NET_MSG_DISPATCH()

  u32 mValue;
};

#endif
