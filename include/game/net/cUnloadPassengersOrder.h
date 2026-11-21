// A short behaviour of a unit: the order cUnloadPassengersOrderMessage (sent by hasPassengers in scriptBindings)
// creates it; it calls the unit's unload virtual once with its two flags. Handler list (none).
#ifndef GAME_CUNLOADPASSENGERSORDER_H
#define GAME_CUNLOADPASSENGERSORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

extern cMsgClassId gUnloadPassengersOrderMsgClassId;                // handler list of this class (parent: the base's list), no handlers

class cUnloadPassengersOrder : public cOrder {
public:
    cUnloadPassengersOrder(cOrderUnit* owner, u8 flagA, u8 flagB);
    virtual ~cUnloadPassengersOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int getOrderType() const;

  u8 mFlagA;                           // the constructor's flagA; 1 when the owner is a capture point
  u8 mFlagB;
  u8 pad_52[6];
};

#endif
