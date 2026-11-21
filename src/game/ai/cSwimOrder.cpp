// cSwimOrder (cOrder): a unit behaviour that heads for the first point of its current move order's path and answers
// three messages.
#define CMSGHANDLER_INVOKE_DECLARED
#define SWIM_ORDER_HANDLERS_VTABLE  // this file emits the vtable (see the header)
#include "game/net/cSwimOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/cUnit.h"
#include "game/cCharacterMovementController.h"
#include "game/sControlOrder.h"
#include "game/net/cActionStack.h"
#include "game/cMovementController.h"
#include "game/pathSearchKeys.h"
#include "game/net/cOrder.h"

// type ids of the messages (the statics live with the senders)
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;
extern s8 gDrowningMessageTypeIdGuard;
extern s32 gDrowningMessageTypeId;

extern "C" {
void* unitGetMovement(cOrderUnit* unit);
void unitHeadForPosition(void* block, const sVector4* position, f32 a, f32 b, int c);
void unitStopBottomAction(cOrderUnit* unit);
sControlOrder* moveGetCurrentOrder(cMovementController* controller);               // cMovementController: the controller's current order
}

cSwimOrder::cSwimOrder(cOrderUnit* owner, int kind, f32 unused, bool flag) : cMoveToTargetOrder(owner, kind, 0xD, 0) {
    mbDrowning = flag;
    unitStopBottomAction(mpOwner);
    moveGoToOwnPositionZMinus10(mpOwner->getMoveController());
    targetRefClear(&mTarget);
}

bool cSwimOrder::update(f32) {
    if (!mTarget.mSet) {
        sControlOrder* order = moveGetCurrentOrder(mpOwner->getMoveController());
        if (order) {
            if (order->mQuery.mbNoDestination != 1) {
                moveGoToOwnPositionZMinus10(mpOwner->getMoveController());
            } else if (isTravelOrder(order)) {
                sVector4 point;
                pathItemGetPosition(order->mPath.getItem(0), &point, 1);
                targetRefSetPosition(&mTarget, &point, 0.0f);
            }
        }
    } else {
        const sVector4* position = targetRefGetPosition(&mTarget);
        unitHeadForPosition(unitGetMovement(mpOwner), position, 0.0f, -1.0f, 0);
    }
    return mpOwner->getMoveController()->isSwimming() == 0;
}

int cSwimOrder::getMarkerState() const {
    cOrder* current = actionStackGetBottomAction(mpActions);
    int result = 0;
    if (current == this) {
        result = 0xB;
    }
    return result;
}

bool cSwimOrder::onEnemyNotificationEvent(cEnemyNotificationEvent* msg) {
    return false;
}

bool cSwimOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    return false;
}

bool cSwimOrder::onDrowningMessage(cDrowningMessage* msg) {
    mbDrowning = true;
    return false;
}

void* cSwimOrder::getClassId() {
    return &gSwimOrderMsgClassId;
}

bool cSwimOrder::ignoresOrders() {
    return mbDrowning;
}

int cSwimOrder::getLinkGroup() {
    return 0;
}

cSwimOrder::~cSwimOrder() {}

// the type id of a message class M
template <class M> int msgTypeId();

template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline int msgTypeId<cEnemyNotificationEvent>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline int msgTypeId<cDrowningMessage>() { return getMsgTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId); }

// the static initialiser registers the three handlers
cMsgClassId gSwimOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cSwimOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gSwimOrderMsgClassId, msgTypeId<cIncomingProjectileMessage>(), &cSwimOrder::onIncomingProjectileMessage);
static cMsgNode<cSwimOrder, cEnemyNotificationEvent> sEnemyNotificationEventNode(gSwimOrderMsgClassId, msgTypeId<cEnemyNotificationEvent>(), &cSwimOrder::onEnemyNotificationEvent);
static cMsgNode<cSwimOrder, cDrowningMessage> sDrowningMessageNode(gSwimOrderMsgClassId, msgTypeId<cDrowningMessage>(), &cSwimOrder::onDrowningMessage);
