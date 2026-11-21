// Interface the lobby (cNetLobby) uses to ask about the players and the match (15 pure virtuals), second
// base of cNetLobbyLink.
#ifndef GAME_CNETLOBBYENVINTERFACE_H
#define GAME_CNETLOBBYENVINTERFACE_H

#include "game/gtypes.h"
#include "game/net/knet_mask.h"

class cNetLobbyEnvInterface {
public:
    virtual u32 getPlayersPresent() = 0;
    virtual u32 getPlayersExpected() = 0;
    virtual int getLocalPlayer() = 0;
    virtual bool isPlayerPresent(int player) = 0;
    virtual bool isHost() = 0;
    virtual sNetMask getRemotePlayers() = 0;
    virtual u8 getChosenMap() = 0;
    virtual void setChoice1(s8 value, int player) = 0;
    virtual void setChoice2(s8 value, int player) = 0;
    virtual void setChoice3(s8 value, int player) = 0;
    virtual char getChoice1(int player) = 0;
    virtual char getChoice2(int player) = 0;
    virtual char getChoice3(int player) = 0;
    virtual void pickSide() = 0;
    virtual sNetMask getPending(u32 id) = 0;
};

#endif
