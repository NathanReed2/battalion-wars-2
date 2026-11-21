// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETLOBBYLEAVEMESSAGE_H
#define GAME_CNETLOBBYLEAVEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetLobbyLeaveMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetLobbyLeaveMessage* readNew(cBitStream* stream);

};

#endif
