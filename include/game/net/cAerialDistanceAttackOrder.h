// cAerialDistanceAttackOrder: a bombing run of the aerial
// attack order cAerialAttackOrder, with its own handler list and the same message handler.
#ifndef GAME_CAERIALDISTANCEATTACKORDER_H
#define GAME_CAERIALDISTANCEATTACKORDER_H

#include "game/gtypes.h"
#include "game/net/cAerialAttackOrder.h"

extern cMsgClassId gAerialDistanceAttackOrderMsgClassId;                // handler list of this class (parent gAerialAttackOrderMsgClassId)

class cAerialDistanceAttackOrder : public cAerialAttackOrder {
public:
    cAerialDistanceAttackOrder(cOrderUnit*, int, cReflect*, f32);   // (owner, kind, target, time)
    virtual ~cAerialDistanceAttackOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    bool onMessage(const cAerialManoeuvreOrderMessage* msg);

    u8 pad_A0[8];
};

#endif
