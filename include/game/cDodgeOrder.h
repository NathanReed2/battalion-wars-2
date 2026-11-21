// A unit's evade order: it aims at the position of
// the object it was given, then once picks a way out (a step sideways, a strafe or a stand-in-place order) and hands it to the unit's
#ifndef GAME_CDODGEORDER_H
#define GAME_CDODGEORDER_H

#include "game/net/cOrder.h"

class cDodgeOrder : public cOrder {
public:
    cDodgeOrder(cOrderUnit* unit, cOrderUnit* target);
    virtual ~cDodgeOrder();
    virtual bool update(f32);
    virtual int getOrderType() const;
};

#endif
