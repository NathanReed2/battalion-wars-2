// A cRemoteMovingUnitOrder behaviour that moves its unit along a cubic curve to a position
// and velocity it is given (applyRemoteMotion starts it, refitMotionCurve builds the curve); it leaves followMotionCurve / holdStill to its derived class (cRemoteSurfaceVehicleOrder). One message handler.
#ifndef GAME_CREMOTEGROUNDUNITORDER_H
#define GAME_CREMOTEGROUNDUNITORDER_H

#include "game/gtypes.h"
#include "game/cCubicCurve.h"
#include "game/sVector4.h"
#include "game/net/cRemoteMovingUnitOrder.h"

class cNetMotionMessage;

extern "C" f32 unitGetHeadingAngle(cOrderUnit* unit);    // cUnit: the unit's heading

// The heading of a move: turns from mFrom (at mFromTime) to mTo (at mToTime), held outside that time range.
struct sTurnRange {
  f32 mFrom;
  f32 mFromTime;
  f32 mTo;
    f32 mToTime;

    f32 angleAt(f32 time) const {
        if (time >= mToTime) {
            return mTo;
        }
        if (time <= mFromTime) {
            return mFrom;
        }
        f32 span = mToTime - mFromTime;
        f32 delta = mTo - mFrom;
        return mFrom + delta * ((time - mFromTime) / span);
    }
};

extern cMsgClassId gRemoteGroundUnitOrderMsgClassId;                // handler list of this class (parent: gRemoteMovingUnitOrderMsgClassId, cRemoteMovingUnitOrder's list)

class cRemoteGroundUnitOrder : public cRemoteMovingUnitOrder {
public:
    cRemoteGroundUnitOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteGroundUnitOrder() {}
    virtual void* getClassId();
    virtual void applyRemoteMotion(const sVector4* position, const sVector4* velocity, f32 yaw);   // opens the time window and starts the move
    virtual void refitMotionCurve(const sVector4* position, const sVector4* velocity, int a, f32 yaw);   // refits the curve from the unit's state (or the curve at the time) to the given state

    bool onNetMotionMessage(cNetMotionMessage* msg);
    bool isClear(const sVector4* position);         // nothing of the world's shape groups lies in the unit's sphere at the position

  u8 pad_84[4];
  cCubicCurve mCurve;                  // evaluates it by time
  sTurnRange mTurn;                   // turnRangeSetFromHeadings fills it
};

extern "C" {
f32 angleWrapTwoPi(f32 x);
}

#endif
