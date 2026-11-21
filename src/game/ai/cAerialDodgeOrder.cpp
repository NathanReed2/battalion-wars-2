// A timed order, cAerialDodgeOrder: its constructor, the message it ignores, update, destructor, class list
// and message node.
#include "game/net/cAerialDodgeOrder.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cMsgNode.h"
#include "game/net/event_ids.h"
#include "game/net/sAirMovementControl.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleController.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "MSL/cmath"

static inline void normalizeOrZero(sVector4& v) {
    f32 length = vecLength(&v);
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        v.x = v.x * inverse;
        v.y = v.y * inverse;
        v.z = v.z * inverse;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// the type id of the message class cIncomingProjectileMessage (the statics live with the sender)
template <class M> s32 msgTypeId();
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the order ignores this message
bool cAerialDodgeOrder::onMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cAerialDodgeOrder::cAerialDodgeOrder(cOrderUnit* owner, int value) : cOrder(owner, 0, 0) {
    mpThreat = value;
    mDodgeEndTime = 1.0f + orderGetTime(this);
}

// an aircraft's dodge: once the clock passes mDodgeEndTime the aircraft sets its next dodge time and the order ends; until
// then the unit mpThreat's position, turned into the owner's frame and normalised, picks the input: forward when its z is not
// above 0.707, else a strafe to its side (the test is fabs(z > 0.707), the float of the comparison)
bool cAerialDodgeOrder::update(f32) {
    cOrderUnit* owner = mpOwner;
    sAirMovementControl* aircraft = owner->getAirController();
    if (orderGetTime(this) > mDodgeEndTime) {
        reinterpret_cast<cAirVehicle*>(owner)->setNextDodgeTime();
        return true;
    }
    sVector4 local;
    psXformDirWAfterHigh(&local, &reinterpret_cast<cOrderUnit*>(mpThreat)->mPosition, &mpOwner->mRight);
    normalizeOrZero(local);
    if (std::fabs(local.z > 0.707f)) {
        reinterpret_cast<cAirVehicleController*>(aircraft)->setStrafe(local.x >= 0.0f ? 1.0f : -1.0f);
    } else {
        reinterpret_cast<cAirVehicleController*>(aircraft)->setForward(1.0f);
    }
    return false;
}

void* cAerialDodgeOrder::getClassId() {
    return &gAerialDodgeOrderMsgClassId;
}

int cAerialDodgeOrder::getOrderType() const {
    return 4;
}

cAerialDodgeOrder::~cAerialDodgeOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialDodgeOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cAerialDodgeOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gAerialDodgeOrderMsgClassId, &cAerialDodgeOrder::onMessage);
