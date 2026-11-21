// Message telling a unit that a projectile is coming at it (projectileSendIncoming): the projectile's id, its
// source (the shooter) and its weapon.
#ifndef GAME_CINCOMINGPROJECTILEMESSAGE_H
#define GAME_CINCOMINGPROJECTILEMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // gNetTypeCounter
#include "game/net/event_ids.h"              // getEventTypeId, the id and its guard
#include "game/cObjectId.h"

class cIncomingProjectileMessage {
public:
    cIncomingProjectileMessage(u32 sender, cObjectId owner, const u32& weapon) : mProjectileId(sender), mObjectId(owner), mpWeapon(weapon) {}
    static int typeId() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }   // id and guard defined with cProjectile
    virtual void dispatch(void* queue) {
        msgQueueDispatch(queue, this, typeId());
    }

  u32 mProjectileId;                                  // the projectile's id
  cObjectId mObjectId;                         // the projectile's mSourceId: cOrder's handler takes it as the shooter
  u32 mpWeapon;                                  // the projectile's mpWeapon pointer; no handler reads it
};

#endif
