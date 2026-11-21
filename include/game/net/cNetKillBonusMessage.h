// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETKILLBONUSMESSAGE_H
#define GAME_CNETKILLBONUSMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetKillBonusMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetKillBonusMessage* readNew(cBitStream* stream);

  u8 mVictimId;
  u8 mKillerId;
};

#endif
