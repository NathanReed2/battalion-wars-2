// The order cAerialManoeuvreOrder that the message cAerialManoeuvreOrderMessage starts (a position to attend to, with how far away it is), its destructor, class
// list and message node. The update flies the aircraft by the order's kind for its time.
#include "game/net/cAerialManoeuvreOrder.h"
#include "game/net/cAerialManoeuvreOrderMessage.h"
#include "game/net/cMsgNode.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleController.h"

// the type id of the message class cAerialManoeuvreOrderMessage (the statics live with the sender)
extern s8 gAerialManoeuvreOrderMessageTypeIdGuard;
extern s32 gAerialManoeuvreOrderMessageTypeId;

template <class M> s32 msgTypeId();
template <> inline s32 msgTypeId<cAerialManoeuvreOrderMessage>() { return getMsgTypeId(gAerialManoeuvreOrderMessageTypeIdGuard, gAerialManoeuvreOrderMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cAerialManoeuvreOrder::cAerialManoeuvreOrder(cOrderUnit* owner, int kind, int a, const sVector4* position, u32 b, f32 c) : cOrder(owner, kind, 5) {
    mManoeuvre = a;
    mPosition = *position;
    mManoeuvreId = b;
    mTimeLimit = c;
    mTimeLeft = c;
}

bool cAerialManoeuvreOrder::onMessage(cAerialManoeuvreOrderMessage* __restrict msg) {
    if (msg->mTimeLimit < mTimeLimit) {
        u32 id;
        if (mManoeuvreId != (id = msg->mManoeuvreId)) {
            mManoeuvreId = id;
            mManoeuvre = msg->mManoeuvre;
        }
        psCopyVec4(&mPosition, &msg->mPosition);
        mTimeLimit = msg->mTimeLimit;
        mTimeLeft = minByDifference(1.0f, mTimeLimit);
    }
    return false;
}

// for mTimeLeft seconds the aircraft keeps its first two inputs, takes the throttle from its speed mLocalVelocity.z (above
// 20, above 0, below -20) and the climb / turn from the kind mManoeuvre (0 none, 1-4 one of them, 5-8 both); then the order ends
bool cAerialManoeuvreOrder::update(f32 dt) {
    if (mTimeLeft <= 0.0f) {
        return true;
    }
    mTimeLeft -= dt;
    cOrderUnit* owner = mpOwner;
    f32* current = static_cast<cAirVehicleControls&>(*reinterpret_cast<cAirVehicle*>(owner)).mInputs;
    sVector4 inputs = *reinterpret_cast<sVector4*>(current);
    inputs.w = 0.0f;
    inputs.z = 0.0f;
    inputs.y = 0.0f;
    f32 speed = owner->mLocalVelocity.z;
    if (speed > 0.0f) {
        if (speed > 20.0f) {
            inputs.z = -0.99f;
        } else {
            inputs.z = -0.0f;
        }
    } else if (speed < -20.0f) {
        inputs.z = 0.99f;
    } else {
        inputs.z = 0.0f;
    }
    switch (mManoeuvre) {
    case 1:
        inputs.y = -0.99f;
        break;
    case 2:
        inputs.y = 0.99f;
        break;
    case 3:
        inputs.w = 0.99f;
        break;
    case 4:
        inputs.w = -0.99f;
        break;
    case 5:
        inputs.y = -1.0f;
        inputs.w = 0.99f;
        break;
    case 6:
        inputs.y = -1.0f;
        inputs.w = -0.99f;
        break;
    case 7:
        inputs.y = 1.0f;
        inputs.w = 0.99f;
        break;
    case 8:
        inputs.y = 1.0f;
        inputs.w = -0.99f;
        break;
    }
    reinterpret_cast<cAirVehicleController*>(owner->getAirController())->setInputs(&inputs);
    return false;
}

void* cAerialManoeuvreOrder::getClassId() {
    return &gAerialManoeuvreOrderMsgClassId;
}

int cAerialManoeuvreOrder::getOrderType() const {
    return 0x1A;
}

cAerialManoeuvreOrder::~cAerialManoeuvreOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialManoeuvreOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cAerialManoeuvreOrder, cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gAerialManoeuvreOrderMsgClassId, &cAerialManoeuvreOrder::onMessage);
