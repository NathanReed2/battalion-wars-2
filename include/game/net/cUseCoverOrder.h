// cUseCoverOrder: the order that takes a unit to a cover slot of a destroyable object and keeps the slot reserved;
// cTroopControlOrder also takes cover slots.
#ifndef GAME_CUSECOVERORDER_H
#define GAME_CUSECOVERORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cDestroyableObject;
class cIncomingProjectileMessage;
class cWorldObject;

extern cMsgClassId gUseCoverOrderMsgClassId;                        // handler list of this class (parent: the base's list)

class cUseCoverOrder : public cOrder {
public:
    cUseCoverOrder(cOrderUnit* owner, int kind, cDestroyableObject* cover, u8 slot, cReflect* target);   // base constructor (flags 0), then flags 1; the target is the object (else it is cleared)
    virtual ~cUseCoverOrder();
    virtual int getLinkGroup() { return 0; }
    virtual void* getClassId() { return &gUseCoverOrderMsgClassId; }
    virtual bool update(f32);
    virtual void* findCoverAgainst(const sVector4*) const; // the reserved cover object, unless the position is not shielded by its slot
    virtual int isInHighCover();                                 // the reserved slot's cover point is high cover
    virtual int getMarkerState() const;
    virtual int getOrderType() const;                                 // 0xC while flags is 0, else 0xD
    virtual int sendOrderTo(cWorldObject*) const;

    bool onIncomingProjectileMessage(cIncomingProjectileMessage*);                  // the only message the class handles
    bool reserveCover();

  cDestroyableObject* mpCover;             // the object whose slot is reserved
  u8 mSlot;                                // the slot of mpCover
  u8 mReactPending;                               // 0 in the constructor
  u8 mbCanReact;                               // 1 in the constructor
  u8 pad_57;
};

extern "C" {
bool coverOrderApproachAndTakeSlot(cUseCoverOrder* self);
bool coverOrderWalkToStandPosition(cUseCoverOrder* self);
cDestroyableObject* coverOrderFindCover(cUseCoverOrder* self, u8* slotOut);  // finds a cover object and its slot
bool coverOrderHasPendingOrderAbove(cUseCoverOrder* self);
int coverOrderEvaluateSlot(cUseCoverOrder* self);
}

#endif
