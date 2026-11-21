// The jump order: the animation state is
// ACTION_STATE_JUMPING; the update plays the jump animation (0x13 / 0x23) and characterPlayJumpSound and moves the unit
// along a direction. Built by the dodge order, the push handler, the fall handlers of the strafe / combat dive / roll orders,
// cEnterVehicleOrder and the carrier exit; it enters a carrier only when it lands on one. Five message handlers; the node lists are built by the static initialiser of cJumpOrder.
#ifndef GAME_CJUMPORDER_H
#define GAME_CJUMPORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cMovingUnit;
class cDamagedMessage;
class cDrowningMessage;
class cIncomingProjectileMessage;
class cPushMessage;
class cFallingMessage;

extern cMsgClassId gJumpOrderMsgClassId;               // handler list of this class (parent: the base's list)

// The handlers, one per message class
class cJumpOrder : public cOrder {
public:
    cJumpOrder(cOrderUnit*, const f32*, bool, cReflect*, f32, cMovingUnit*);   // owner, direction, flagA, target, delay, other
    virtual ~cJumpOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual bool mayRecordPosition();
    virtual bool isInJump();
    virtual bool isFalling();
    virtual bool runsLocalMovement();
    virtual int getOrderType() const;

    MSG_HANDLER(cJumpOrder, cFallingMessage, onMessage)
    MSG_HANDLER(cJumpOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cJumpOrder, cPushMessage, onMessage)
    MSG_HANDLER(cJumpOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cJumpOrder, cDrowningMessage, onMessage)

  bool mFlagA;                         // the constructor's flag: the order plays animation 0x23 and raises the character (set), or 0x13
  bool mStarting;                      // 1 from the constructor until the first update
  bool mMoving;                        // set once the controller's input moves the unit; isFalling reports it
  u8 pad_53;
  f32 mDelayEnd;                       // the constructor adds gameGetTimeSeconds() (the float gGameTime) to the delay; the update waits until then
  f32 mMovingTime;                     // time the unit has been moving
  u8 pad_5C[4];
  sVector4 mDirection;                 // the constructor's direction; the controller is steered to it
  cMovingUnit* mpOther;                  // the constructor's last argument: a unit whose message the order accepts
  cReflect* mpEntered;                 // set from the message; the target of the kill order it creates
  bool mNotified;                      // the carrier has been told in a network game
  u8 pad_79[7];
};

#endif
