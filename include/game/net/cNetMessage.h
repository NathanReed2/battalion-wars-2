// Abstract network message (write, read, getType all pure): second base of the lobby messages that define their own getType.
#ifndef GAME_NET_CNETMESSAGE_H
#define GAME_NET_CNETMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"

class cNetMessage {
public:
    virtual void write(cBitStream* stream) const = 0;
    virtual void read(cBitStream* stream) = 0;
    virtual int getType() = 0;
};

#endif
