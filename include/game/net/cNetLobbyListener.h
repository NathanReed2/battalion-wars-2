// Interface the lobby (cNetLobby) uses to send its state over the network (6 pure virtuals), first base
// of cNetLobbyLink.
#ifndef GAME_CNETLOBBYLISTENER_H
#define GAME_CNETLOBBYLISTENER_H

#include "game/gtypes.h"
#include "game/net/knet_mask.h"

class cNetLobbyListener {
public:
    virtual void selectMap(u8 map) = 0;
    virtual void requestExit() = 0;
    virtual void sendState(int state, char a, char b, char c, sNetMask mask) = 0;
    virtual void sendEvent(int type, int arg, sNetMask mask) = 0;
    virtual void sendPlayerInfo(sNetMask mask) = 0;
    virtual void sendLeaving(sNetMask mask) = 0;
};

#endif
