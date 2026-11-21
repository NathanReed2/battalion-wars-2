// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CVICTORYDANCEORDERMESSAGE_H
#define GAME_CVICTORYDANCEORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cVictoryDanceOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
