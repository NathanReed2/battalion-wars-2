// Lobby message base; the interface base follows.
#ifndef GAME_CNETSURFACEVEHICLESTATEMESSAGE_H
#define GAME_CNETSURFACEVEHICLESTATEMESSAGE_H

#include "game/net/cNetUnitStateMessage.h"
#include "game/net/sNetByteList.h"

class cNetSurfaceVehicleStateMessage : public cNetUnitStateMessage {
public:
    cNetSurfaceVehicleStateMessage() : mAimYaw(0.0f) {
        for (int i = 0; i < 9; i++) {
            mBytes.mTargetIds[i] = 0xFF;
        }
        mBytes.mCount = 0;
    }
    // dispatch inherited
    void write(cBitStream* stream) const;
    void read(cBitStream* stream);

  f32 mAimYaw;                  // [-pi, pi] in 8 bits, wrapped by 2 pi on write
  sNetByteList mBytes;         // the constructor sets 9 bytes to 0xFF and the count to 0
  u8 mbOnCarrier;                   // bool
};

#endif
