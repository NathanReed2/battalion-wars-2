// cRemoteWaterVehicleOrder: a cRemoteSurfaceVehicleOrder behaviour for a submarine, and its message handler.
#include "game/net/cRemoteWaterVehicleOrder.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicleController.h"
#include "game/msl_math_calls.h"

extern f32 gGameTime;                        // game time (seconds)

// the type id of a message class (the statics are the function-local ones of typeId())
template <class M> int msgTypeId();
template <> inline int msgTypeId<cNetWaterVehicleStateMessage>() { return cNetWaterVehicleStateMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cRemoteWaterVehicleOrder::cRemoteWaterVehicleOrder(cOrderUnit* owner, int kind) : cRemoteSurfaceVehicleOrder(owner, kind) {
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(owner));
    mDiveStartTime = 0.0f;
    mbDive = submarine->mSubmerged > 0.9f;
    mDiveStartDepth = submarine->mSubmerged;
}

bool cRemoteWaterVehicleOrder::onNetWaterVehicleStateMessage(cNetWaterVehicleStateMessage* msg) {
    applySurfaceVehicleState(msg);
    u8 flag = msg->mbDive;
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    if (flag != mbDive) {
        mDiveStartTime = gGameTime;
        mDiveStartDepth = submarine->mSubmerged;
        mbDive = flag;
    }
    submarine->mbBeached = msg->mbBeached;
    return true;
}

// the base's step, then the submarine's movement controller (slots 33 and 32), and its depth: mDiveTime after the
// flag changed it is mbDive (1 or 0), until then it eases from mDiveStartDepth toward it along half a cosine
void cRemoteWaterVehicleOrder::followMotionCurve() {
    f32 now = gGameTime;
    cRemoteSurfaceVehicleOrder::followMotionCurve();
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    static_cast<cWaterVehicleController*>(submarine->getWaterController())->updateWaterContact();
    static_cast<cWaterVehicleController*>(submarine->getWaterController())->tiltToGround();
    f32 diveTime = submarine->mBase->mDiveTime;
    if (mDiveStartTime + diveTime > now) {
        f32 t = 0.5f - 0.5f * (f32)cos(3.1415927f * (now - mDiveStartTime) / diveTime);
        u8 down = mbDive;
        if (down) {
            submarine->mSubmerged = mDiveStartDepth * (1.0f - t) + t;
            submarine->mDiveFlag = down;
        } else {
            submarine->mSubmerged = mDiveStartDepth * (1.0f - t);
            submarine->mDiveFlag = down;
        }
    } else {
        u8 down = mbDive;
        submarine->mSubmerged = down ? 1.0f : 0.0f;
        submarine->mDiveFlag = down;
    }
}

void* cRemoteWaterVehicleOrder::getClassId() {
    return &gRemoteWaterVehicleOrderMsgClassId;
}

cRemoteWaterVehicleOrder::~cRemoteWaterVehicleOrder() {}

// builds the handler list and the message node
cMsgClassId gRemoteWaterVehicleOrderMsgClassId(&gRemoteSurfaceVehicleOrderMsgClassId);
static cMsgNode<cRemoteWaterVehicleOrder, cNetWaterVehicleStateMessage> sNetWaterVehicleStateMessageNode(gRemoteWaterVehicleOrderMsgClassId, &cRemoteWaterVehicleOrder::onNetWaterVehicleStateMessage);
