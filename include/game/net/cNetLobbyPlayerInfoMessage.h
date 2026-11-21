// Player-info message of the lobby. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETLOBBYPLAYERINFOMESSAGE_H
#define GAME_CNETLOBBYPLAYERINFOMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"
#include "game/net/sNetPlayerInfo.h"

class cNetLobbyPlayerInfoMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetLobbyPlayerInfoMessage* readNew(cBitStream* stream);

  sNetPlayerInfo mInfo;
};

#endif
