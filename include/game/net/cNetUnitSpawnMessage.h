// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETUNITSPAWNMESSAGE_H
#define GAME_CNETUNITSPAWNMESSAGE_H

#include "game/gtypes.h"
#include "game/net/sNetVec4.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetUnitSpawnMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetUnitSpawnMessage* readNew(cBitStream* stream);

  s32 mKind;
  u8 mUnitId;
  u8 mTargetId;
  u32 : 32;  // not copied by the message copies
  sNetVec4 mBlock;   // copied as one block by cNetObjectTable's senders and receivers
  u32 mCount;
  u8 mUnitIds[0xA];
};

#endif
