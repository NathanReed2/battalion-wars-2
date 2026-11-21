// A cRemoteGroundUnitOrder behaviour with a state machine (runState) and a mode.
// Six message handlers.
#ifndef GAME_CREMOTECHARACTERORDER_H
#define GAME_CREMOTECHARACTERORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cRemoteGroundUnitOrder.h"
#include "game/net/cMsgNode.h"

class cDrowningMessage;
class cMissionEndMessage;
class cSteepSlopeMessage;
class cPushMessage;
class cDamagedMessage;
class cNetCharacterStateMessage;
class cMovingUnit;
class cReflect;
struct sMatrix;

extern cMsgClassId gRemoteCharacterOrderMsgClassId;                // handler list of this class (parent: gRemoteGroundUnitOrderMsgClassId, cRemoteGroundUnitOrder's list)

class cRemoteCharacterOrder : public cRemoteGroundUnitOrder {
public:
    cRemoteCharacterOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteCharacterOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual bool isInJump();                            // the state is 0 or 1
    virtual bool isFalling();                            // the state is 1
    virtual bool runsLocalMovement();                            // true
    virtual int getOrderType() const;
    virtual void requestJump(const sVector4* position);
    virtual bool adjustOwnerPlacement(sMatrix* placement) const;
    virtual void followMotionCurve();
    virtual void holdStill();
    virtual void beginJump(int, const sVector4* position);

    // the handlers
    MSG_HANDLER(cRemoteCharacterOrder, cDrowningMessage, onDrowningMessage)          // leaves the message to the base class
    MSG_HANDLER(cRemoteCharacterOrder, cPushMessage, onPushMessage)
    MSG_HANDLER(cRemoteCharacterOrder, cSteepSlopeMessage, onSteepSlopeMessage)          // returns false
    MSG_HANDLER(cRemoteCharacterOrder, const cNetCharacterStateMessage, onNetCharacterStateMessage)
    MSG_HANDLER(cRemoteCharacterOrder, cDamagedMessage, onDamagedMessage)
    MSG_HANDLER(cRemoteCharacterOrder, cMissionEndMessage, onMissionEndMessage)          // leaves the message to the base class

    void pushDeathOrder();
    void setMode(int mode);
    bool runState();
    void runState0();
    void runState1();
    bool runState2();
    void placeAtPoint(cMovingUnit* unit, int index);
    void reactToObject(cOrderUnit* object, u8 seat); // (update passes the owner's seat, unused)
    bool wantsSwimAnim();
    bool wantsAnim09();
    void playAnimation();
    bool isDeadOrDying();
    void pickMoveAnimation();                       // the animation for the mode from the flat velocity along / across the unit

  int mCharacterMode;                        // the mode (setMode)
  int mRunState;                        // the state of runState, -1 for none
  cOrderUnit* mpContainer;                 // the object the unit is in (while the owner's flag bit 0 is set)
  f32 mGroundHeight;
  f32 mWaterLevel;
  void* mpSeatJoint;                     // a model node (adjustOwnerPlacement reads its position)
  f32 mPushTimer;                        // a timer
  f32 mPendingPositionTimer;
  sVector4 mPendingPosition;                   // the position requestJump keeps while the timer runs
  f32 mDelay;                        // the delay runState2 counts down
  u8 mbSeatAnimationPlaying;
  cReflect* mpAttacker;                 // the target of pushDeathOrder
  bool mbDeathPending;                      // isDeadOrDying returns it
};

#endif
