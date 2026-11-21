// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CATTACKTARGETORDERMESSAGE_H
#define GAME_CATTACKTARGETORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cAttackTargetOrderMessage : public cOrderMessage {
public:
    cAttackTargetOrderMessage() {}
    cAttackTargetOrderMessage(cOrderUnit* target, sUnitGroup group, cOrderUnit* owner, bool flag);
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;
};

#endif
