// The lobby's listener (primary base) and environment (secondary base), as the session builds them
// (a function-local static). The environment methods read KNET's player list.
#ifndef GAME_CNETLOBBYLINK_H
#define GAME_CNETLOBBYLINK_H

#include "game/net/cNetLobbyListener.h"
#include "game/net/cNetLobbyEnvInterface.h"
#include "game/net/cKNETWiiSession.h"
#include "game/net/cNetMessageDispatcher.h"

class cNetLobbyLink : public cNetLobbyListener, public cNetLobbyEnvInterface {
public:
    cNetLobbyLink(cKNETWiiSession* knet, cNetMessageDispatcher* pool) : mpKnet(knet), mpPool(pool) {}

    // cNetLobbyListener
    virtual void selectMap(u8 map);
    virtual void requestExit();
    virtual void sendState(int state, char a, char b, char c, sNetMask mask);
    virtual void sendEvent(int type, int arg, sNetMask mask);
    virtual void sendPlayerInfo(sNetMask mask);
    virtual void sendLeaving(sNetMask mask);
    // cNetLobbyEnvInterface
    virtual u32 getPlayersPresent();
    virtual u32 getPlayersExpected();
    virtual bool isPlayerPresent(int player);
    virtual int getLocalPlayer();
    virtual bool isHost();
    virtual sNetMask getRemotePlayers();
    virtual u8 getChosenMap();
    virtual void setChoice1(s8 value, int player);
    virtual void setChoice2(s8 value, int player);
    virtual void setChoice3(s8 value, int player);
    virtual char getChoice1(int player);
    virtual char getChoice2(int player);
    virtual char getChoice3(int player);
    virtual void pickSide();
    virtual sNetMask getPending(u32 id);

  cKNETWiiSession* mpKnet;
  cNetMessageDispatcher* mpPool;            // KNET's message registry, first argument of the send call
};

#endif
