// Network message. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETUNITDEACTIVATEMESSAGE_H
#define GAME_CNETUNITDEACTIVATEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetUnitDeactivateMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetUnitDeactivateMessage* readNew(cBitStream* stream);

  u8 mUnitId;
  u8 mbKeepOnMap;
};

#endif
