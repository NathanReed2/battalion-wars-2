// cOccupySeatOrder's derived behaviour: on top of
// the base it frees the owner's character state and adjusts its placement matrix (adjustOwnerPlacement).
#ifndef GAME_COCCUPYCARRIERORDER_H
#define GAME_COCCUPYCARRIERORDER_H

#include "game/net/cOccupySeatOrder.h"

struct sMatrix;

class cOccupyCarrierOrder : public cOccupySeatOrder {
public:
    cOccupyCarrierOrder(cOrderUnit* owner, cOrderUnit* target);
    virtual ~cOccupyCarrierOrder();
    virtual bool update(f32);
    virtual bool adjustOwnerPlacement(sMatrix* placement) const;

  u8 mbFirstUpdate;
  u8 pad_71[7];
};

#endif
