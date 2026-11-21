// A cGoToAreaOrder with three slots changed.
#ifndef GAME_CRETURNTOPOSITIONORDER_H
#define GAME_CRETURNTOPOSITIONORDER_H

#include "game/gtypes.h"
#include "game/net/cGoToAreaOrder.h"

class cReturnToPositionOrder : public cGoToAreaOrder {
public:
    cReturnToPositionOrder(cOrderUnit* unit, void* parent, const sVector4* position, f32 value);
    virtual ~cReturnToPositionOrder();
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int allowsFollowerUpdate();
};

#endif
