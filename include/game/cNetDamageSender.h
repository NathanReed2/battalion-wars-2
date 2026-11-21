// Sends the owner's damage network message.
#ifndef GAME_CNETDAMAGESENDER_H
#define GAME_CNETDAMAGESENDER_H

#include "game/gtypes.h"

class cOrderUnit;

class cNetDamageSender {
public:
    cNetDamageSender(cOrderUnit* owner) : mpOwner(owner) {}
    inline virtual ~cNetDamageSender();
    virtual void sendDamage(u8 flag, f32 value);

  cOrderUnit* mpOwner;
};

#endif
