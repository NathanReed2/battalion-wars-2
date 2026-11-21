// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CWAITORDERMESSAGE_H
#define GAME_CWAITORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cWaitOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
