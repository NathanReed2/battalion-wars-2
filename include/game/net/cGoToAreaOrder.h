// A behaviour that takes its unit to a position: the order
// cGoToAreaOrderMessage (GoToArea) creates, built back from it by sendOrderTo. Derives from cMoveToTargetOrder.
#ifndef GAME_CGOTOAREAORDER_H
#define GAME_CGOTOAREAORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cMoveToTargetOrder.h"

class cMovingUnit;
class cOutOfBoundsMessage;

extern cMsgClassId gGoToAreaOrderMsgClassId;                            // handler list of this class

class cGoToAreaOrder : public cMoveToTargetOrder {
public:
    cGoToAreaOrder(cOrderUnit*, int, const sVector4*, int, cMovingUnit*, f32, int);     // (unit, kind, position, a, passThrough, radius, c)
    virtual ~cGoToAreaOrder() {}
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int allowsPassingAttacks();
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int sendOrderTo(cWorldObject*) const;
    virtual sActionData* getActionData() const;
    virtual bool onReachedTarget();
    virtual int getAreaFlag();

    bool onOutOfBoundsMessage(cOutOfBoundsMessage*);                      // the only handler

  u8 mbStopBottomAction;                                   // constructor argument a; onReachedTarget stops the unit's bottom action while it is set
  u8 mbUnloadPassengers;                                   // constructor argument c; onReachedTarget runs its seat loop while it is set
  u8 pad_5F;
  cMovingUnit* mpPassThrough;                  // constructor argument b; update hands it to the movement controller (the unit whose contacts do not push)
  u8 mAreaFlag;                                   // 0 in the constructor; set from the order; getAreaFlag returns it, sendOrderTo hands it back
  u8 pad_65[3];
  sTargetRef mOwnerGoal;                       // the unit's own position and range
  u8 pad_8C[4];
};

#endif
