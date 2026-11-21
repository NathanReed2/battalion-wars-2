// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CCOWERORDERMESSAGE_H
#define GAME_CCOWERORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cCowerOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
