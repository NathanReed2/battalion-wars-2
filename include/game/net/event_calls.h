// Functions and data of other systems that the event classes use.
// The fn_ constructors return their first argument.
#ifndef GAME_NET_EVENT_CALLS_H
#define GAME_NET_EVENT_CALLS_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/cClassDescriptor.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObjectMessage.h"   // msgQueueDispatch

class cFollowWaypointOrder;

extern "C" {
int unitIsCommandedByLocalPlayer(void* world, cOrderUnit* object);
void* __ct__11cBeachOrderFP10cOrderUnitffPC8sVector4b(void* self, cOrderUnit* unit, const sVector4* pos, int a, f32 value, f32 scale);   // the constructor of cBeachOrder: owner, position, flag, angle, radius
void* __ct__18cStopAndGuardOrderFP10cOrderUnitiPC8sVector4f(void* self, cOrderUnit* unit, int kind, const sVector4* pos, f32 scale);   // the constructor of cStopAndGuardOrder
}

#endif
