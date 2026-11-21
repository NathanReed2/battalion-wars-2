// A float and a byte per net object id (255 ids), sent as one message.
// The net object table keeps four of them (one per player) and sends them when they are not empty.
#ifndef GAME_CNETDAMAGEBATCHMESSAGE_H
#define GAME_CNETDAMAGEBATCHMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetMessage.h"

class cBitStream;
class cNetDamageMessage;
class cNetObjectTable;

class cNetDamageBatchMessage : public cNetMessage {
public:
    static cNetDamageBatchMessage* readNew(cBitStream* stream);
    cNetDamageBatchMessage();
    virtual void write(cBitStream* stream) const;
    virtual void read(cBitStream* stream);
    virtual int getType();
    void clear();
    void add(cNetDamageMessage msg);                     // adds msg's amount for its object id
    int isEmpty() const;
    void dispatchTo(cNetObjectTable* table) const;     // one message per id with an amount

  f32 mAmount[255];                   // per object id
  u8 mValue[255];                     // per object id
    u8 mEmpty;                          // 1 when nothing was added
};

#endif
