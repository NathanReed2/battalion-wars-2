// cWaitOrder: the plain order that sends a unit to a position: the order the
// behaviours fall back to.
#ifndef GAME_CWAITORDER_H
#define GAME_CWAITORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cRunOverWarningMessage;
class cWorldObject;

extern cMsgClassId gWaitOrderMsgClassId;                        // handler list of this class (parent: the base's list)

class cWaitOrder : public cOrder {
public:
    cWaitOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 height);   // the position (else the owner's) becomes the target with the height as its radius, else the owner's guard range
    virtual ~cWaitOrder();
    virtual bool update(f32);
    virtual int getLinkGroup() { return 2; }
    virtual int getOrderType() const { return 1; }
    virtual int getMarkerState() const { return 0xB; }
    virtual void* getClassId() { return &gWaitOrderMsgClassId; }
    virtual int isDefensive() const;                     // the owner is in no seat (unitGetAttackStyle is 0)
    virtual int sendOrderTo(cWorldObject*) const;
    virtual sActionData* getActionData() const;                  // the action data 1, its second argument 1 when the target is farther than the model's reach

    bool onRunOverWarningMessage(cRunOverWarningMessage*);                  // the only message the class handles
};

#endif
