// cSubmarineDiveControlOrder: a submarine's dive / surface order with the controller of cSurfaceVehicleControlOrder
// (created by cSurfaceVehicleControlOrder::onSubmarineDiveMessage); the sibling of cSubmarineDiveOrder.
#ifndef GAME_CSUBMARINEDIVECONTROLORDER_H
#define GAME_CSUBMARINEDIVECONTROLORDER_H

#include "game/gtypes.h"
#include "game/cEffectHandle.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/net/cMsgNode.h"

class cSubmarineDiveMessage;

extern cMsgClassId gSubmarineDiveControlOrderMsgClassId;               // handler list of this class (parent: cSurfaceVehicleControlOrder's gSurfaceVehicleControlOrderMsgClassId)

class cSubmarineDiveControlOrder : public cSurfaceVehicleControlOrder {
public:
    cSubmarineDiveControlOrder(cOrderUnit* owner, u8 dive);            // kind 5; the angle is pi * the submarine's mSubmerged
    virtual ~cSubmarineDiveControlOrder();
    virtual void* getClassId() { return &gSubmarineDiveControlOrderMsgClassId; }
    virtual int canTransferPlayer() { return 0; }
    virtual bool update(f32);

    static void* operator new(u32) {
        return actionHeapAlloc(0x68);
    }

    bool onSubmarineDiveMessage(cSubmarineDiveMessage*);                  // ignores the message
    void updateEffect();                                // the one-shot effect and sounds, then the effect's intensity and place

  u8 mStarted;                             // cleared by the constructor
  u8 mDiving;                              // 1 while submerging, 0 while surfacing (the constructor's `dive`)
  u8 pad_56[2];
  f32 mAngle;                              // phase of the cosine: pi * mSubmerged at the start, as cSubmarineDiveOrder
  cEffectHandle mHandle;                   // the effect that follows the submarine
};

#endif
