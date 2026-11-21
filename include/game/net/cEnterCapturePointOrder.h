// A character's behaviour at a capture point it was ordered to enter
// (EnterVehicle's cEnterCapturePointOrderMessage creates it, sendOrderTo builds that order back). Handler list (one message).
#ifndef GAME_CENTERCAPTUREPOINTORDER_H
#define GAME_CENTERCAPTUREPOINTORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cEnterCapturePointOrderMessage;

extern cMsgClassId gEnterCapturePointOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cEnterCapturePointOrder : public cOrder {
public:
    cEnterCapturePointOrder(cOrderUnit* owner, int kind, cOrderUnit* target, f32 radius);
    virtual ~cEnterCapturePointOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getMarkerState() const;
    virtual int getOrderType() const;
    virtual int sendOrderTo(cWorldObject*) const;
    virtual sActionData* getActionData() const;

    bool onEnterCapturePointOrderMessage(const cEnterCapturePointOrderMessage* msg);

  cOrderUnit* mpTarget;                 // the capture point
  s32 mSeatIndex;                          // chooseSeatForUnit's answer for the unit (-1 for none)
  s32 mEntryIndex;                          // -1 in the ctor
  f32 mClosestDistanceSq;                          // FLT_MAX in the ctor
  f32 mClosestTime;                          // 0 in the ctor; update stores the game time here
  f32 mLastRequestTime;                          // 0 in the ctor
};

#endif
