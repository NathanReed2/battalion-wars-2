// Network message (two bytes), type id 34. (De)serialises its fields on the KNET bit stream.
#ifndef GAME_CNETINSTALLATIONARMYMESSAGE_H
#define GAME_CNETINSTALLATIONARMYMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetMessage.h"

class cNetInstallationArmyMessage : public cNetMessage {
public:
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    static cNetInstallationArmyMessage* readNew(cBitStream* stream);

  u8 mTypeSlotIndex;
  u32 mArmy;
};

#endif
