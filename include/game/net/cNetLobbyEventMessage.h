// Lobby event message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETLOBBYEVENTMESSAGE_H
#define GAME_CNETLOBBYEVENTMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetLobbyEventMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetLobbyEventMessage* readNew(cBitStream* stream);

  u8 mType;                          // lobby event (eNetLobbyState)
  u8 mArg;                           // the map for LOBBY_LEVEL / LOBBY_SWAPPING
  u8 mQuitLocal;                     // LOBBY_QUIT from the host: its cNetGame quit flags
  u8 mQuitRemote;
};

#endif
