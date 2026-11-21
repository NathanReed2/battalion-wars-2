// Entity behaviour: a cGoToAreaOrder with three slots changed (cReturnToPositionOrder).
#include "game/net/cReturnToPositionOrder.h"
#include "game/cFollowLink.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cGame.h"
#include "game/net/cMsgNode.h"
#include "game/kuju_ps.h"

cReturnToPositionOrder::cReturnToPositionOrder(cOrderUnit* unit, void* parent, const sVector4* position, f32 value)
    : cGoToAreaOrder(unit, (int)parent, position, 0, 0, value, 0) {}

int cReturnToPositionOrder::allowsFollowerUpdate() {
    return 0;
}

int cReturnToPositionOrder::getMarkerState() const {
    return 0;
}

int cReturnToPositionOrder::getLinkGroup() {
    return 1;
}

cReturnToPositionOrder::~cReturnToPositionOrder() {}
