// Base class of the event classes.
#ifndef GAME_CORDERMESSAGE_H
#define GAME_CORDERMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cNetObjectMessage.h"     // cNetMessageRoot, msgQueueDispatch
#include "game/net/event_ids.h"
#include "game/sUnitGroup.h"

// The object an event belongs to; cOrderMessage::isOwnerActive tests it.
class cOrderOwner {
public:
  u8 pad_000[0x318];
  s32 mpPlayer;
};

class cOrderMessage : public cNetMessageRoot {
public:
    cOrderMessage() : mGroup(gEmptyUnitGroup), mpTarget(0), mpOwner(0), mFlag10(0), mFlag11(0), mFlag12(0) {}
    virtual void dispatch(void* listeners) { msgQueueDispatch(listeners, this, getEventTypeId(gOrderMessageTypeIdGuard, gOrderMessageTypeId)); }
    virtual void* create(cOrderUnit* unit, void* parent) const = 0;
    bool isOwnerActive() const;

  sUnitGroup mGroup;                                      // the units the event is for: copy constructor, destructor
  cOrderUnit* mpTarget;
  cOrderOwner* mpOwner;
  bool mFlag10;
  bool mFlag11;
  bool mFlag12;
};

#endif
