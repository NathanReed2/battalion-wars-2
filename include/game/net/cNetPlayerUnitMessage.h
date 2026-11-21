// One slot of the player table (cNetPlayerUnits, 4 slots + 1): a flag and the net object id of the player's object (0xFF = none).
// Type 0x24.
#ifndef GAME_CNETPLAYERUNITMESSAGE_H
#define GAME_CNETPLAYERUNITMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetMessage.h"

class cBitStream;

class cNetPlayerUnitMessage : public cNetMessage {
public:
    static cNetPlayerUnitMessage* readNew(cBitStream* stream);
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();

    bool hasObject() const { return mObjectId != 0xFF; }

  u8 mFlag;
  u8 mObjectId;
};

#endif
