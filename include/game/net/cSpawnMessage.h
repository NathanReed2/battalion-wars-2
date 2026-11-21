// Local object event without fields, sent by the KNET receiver.
#ifndef GAME_CSPAWNMESSAGE_H
#define GAME_CSPAWNMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cSpawnMessage {
public:
    NET_MSG_DISPATCH()
};

#endif
