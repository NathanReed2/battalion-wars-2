// Network message (one float), type id 35. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETTIMERSYNCMESSAGE_H
#define GAME_CNETTIMERSYNCMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetTimerSyncMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetTimerSyncMessage* readNew(cBitStream* stream);

  f32 mTime;                         // the host's clock (cNetLobby::sendTimeSync)
};

#endif
