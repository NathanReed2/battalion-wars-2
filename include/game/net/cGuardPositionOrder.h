// A behaviour of the base cGuardOrder: it aims at a
// position (the given one or its owner's) and, for a character that its controller reports on, queues an action
// instead of the base update.
#ifndef GAME_CGUARDPOSITIONORDER_H
#define GAME_CGUARDPOSITIONORDER_H

#include "game/gtypes.h"
#include "game/net/cGuardOrder.h"

class cGuardPositionOrder : public cGuardOrder {
public:
    cGuardPositionOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 height);
    virtual bool update(f32 dt);
    virtual int isDefensive() const;
    virtual int sendOrderTo(cWorldObject* receiver) const;
    virtual bool shouldAttackThreat(cOrderUnit*, bool flag);
    virtual ~cGuardPositionOrder();
};

#endif
