// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CCARRIERATTACKORDERMESSAGE_H
#define GAME_CCARRIERATTACKORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cCarrierAttackOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
