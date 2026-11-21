// cWaitOrder: the plain order that sends a unit to a position, and the static initialiser that registers its one message handler.
#include "game/cUnitBrain.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cMsgNode.h"
#include "game/net/event_ids.h"
#include "game/cCharacter.h"
#include "game/cLevelSettings.h"
#include "game/cAnimatedModel.h"
#include "game/cUnitBase.h"
#include "game/kuju_ps.h"
#include "game/net/cSwimOrder.h"
#include "game/cAirVehicle.h"
#include "game/sActionData.h"
#include "game/cUnitObjectTable.h"
#include "game/net/cOrder.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/vec_ops.h"

extern "C" {
int unitStopMovement(void* block, int reset);
void unitClearTargetTables(cOrderUnit* unit);
int unitGetAttackStyle(cOrderUnit* unit);
void* unitGetMovement(cOrderUnit* unit);
void unitTryBanter(cOrderUnit* unit);
int unitIsSwimming(void* block);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 speed, cReflect* object);
}

u32 gWaitOrderObjectMask[2] = { 0xF, 0 };   // the mask the iterator gets as maskB (second word unused here)

extern s8 gRunOverWarningMessageTypeIdGuard;                                 // guard of the type id of cRunOverWarningMessage
extern s32 gRunOverWarningMessageTypeId;

cWaitOrder::cWaitOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 height) : cOrder(owner, kind, 0) {
    f32 radius = height > 0.0f ? height : owner->getInfo()->mDefensiveRadius;
    if (position) {
        targetRefSetPosition(&mTarget, position, radius);
    } else {
        targetRefSetPosition(&mTarget, &owner->mPosition, radius);
    }
    unitStopMovement((u8*)mpOwner->mpAnim + 0x10, 0);
    unitClearTargetTables(mpOwner);
}

// the update; walks to the target, plays the idle or walk animation and picks the action
bool cWaitOrder::update(f32) {
    sActionData* data;
    if (unitIsSwimming(unitGetMovement(mpOwner))) {
        cSwimOrder* next = new cSwimOrder(mpOwner, 0, 5.0f, false);
        orderReplaceActions(this, next);
        return false;
    }
    bool stopped = false;
    sVector4 toTarget = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    f32 distanceSq = lengthSqXZ(toTarget);
    cAnimatedModel* model = mpOwner->getModel();
    f32 radius = mTarget.mReachRadius;
    f32 size = mpOwner->getModel()->mBoundingRadius;
    f32 radiusAgain = mTarget.mReachRadius;  // read again after the second getModel call
    f32 reachSq = (radiusAgain + size) * (radius + model->mBoundingRadius);
    int arrived = 1;
    if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
        f32 speed = mpOwner->getForwardSpeed();
        if (distanceSq < 10000.0f) {
            speed = mpOwner->getPatrolSpeed();
        }
        arrived = unitHeadForPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), 0.0f, speed, 0);
    } else if (distanceSq > reachSq) {
        cAnimatedModel* body = mpOwner->getModel();
        arrived = unitHeadForPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), body->mBoundingRadius, -1.0f, 0);
    } else {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        stopped = true;
    }
    data = getActionData();
    int result = brainEngageThreat(mpOwner->mpAnim, data, &mTarget);
    if (!result) {
        result = brainCheckPickupsAndMarkers(mpOwner->mpAnim, data);
    }
    bool nearAir = false;
    if (mpOwner->isKindOf(&cAirVehicle::sClass) && distanceSq < 10000.0f) {
        nearAir = true;
    }
    if (!result && (arrived == 1 || nearAir)) {
        brainReactToThreat(mpOwner->mpAnim);
    }
    unitTryBanter(mpOwner);
    if (mpOwner->getAnimationStateMachine()) {
        if (mpOwner->mbPOW == 0) {
            sUnitObjectSearch entries(unitGetObjectTable(mpOwner), 0, 1, gWaitOrderObjectMask[0], -1.0f);
            if (entries.mIndex != -1) {
                animEnterState(mpOwner->getAnimationStateMachine(), 0xB, 1.0f);
            } else {
                animEnterState(mpOwner->getAnimationStateMachine(), 0xA, 1.0f);
            }
        } else if (stopped) {
            animEnterState(mpOwner->getAnimationStateMachine(), 9, 1.0f);
        }
    }
    return false;
}

sActionData* cWaitOrder::getActionData() const {
    cAnimatedModel* model = mpOwner->getModel();
    f32 reach = model->mBoundingRadius + mTarget.mReachRadius;
    sVector4 toTarget = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    f32 distanceSq = lengthSqXZ(toTarget);
    if (distanceSq > reach * reach) {
        return gLevelSettings->getActionData(1, 1);
    }
    return gLevelSettings->getActionData(1, 0);
}

int cWaitOrder::isDefensive() const {
    return unitGetAttackStyle(mpOwner) == 0;
}

int cWaitOrder::sendOrderTo(cWorldObject*) const {
    return 1;
}

bool cWaitOrder::onRunOverWarningMessage(cRunOverWarningMessage*) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        orderPushActionForOwner(this);
    }
    return true;
}

cWaitOrder::~cWaitOrder() {}

// the node takes its type id from the message class inside its constructor
template <class M> s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cRunOverWarningMessage>() { return getMsgTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId); }

// the static initialiser
cMsgClassId gWaitOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cWaitOrder, cRunOverWarningMessage> sRunOverWarningMessageNode(gWaitOrderMsgClassId, &cWaitOrder::onRunOverWarningMessage);
