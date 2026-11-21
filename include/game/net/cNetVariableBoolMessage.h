// Network message (blob and flag), type id 37. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETVARIABLEBOOLMESSAGE_H
#define GAME_CNETVARIABLEBOOLMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetVariableBoolMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetVariableBoolMessage* readNew(cBitStream* stream);

  u32 mPlayer;
  char mName[0x20];       // filled by the senders with strncpy
  bool mbValue;                // the value: a bit on the wire, setNetVariable's bool
};

#endif
