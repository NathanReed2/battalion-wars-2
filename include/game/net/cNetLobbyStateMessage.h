// Lobby state message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETLOBBYSTATEMESSAGE_H
#define GAME_CNETLOBBYSTATEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetLobbyStateMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetLobbyStateMessage* readNew(cBitStream* stream);

  u8 mState;                         // lobby state of the sender (eNetLobbyState)
  s8 mChoice1;                       // the sender's three lobby choices (cNetLobbyEnvInterface::getChoice1..3)
  s8 mChoice2;
  s8 mChoice3;
};

#endif
