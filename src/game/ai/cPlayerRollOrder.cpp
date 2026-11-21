// cPlayerRollOrder: a behaviour that plays one animation state of its owner, and its handler list of two messages.
#include "game/net/cPlayerRollOrder.h"
#include "game/cFollowLink.h"
#include "game/net/cHillSlideOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cCharacterMovementController.h"
#include "game/cCharacter.h"
#include "game/cCharacterBase.h"
#include "game/kuju_ps.h"
#include "game/net/cOrder.h"

extern s8 gSteepSlopeMessageTypeIdGuard;                         // type ids of the messages (the statics live with the senders)
extern s32 gSteepSlopeMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
int unitGetAnimationState(void* block);
int unitSteerAlongDirection(void* block, const sVector4* direction, int, f32 value);
}

// the type id of a message class M, specialised for each class with its statics
template <class M> int msgTypeId();
template <> inline int msgTypeId<cSteepSlopeMessage>() { return getMsgTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

inline cHillSlideOrder* cPlayerRollOrder::createAction() {
    return new cHillSlideOrder(mpOwner);
}

// the owner is read once for both uses
cPlayerRollOrder::cPlayerRollOrder(cOrderUnit* owner, bool reversed, cReflect* target) : cOrder(owner, 5, 0) {
    mReversed = reversed;
    cCharacter* character = reinterpret_cast<cCharacter*>(mpOwner);
    if (!mpOwner->getMoveController()->isJumping()) {
        if (target) {
            targetRefSetObject(&mTarget, target, 0.0f, &gOrigin);
        }
        unitPlayAnimation(unitGetAnimation(mpOwner), getAnimState());
        sVector4 direction = psScale4(mpOwner->mForward, reinterpret_cast<cCharacterBase*>(character->getTypeData())->RollSpeed);
        if (reversed) {
            sVector4 negated;
            psNeg3(&negated, direction);
            psCopyVec4(&direction, &negated);
        }
        unitSteerAlongDirection(unitGetMovement(mpOwner), &direction, 0, 0.0f);
        mFlags = 0;
    }
}

// The owner's animation state, unsigned
static inline u32 animStateOf(cOrderUnit* unit) {
    return unitGetAnimationState(unitGetAnimation(unit));
}

bool cPlayerRollOrder::update(f32) {
    int state = animStateOf(mpOwner);
    switch (mFlags) {
    case 0:
        unitPlayAnimation(unitGetAnimation(mpOwner), getAnimState());
        if (state == getAnimState()) {
            mFlags = 1;
        }
        break;
    case 1:
        if (state != getAnimState()) {
            return true;
        }
        break;
    }
    return false;
}

bool cPlayerRollOrder::onSteepSlopeMessage(cSteepSlopeMessage* msg) {
    cActionStack* actions;
    cOrder* action = createAction();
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

extern f32 gJumpHeightScale;

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cPlayerRollOrder* order) { return order->mpActions; }
bool cPlayerRollOrder::onFallingMessage(cFallingMessage* msg) {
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

int cPlayerRollOrder::getOrderType() const {
    return 0x18;
}

void* cPlayerRollOrder::getClassId() {
    return &gPlayerRollOrderMsgClassId;
}

cPlayerRollOrder::~cPlayerRollOrder() {}

// the static initialiser registers the two handlers
cMsgClassId gPlayerRollOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cPlayerRollOrder, cSteepSlopeMessage> sSteepSlopeMessageNode(gPlayerRollOrderMsgClassId, &cPlayerRollOrder::onSteepSlopeMessage);
static cMsgNode<cPlayerRollOrder, cFallingMessage> sFallingMessageNode(gPlayerRollOrderMsgClassId, &cPlayerRollOrder::onFallingMessage);
