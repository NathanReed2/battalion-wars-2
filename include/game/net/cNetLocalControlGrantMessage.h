// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETLOCALCONTROLGRANTMESSAGE_H
#define GAME_CNETLOCALCONTROLGRANTMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetLocalControlGrantMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetLocalControlGrantMessage* readNew(cBitStream* stream);

  u8 mObjectId;
};

#endif
