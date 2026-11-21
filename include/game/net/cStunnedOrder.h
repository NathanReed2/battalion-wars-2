// A behaviour of a unit that plays an effect and
// two animations in turn, with a countdown between them.
#ifndef GAME_CSTUNNEDORDER_H
#define GAME_CSTUNNEDORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cStunnedOrder : public cOrder {
public:
    cStunnedOrder(cOrderUnit* owner, f32 time);
    virtual ~cStunnedOrder();
    virtual bool update(f32);
    virtual bool mayRecordPosition();                            // returns 0
    virtual int getOrderType() const;                             // returns 22

  f32 mTime;                           // seconds left of state 1
  s32 mState;
};

#endif
