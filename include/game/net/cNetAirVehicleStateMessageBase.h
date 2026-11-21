// Network message interface: write and read are implemented by the concrete message classes; getType returns the id 11.
#ifndef GAME_CNETAIRVEHICLESTATEMESSAGEBASE_H
#define GAME_CNETAIRVEHICLESTATEMESSAGEBASE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetAirVehicleStateMessageBase : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const = 0;
    virtual void read(cBitStream* stream) = 0;
    virtual int getType();
};

#endif
