// An order that follows an object: it steers the
// unit to the object, hands over to the capture order of a capture point and keeps the unit's action data matched to the distance.
#ifndef GAME_CFOLLOWOBJECTORDER_H
#define GAME_CFOLLOWOBJECTORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cFollowObjectOrder : public cOrder {
public:
    cFollowObjectOrder(cOrderUnit* owner, int kind, cReflect* target, f32 height);
    virtual ~cFollowObjectOrder();
    virtual bool update(f32);
    virtual void onTargetSwapped(cReflect* object, cReflect* other, bool set);
    virtual bool isPlayerCommanded();
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int getOrderType() const;
    virtual int isDefensive() const;
    virtual int sendOrderTo(cWorldObject* receiver) const;
    virtual sActionData* getActionData() const;
};

#endif
