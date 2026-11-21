// The order that moves a unit behind an object, away from a threat (created
// by a unit's brain with the object it picked and the threat): it heads for the point 5 units
// plus both models' sizes beyond the object, on the line from the threat through it, until it gets there or the
// phase time (30 + the order time at the start) runs out.
#ifndef GAME_CREGROUPORDER_H
#define GAME_CREGROUPORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cWorldObject;

class cRegroupOrder : public cOrder {
public:
    cRegroupOrder(cOrderUnit* owner, cOrderUnit* object, cOrderUnit* threat);   // base constructor (kind 0, flags 0)
    virtual ~cRegroupOrder();
    virtual bool update(f32);                           // 1 when the phase time is up or unitHeadForPosition gets there (1 or 2)
    virtual int getLinkGroup();
    virtual int getOrderType() const;                                 // 3, the action type (cLevelSettings::getActionData: regroup)
    virtual int sendOrderTo(cWorldObject*) const;
    virtual sActionData* getActionData() const;         // the level's action data (3, 1): mpRegroupTransitData

  cOrderUnit* mpObject;                     // the object to get behind
  cOrderUnit* mpThreat;                     // the threat to hide
};

#endif
