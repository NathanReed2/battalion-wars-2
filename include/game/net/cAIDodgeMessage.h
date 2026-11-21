// A unit AI message (SetUnitAI), sent through a unit's or group's message
// queue; its dispatch slot takes a type id on first use like the net messages (NET_MSG_DISPATCH).
#ifndef GAME_CAIDODGEMESSAGE_H
#define GAME_CAIDODGEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cAIDodgeMessage {
public:
    cAIDodgeMessage(bool value) : mValue(value) {}
    NET_MSG_DISPATCH()

  bool mValue;
};

#endif
