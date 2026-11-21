// Base of the network state objects a unit creates in its constructor in a network game (cBuildingNetState, ...).
#ifndef GAME_CUNITNETSENDER_H
#define GAME_CUNITNETSENDER_H

#include "game/gtypes.h"

class cNetProjectileShotMessage;

struct sNetByteList;

struct cObjectId;

class cUnit;

class cUnitNetSender {
public:
    cUnitNetSender(cUnit* owner);
    virtual ~cUnitNetSender()                     // empty: the derived destructors do not call it
#ifndef CAIRVEHICLE_COPIES_LATE
    {}
#else
    ;
#endif
    inline virtual void fillMotionMessage();                // empty
    virtual f32 getMotionSendInterval();
    virtual f32 getStateSendInterval(int arg);                 // the interval of the state message (stateSendOnTimer passes its argument)
    virtual int getSendPriority();
    virtual void sendMotion() = 0;
    virtual void sendExtraState();                       // empty
    virtual void sendState() = 0;

  cUnit* mpOwner;
  u32 mLastSendTimeMs[3];                   // zeroed
  u32 mValueKind;                      // the kind of value the state carries: 1 an object, 2 a float, 0 none
  f32 mFloatValue;
  s32 mObjectId;                      // the id of "no object" (gNoObject)
  u8 mbFiredThisFrame;
};

extern "C" {
void stateSetFloat(cUnitNetSender* state, f32 value);
void stateSetNone(cUnitNetSender* state);
void stateSetObject(cUnitNetSender* state, const cObjectId* object);
void stateFillMessageBytes(cUnitNetSender* state, sNetByteList* bytes);
void stateSendOnTimer(cUnitNetSender* state, int arg);  // (cUnitNetSender)
void netQueueMessageIfNetworkGame(void*, cNetProjectileShotMessage* message);
}

#endif
