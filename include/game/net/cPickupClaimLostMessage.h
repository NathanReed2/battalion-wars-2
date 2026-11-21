// Message class posted
// when the holder of a pickup's army slots takes a new unit; behaviours drop their target when it is the holder.
#ifndef GAME_CPICKUPCLAIMLOSTMESSAGE_H
#define GAME_CPICKUPCLAIMLOSTMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // msgQueueDispatch, gNetTypeCounter

class cOrderUnit;

class cPickupClaimLostMessage {
public:
    // the type id's statics are defined with cPickup
    static int typeId() {
        static int sTypeId = ++gNetTypeCounter;
        return sTypeId;
    }
    virtual void dispatch(void* queue);                     // defined in cPickup

  cOrderUnit* mpHolder;                         // the object whose slot changed
};

#endif
