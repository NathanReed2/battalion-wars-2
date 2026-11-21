// The controller behaviour of a building (created by cMoveToTargetOrder and
// cCapturePointOrder). Its one message handler hands the message to the capture point's units.
#ifndef GAME_CBUILDINGCONTROLORDER_H
#define GAME_CBUILDINGCONTROLORDER_H

#include "game/gtypes.h"
#include "game/net/cPadControlOrder.h"

class cIncomingProjectileMessage;

extern cMsgClassId gBuildingControlOrderMsgClassId;                    // handler list of this class (parent: gPadControlOrderMsgClassId)

class cBuildingControlOrder : public cPadControlOrder {
public:
    cBuildingControlOrder(cOrderUnit* owner, cOrderUnit* object);
    virtual ~cBuildingControlOrder();
    virtual void* getClassId();
    virtual void updateWeapons(cPlayerController*, int);
    virtual bool canLeave();

    bool onIncomingProjectileMessage(cIncomingProjectileMessage* msg);

  f32 mElapsedTime;
  u8 pad_54[4];
};

#endif
