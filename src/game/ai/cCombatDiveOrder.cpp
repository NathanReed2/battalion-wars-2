// Entity behaviour: the unit's animation state machine with the message handlers that start actions (cCombatDiveOrder).
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/cFollowLink.h"
#include "game/net/cCombatDiveOrder.h"
#include "game/net/cHillSlideOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cGame.h"
#include "game/kuju_ps.h"
#include "game/cCharacter.h"

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
int unitGetAnimationState(void* block);
int unitAnimationSetDiveRight(void* block, u8 value);
int unitSteerAlongDirection(void* block, const sVector4* direction, int, f32 value);
int unitIsSwimming(void* block);
int unitIsJumping(void* block);
}

extern f32 gJumpHeightScale;

// type ids of the three messages (the statics live with the message senders)
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gSteepSlopeMessageTypeIdGuard;
extern s32 gSteepSlopeMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
bool cCombatDiveOrder::onMsg3D8(sMsg3D8* msg) {
    return orderIgnoreMessage(this, msg);
}

cCombatDiveOrder::cCombatDiveOrder(cOrderUnit* owner, bool value) : cOrder(owner, 5, 0) {
    if (unitIsJumping(unitGetMovement(mpOwner))) {
        mFlags = 3;
    } else {
        mbDiveRight = value;
        mFlags = 0;
    }
}

bool cCombatDiveOrder::update(f32) {
    int anim = unitGetAnimationState(unitGetAnimation(mpOwner));
    if (unitIsSwimming(unitGetMovement(mpOwner)) || anim == 14 || anim == 15) {
        mFlags = 3;
    }
    switch (mFlags) {
    case 0: {
        sVector4 direction = psScale4(mpOwner->mRight, mpOwner->getTypeData()->mRollSpeed);
        if (!mbDiveRight) {
            sVector4 negated;
            psNeg3(&negated, direction);
            psCopyVec4(&direction, &negated);
        }
        unitSteerAlongDirection(unitGetMovement(mpOwner), &direction, 0, 0.0f);
        unitAnimationSetDiveRight(unitGetAnimation(mpOwner), mbDiveRight);
        int phase = 5;
        if (mbDiveRight) {
            phase = 6;
        }
        mActionMode = phase;
        mFlags = 1;
        break;
    }
    case 1:
        unitPlayAnimation(unitGetAnimation(mpOwner), 0x10);
        if (anim == 0x10) {
            mFlags = 2;
        }
        break;
    case 2:
        if (anim != 0x10) {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0xB);
            cOrderUnit* owner = mpOwner;
            reinterpret_cast<cCharacter*>(owner)->mDodgeCooldown = owner->getTypeData()->mDelayBetweenCombatMoves;
            mActionMode = 0;
            return true;
        }
        if (pathWorldTestTileFlag2(gGame.mpPathWorld, &mpOwner->mPosition)) {
            return true;
        }
        break;
    case 3:
    default:
        return true;
    }
    return false;
}

bool cCombatDiveOrder::onMsg660(sMsg660*) {
    cActionStack* actions;
    cOrder* action = new cHillSlideOrder(mpOwner);
    if (action) {
        if (mpOwner->mOrderLink.getLinkKind()) {
            mpOwner->mOrderLink.disband();
        }
        actions = mpActions;
        actionStackStopCurrentOfKind5(actions);
        actionStackPushAction(actions, action);
    }
    return false;
}

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cCombatDiveOrder* order) { return order->mpActions; }
bool cCombatDiveOrder::onMsgB(sMsgB*) {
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

void* cCombatDiveOrder::getClassId() {
    return &gCombatDiveOrderMsgClassId;
}

bool cCombatDiveOrder::mayRecordPosition() {
    return 0;
}

int cCombatDiveOrder::getOrderType() const {
    return 4;
}

cMsgClassId gCombatDiveOrderMsgClassId(&gOrderMsgClassId);

// The node form that takes its type id from the message class (cMsgNode.h)
template <class M> s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<sMsg3D8>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<sMsg660>() { return getMsgTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }
template <> inline s32 msgTypeId<sMsgB>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

static cMsgNode<cCombatDiveOrder, sMsg3D8> sMsg3D8Node2(gCombatDiveOrderMsgClassId, &cCombatDiveOrder::onMsg3D8);
static cMsgNode<cCombatDiveOrder, sMsg660> sMsg660Node2(gCombatDiveOrderMsgClassId, &cCombatDiveOrder::onMsg660);
static cMsgNode<cCombatDiveOrder, sMsgB> sMsgBNode(gCombatDiveOrderMsgClassId, &cCombatDiveOrder::onMsgB);
