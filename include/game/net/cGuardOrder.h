// The base of the behaviours of a standing unit: a state
// machine in mFlags (0 walks off in a random direction, 1 watches the target and orders a follow, 2 .. 5 deal with a spotted object).
// shouldAttackThreat is pure (cGuardPositionOrder defines it).
#ifndef GAME_CGUARDORDER_H
#define GAME_CGUARDORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cPlacedOnGroundMessage;
class cRunOverWarningMessage;
extern cMsgClassId gGuardOrderMsgClassId;                    // handler list of this class (parent: gOrderMsgClassId)

class cGuardOrder : public cOrder {
public:
    cGuardOrder(cOrderUnit* owner, int kind);
    virtual ~cGuardOrder();
    virtual void* getClassId();
    virtual bool update(f32 dt);
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int getOrderType() const;                             // the animation state (0xE)
    virtual sActionData* getActionData() const;              // returns cLevelSettings::getActionData(2, near or not)
    virtual void preUpdate(f32);                         // empty; update calls it first with the frame time
    virtual bool shouldAttackThreat(cOrderUnit*, bool) = 0;       // is passed mpThreat and whether it is near
    virtual void dropTarget();                            // clears the target

    MSG_HANDLER(cGuardOrder, cPlacedOnGroundMessage, onPlacedOnGroundMessage)  // re-aims the target at the unit's own position
    MSG_HANDLER(cGuardOrder, cRunOverWarningMessage, onRunOverWarningMessage)  // queues a move order and a run-over order

  cOrderUnit* mpThreat;                  // the object the state machine watches; the constructor clears it
  cOrderUnit* mpAimTarget;                  // an object tested against characterAimAtUnitInFront in state 1; the constructor clears it
};

#endif
