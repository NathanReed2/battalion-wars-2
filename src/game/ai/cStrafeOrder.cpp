// cStrafeOrder: a short behaviour of a unit and its message handler list.
#include "game/net/cStrafeOrder.h"
#include "game/net/cJumpOrder.h"
#include "game/net/cPathWorld.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cGame.h"
#include "game/net/event_ids.h"
#include "game/cCharacter.h"

extern f32 gJumpHeightScale;

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
int unitIsInSensorBand(cOrderUnit* unit, cOrderUnit* same);
int unitSteerAlongDirection(void* block, const sVector4* direction, int, f32 value);
}

// type ids of the messages (the statics live with the message senders)
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;

// the type id of a message class M, specialised for each class with its statics
template <class M> int msgTypeId();

template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cStrafeOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cStrafeOrder::cStrafeOrder(cOrderUnit* owner, sVector4 direction, f32 time) : cOrder(owner, 5, 0) {
    mfPhaseEnd = time + orderGetTime(this);
    unitSteerAlongDirection(unitGetMovement(mpOwner), &direction, 0, 0.0f);
}

bool cStrafeOrder::update(f32) {
    bool expired = mfPhaseEnd <= orderGetTime(this);
    if (expired) {
        cOrderUnit* unit = mpOwner;
        reinterpret_cast<cCharacter*>(unit)->mDodgeCooldown = unit->getTypeData()->mDelayBetweenCombatMoves;
        return true;
    }
    if (unitIsInSensorBand(mpOwner, mpOwner) == 0) {
        return true;
    }
    if (pathWorldTestTileFlag2(gGame.mpPathWorld, &mpOwner->mPosition)) {
        return true;
    }
    return mpOwner->mpController != 0;
}

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cStrafeOrder* order) { return order->mpActions; }
bool cStrafeOrder::onFallingMessage(cFallingMessage* msg) {
    cActionStack* actions = actionsOf(this);
    cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
    if (attached) {
        attached->stopFiring();
    }
    f32 rect[4];
    const f32* ownerRect = &mpOwner->mRect.x;
    rect[0] = ownerRect[0];
    rect[1] = ownerRect[1];
    rect[2] = ownerRect[2];
    rect[3] = ownerRect[3];
    rect[1] = gJumpHeightScale * mpOwner->getTypeData()->mJumpHeight;
    cJumpOrder* action = new cJumpOrder(mpOwner, rect, false, 0, 0.0f, 0);
    if (action) {
        actionStackStopCurrentOfKind5(actions);
        actionStackPushAction(actions, action);
    }
    return false;
}

void* cStrafeOrder::getClassId() {
    return &gStrafeOrderMsgClassId;
}

bool cStrafeOrder::mayRecordPosition() {
    return false;
}

int cStrafeOrder::getOrderType() const {
    return 4;
}

cStrafeOrder::~cStrafeOrder() {}

// the static initialiser registers the two handlers
cMsgClassId gStrafeOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cStrafeOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gStrafeOrderMsgClassId, &cStrafeOrder::onIncomingProjectileMessage);
static cMsgNode<cStrafeOrder, cFallingMessage> sFallingMessageNode(gStrafeOrderMsgClassId, &cStrafeOrder::onFallingMessage);
