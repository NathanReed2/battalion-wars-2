// A local (not networked) object event with one byte, sent through the object's message queue.
// Built by the KNET receiver; its own dispatch slot takes a type id on first use like the net messages.
#ifndef GAME_CDESPAWNMESSAGE_H
#define GAME_CDESPAWNMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cDespawnMessage {
public:
    NET_MSG_DISPATCH()

  u8 mbKeepOnMap;
};

#endif
