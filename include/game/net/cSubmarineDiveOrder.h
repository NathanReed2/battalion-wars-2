// A submarine's dive / surface behaviour: it moves
// cWaterVehicle::mSubmerged along a cosine over the base's dive time and plays the one-shot effects and sounds of the dive.
#ifndef GAME_CSUBMARINEDIVEORDER_H
#define GAME_CSUBMARINEDIVEORDER_H

#include "game/gtypes.h"
#include "game/cEffectHandle.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cSubmarineDiveMessage;                             // the message that starts a dive (1) or a surfacing (0)

extern cMsgClassId gSubmarineDiveOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cSubmarineDiveOrder : public cOrder {
public:
    cSubmarineDiveOrder(cOrderUnit*, u8);                   // (owner, dive)
    virtual ~cSubmarineDiveOrder();
    virtual void* getClassId();
    virtual bool update(f32);                         // true when the dive / surfacing is over
    virtual int getLinkGroup();
    virtual int getOrderType() const;

    bool onSubmarineDiveMessage(cSubmarineDiveMessage*);              // ignores the message while diving / surfacing
    void updateEffect();

  u8 mStarted;                         // the one-shot effect and sounds have been started
  u8 mDiving;                          // 1 while submerging, 0 while surfacing (the constructor's `dive`)
  u8 pad_52[2];
  f32 mAngle;                          // phase of the cosine: pi * mSubmerged at the start, moved by pi * time / dive time
  cEffectHandle mHandle;                       // the effect that follows the submarine
};

#endif
