// A cRemoteOrder behaviour that runs one of two virtual steps
// (followMotionCurve / holdStill, left to the derived classes of cRemoteAirVehicleOrder) by the game time and hands its target id to the unit's attached object.
// One message handler.
#ifndef GAME_CREMOTEMOVINGUNITORDER_H
#define GAME_CREMOTEMOVINGUNITORDER_H

#include "game/gtypes.h"
#include "game/net/cRemoteOrder.h"

class cIncomingProjectileMessage;

extern cMsgClassId gRemoteMovingUnitOrderMsgClassId;                // handler list of this class (parent: gRemoteOrderMsgClassId, cRemoteOrder's list)

class cRemoteMovingUnitOrder : public cRemoteOrder {
public:
    cRemoteMovingUnitOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteMovingUnitOrder() {}
    virtual void* getClassId();
    virtual bool update(f32);                         // followMotionCurve inside the window [mWindowStart, mWindowEnd), holdStill outside; returns false
    virtual void followMotionCurve() = 0;                        // followMotionCurve and holdStill are left to the derived classes
    virtual void holdStill() = 0;

    bool onIncomingProjectileMessage(cIncomingProjectileMessage* msg);          // leaves the message to the base class

  u8 mbMotionReceived;                           // 0 in the constructor
  u8 pad_76[2];
  f32 mWindowEnd;                          // -1.0 in the constructor: the end of the window
  f32 mWindowStart;                          // FLT_MAX in the constructor: the start of the window
  f32 mMessageInterval;                          // 1/6 in the constructor
};

#endif
