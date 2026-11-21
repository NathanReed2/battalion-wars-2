// cRemoteMovingUnitOrder: a cRemoteOrder behaviour that runs one of two steps by the game time, and its message handler.
#include "game/net/cRemoteMovingUnitOrder.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/net/event_ids.h"

extern f32 gGameTime;                        // game time (seconds)

// the type id of a message class
template <class M> int msgTypeId();
template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cRemoteMovingUnitOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cRemoteMovingUnitOrder::cRemoteMovingUnitOrder(cOrderUnit* owner, int kind) : cRemoteOrder(owner, kind) {
    mbMotionReceived = 0;
    mWindowEnd = -1.0f;
    mWindowStart = 3.402823466e+38f;
    mMessageInterval = 0.16666667f;
}

bool cRemoteMovingUnitOrder::update(f32) {
    if (gGameTime >= mWindowStart && gGameTime < mWindowEnd) {
        followMotionCurve();
    } else {
        holdStill();
    }
    if (mbFiring) {
        cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
        if (attached && (attached->mpInfo->mFlagsF4 & 0x2000)) {
            s32 id = gNoObject[0];
            if (mMode == 1) {
                id = mTargetId;
            }
            cObjectId target = { id };
            attached->fireAtTarget(target);
        }
    }
    return false;
}

void* cRemoteMovingUnitOrder::getClassId() {
    return &gRemoteMovingUnitOrderMsgClassId;
}

// builds the handler list and the message node
cMsgClassId gRemoteMovingUnitOrderMsgClassId(&gRemoteOrderMsgClassId);
static cMsgNode<cRemoteMovingUnitOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gRemoteMovingUnitOrderMsgClassId, &cRemoteMovingUnitOrder::onIncomingProjectileMessage);
