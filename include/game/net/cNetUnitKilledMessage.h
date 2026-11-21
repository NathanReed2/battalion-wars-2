// Network message: a unit was killed.
#ifndef GAME_CNETUNITKILLEDMESSAGE_H
#define GAME_CNETUNITKILLEDMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetMessage.h"

class cBitStream;

class cNetUnitKilledMessage : public cNetMessage {
public:
    static cNetUnitKilledMessage* readNew(cBitStream* stream);
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();

  u8 mVictimId;
  u8 mKillerId;
  u8 mbAwardDeathScore;
  u8 mSequence;
};

#endif
