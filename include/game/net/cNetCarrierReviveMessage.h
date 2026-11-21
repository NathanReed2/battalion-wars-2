// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETCARRIERREVIVEMESSAGE_H
#define GAME_CNETCARRIERREVIVEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/sNetVec4.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetCarrierReviveMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetCarrierReviveMessage* readNew(cBitStream* stream);

  u8 mCarrierId;
  u8 mSequence;
  u8 mbHasSpot;
  sNetVec4 mBlock;   // copied as one block by cNetObjectTable's senders and receivers
  u32 mCount;
  u8 mUnitIds[0xA];
};

#endif
