// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETUNITREVIVEMESSAGE_H
#define GAME_CNETUNITREVIVEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/sNetVec4.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetUnitReviveMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetUnitReviveMessage* readNew(cBitStream* stream);

  u8 mUnitId;
  u8 mSequence;
  u8 mbHasSpot;
  sNetVec4 mBlock;   // copied as one block by cNetObjectTable's senders and receivers
};

#endif
