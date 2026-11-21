// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CGUARDPOSITIONORDERMESSAGE_H
#define GAME_CGUARDPOSITIONORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cGuardPositionOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
