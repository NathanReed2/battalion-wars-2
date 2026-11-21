// A behaviour that moves its owner to a target; base of
// cSwimOrder, cIdleOrder and other movement behaviours.
#ifndef GAME_CMOVETOTARGETORDER_H
#define GAME_CMOVETOTARGETORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cMovementController;

class cMoveToTargetOrder : public cOrder {
public:
    cMoveToTargetOrder(cOrderUnit*, int, int, s16);            // kind, mMarkerState, flags
    virtual ~cMoveToTargetOrder() {}
    virtual bool update(f32);
    virtual int getMarkerState() const;
    virtual int getOrderType() const;
    virtual bool isLinkable();
    virtual void onMoveUpdate();
    virtual bool onReachedTarget();                                // returns 1
    virtual int holdsPosition();                                 // returns 0
    virtual void setLinkable(bool);                            // stores mbLinkable
    virtual bool steerToTarget(cMovementController*, f32);              // the controller; the frame time is ignored
    virtual bool hasReachedTarget();
    virtual int getAreaFlag();                                 // returns 0

  s32 mMarkerState;                              // the constructor's fifth argument
  u8 mbUseStopDistance;                               // 1 in the constructor; steerToTarget takes the distance branch while it is set
  u8 mbAttackOnSight;                               // unitGetMoveStyle(owner) == 1
  u8 pad_56[2];
  s32 mbPassingAttack;                              // 0 in the constructor; update sets it to 1
  bool mbLinkable;                             // 1 in the constructor
};

#endif
