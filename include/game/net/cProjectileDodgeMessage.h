// A projectile's message to its target, read as cProjectileDodgeEvent: kind 0 from projectileSendDodge (a target the
// local player commands within the warning distance, others by the dodge chance), kind 1 from projectileSendRollDodge
// (an air vehicle that escapes the lock).
#ifndef GAME_CPROJECTILEDODGEMESSAGE_H
#define GAME_CPROJECTILEDODGEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // gNetTypeCounter
#include "game/net/event_ids.h"              // getEventTypeId, the id and its guard

class cProjectileDodgeMessage {
public:
    cProjectileDodgeMessage(s32 kind, u32 sender, f32 distance) : mKind(kind), mProjectileId(sender), mDistanceSq(distance) {}
    static int typeId() { return getEventTypeId(gProjectileDodgeMessageTypeIdGuard, gProjectileDodgeMessageTypeId); }   // id and guard defined with cProjectile
    virtual void dispatch(void* queue) {
        msgQueueDispatch(queue, this, typeId());
    }

  s32 mKind;                                  // 0 incoming, 1 lock lost
  u32 mProjectileId;                                  // the projectile's id
  f32 mDistanceSq;                            // the squared distance to the target (0 for kind 1)
};

#endif
