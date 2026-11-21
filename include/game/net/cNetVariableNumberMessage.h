// Network message (bit blobs), type id 38. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETVARIABLENUMBERMESSAGE_H
#define GAME_CNETVARIABLENUMBERMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetVariableNumberMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetVariableNumberMessage* readNew(cBitStream* stream);

  u32 mPlayer;
  char mName[0x20];       // filled by the senders with strncpy
  f64 mValue;
};

#endif
