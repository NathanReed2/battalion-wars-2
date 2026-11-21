// Network message interface: getType is defined in cNetGame; write and read are implemented by
// the message class.
#ifndef GAME_CNETWATERVEHICLESTATEMESSAGEBASE_H
#define GAME_CNETWATERVEHICLESTATEMESSAGEBASE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetWaterVehicleStateMessageBase : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const = 0;
    virtual void read(cBitStream* stream) = 0;
    virtual int getType();
    ~cNetWaterVehicleStateMessageBase() {}
};

#endif
