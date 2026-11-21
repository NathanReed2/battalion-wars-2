// cGuardPositionOrder: a behaviour of cGuardOrder; cHillSlideOrder: a timed animation behaviour and its handler list.
#include "game/net/cHillSlideOrder.h"
#include "game/net/cGuardPositionOrder.h"
#include "game/net/cSwimOrder.h"
#include "game/net/cNetObject.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cGuardPositionOrderMessage.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/event_ids.h"
#include "game/cCharacter.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/net/cOrder.h"
#include "game/cCubicCurve.h"

extern s8 gSteepSlopeMessageTypeIdGuard;                         // type id of the message cSteepSlopeMessage (the statics live with the sender)
extern s32 gSteepSlopeMessageTypeId;

struct sDriver;

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
int unitGetAttackStyle(cOrderUnit* entity);
f32 characterGetTableValue(void* block, int a);
void unitStopMovement(void* block, int a);
int characterSteerToHeading(void* block, f32 weight);
int unitIsSwimming(void* block);
void characterPlaySlideSound(cOrderUnit* unit);
void playerStartRumble(sDriver* driver, int port, u8 amount, f32 duration);
}

// the type id of the message class cSteepSlopeMessage
template <class M> int msgTypeId();
template <> inline int msgTypeId<cSteepSlopeMessage>() { return getMsgTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cGuardPositionOrder::cGuardPositionOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 height) : cGuardOrder(owner, kind) {
    height = height > 0.0f ? height : owner->getInfo()->mDefensiveRadius;
    if (position) {
        targetRefSetPosition(&mTarget, position, height);
    } else {
        targetRefSetPosition(&mTarget, &owner->mPosition, height);
    }
}

bool cGuardPositionOrder::update(f32 dt) {
    if (mpOwner->isKindOf(&cCharacter::sClass) && mpOwner->getMoveController()->isSwimming()) {
        cSwimOrder* action = new cSwimOrder(mpOwner, 0, 5.0f, 0);
        orderReplaceActions(this, action);
        return false;
    }
    return cGuardOrder::update(dt);
}

bool cGuardPositionOrder::shouldAttackThreat(cOrderUnit*, bool flag) {
    return flag || unitGetAttackStyle(mpOwner) == 1;
}

int cGuardPositionOrder::isDefensive() const {
    return unitGetAttackStyle(mpOwner) == 0;
}

// the owner set again after the default event
int cGuardPositionOrder::sendOrderTo(cWorldObject* receiver) const {
    cGuardPositionOrderMessage order;
    order.mpOwner = 0;
    order.mFlag11 = mKind == 4;
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gGuardPositionOrderMessageTypeIdGuard, gGuardPositionOrderMessageTypeId));
    return 1;
}

// the handler of the message leaves it to the base class
bool cHillSlideOrder::onSteepSlopeMessage(cSteepSlopeMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cHillSlideOrder::cHillSlideOrder(cOrderUnit* owner) : cOrder(owner, 5, 0) {
    mTime = 0.0f;
}

static f32 sFinishTime = 0.5f;
static f32 sRampScale = 2.0f;

// the ramp as a local
bool cHillSlideOrder::update(f32 dt) {
    cOrderUnit* unit = mpOwner;
    if (mTime == 0.0f) {
        unitPlayAnimation(unitGetAnimation(unit), 5);
        characterPlaySlideSound(unit);
    }
    f32 ramp = 0.25f + mTime / sRampScale;
    f32 weight = clampByOd(ramp, 0.0f, 1.0f);
    weight *= characterGetTableValue(unitGetAnimation(mpOwner), 0);
    int reached = characterSteerToHeading(unitGetMovement(mpOwner), weight);
    cOrderUnit* current = mpOwner;
    if ((mTime > sFinishTime && reached) || unitIsSwimming(unitGetMovement(current))) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        unitPlayAnimation(unitGetAnimation(mpOwner), 10);
        return true;
    }
    mTime += dt;
    cPlayerController* controller = mpOwner->mpController;
    if (controller) {
        if (tryTransferPlayer(controller)) {
            return false;
        }
        mpOwner->mbTransferReady = 1;
        u8 strength = randomByteBelow(150);
        playerStartRumble(reinterpret_cast<sDriver*>(controller), strength, strength, 0.0f);  // sDriver is the controller
    }
    cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
    if (attached) {
        attached->stopFiring();
    }
    return false;
}

bool cHillSlideOrder::mayRecordPosition() {
    return false;
}

int cHillSlideOrder::getLinkGroup() {
    return 1;
}

int cHillSlideOrder::getOrderType() const {
    return 0x15;
}

void* cHillSlideOrder::getClassId() {
    return &gHillSlideOrderMsgClassId;
}

cHillSlideOrder::~cHillSlideOrder() {}

// the static initialiser registers the handler
cMsgClassId gHillSlideOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cHillSlideOrder, cSteepSlopeMessage> sSteepSlopeMessageNode(gHillSlideOrderMsgClassId, &cHillSlideOrder::onSteepSlopeMessage);
