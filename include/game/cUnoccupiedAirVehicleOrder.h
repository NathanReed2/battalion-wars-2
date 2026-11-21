// The order of a unit that flies, derived from cUnoccupiedOrder; only the destructor and the per-frame update differ.
#ifndef GAME_CUNOCCUPIEDAIRVEHICLEORDER_H
#define GAME_CUNOCCUPIEDAIRVEHICLEORDER_H

#include "game/cUnoccupiedOrder.h"

class cUnoccupiedAirVehicleOrder : public cUnoccupiedOrder {
public:
    cUnoccupiedAirVehicleOrder(cOrderUnit* unit);
    virtual ~cUnoccupiedAirVehicleOrder();
    virtual bool update(f32 time);

  u8 mFirstFrame;                              // 1 at construction; cleared after the first update
  u8 pad_51[7];
};

#endif
