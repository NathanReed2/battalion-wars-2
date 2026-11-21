// Network message interface: write and read are implemented by the concrete message classes; getType returns the id 28.
#ifndef GAME_CNETSLOTOCCUPANTMESSAGEBASE_H
#define GAME_CNETSLOTOCCUPANTMESSAGEBASE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetSlotOccupantMessageBase : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const = 0;
    virtual void read(cBitStream* stream) = 0;
    virtual int getType();
};

#endif
