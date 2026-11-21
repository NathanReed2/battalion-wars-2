// cDriveOffCarrierOrder: a countdown behaviour of a ground vehicle; the action stack of a unit (cActionStack)
// and the behaviour cSurfaceVehicleControlOrder with its message handler list.
#include "game/net/cDriveOffCarrierOrder.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/net/cSubmarineDiveControlOrder.h"
#include "game/net/cSubmarineDiveMessage.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cPlayerAim.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/physics_calls.h"
#include "game/net/sUnitProfile.h"
#include "game/cGroundVehicle.h"
#include "game/cUnit.h"
#include "game/cAnimatedModel.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/cObjectId.h"
#include "game/net/cActionStack.h"
#include "game/net/cMissionEndMessage.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cGame.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cUnitNetSender.h"
#include "game/cGroundVehicleBase.h"
#include "game/cAirVehicle.h"
#include "game/cMovingUnit.h"
#include "game/cUnitBase.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/msl_math_calls.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"
#include "game/unit_inlines.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/net/cOrder.h"

extern f32 gFrameTime;                        // time of one frame
extern const f32 gReverseDirectionHysteresis;                        // -pi / 5
extern f32 gGameTime;                        // game time (seconds)
sActionStack gFinishedActionStack;                      // the stack of the finished actions

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void unitStopMovement(void* block, int value);
int unitSteerAlongDirection(void* block, const sVector4* direction, int a, f32 b);
int vehicleWeaponIsAiming(cMovingUnit* unit);
}

struct sVehicleNetState;  // cTroop: a state object (a cUnitNetSender)
extern "C" {
float __fabsf(float x);
}

static inline void invertRigidXyCut(sVector4* inverse, const sVector4* m) {
    inverse[0].x = m[0].x;
    inverse[0].y = m[1].x;
    inverse[0].z = m[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = m[0].y;
    inverse[1].y = m[1].y;
    inverse[1].z = m[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = m[0].z;
    inverse[2].y = m[1].z;
    inverse[2].z = m[2].z;
    inverse[2].w = 0.0f;
    psXformDirXyCut(&inverse[3], &m[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// a point seen from the frame of a matrix: p through the rigid inverse
static inline void pointToFrameOf(sVector4* out, const sVector4* p, const sMatrix* frame) {
    sVector4 inverse[4];
    invertRigidXyCut(inverse, frame->mRow);
    psXformPoint(out, p, inverse);
}

cDriveOffCarrierOrder::cDriveOffCarrierOrder(cOrderUnit* owner, cOrderUnit* target) : cOrder(owner, 5, 0) {
    mpTarget = target;
    cAnimatedModel* model = target->getModel();
    mDistanceLeft = clampByOd(3.0f * model->mBoundingRadius, 10.0f, 20.0f);
    mStartHeight = mpOwner->mPosition.y;
    sSurfaceDriveState* hit = mpOwner->getSurfaceController();
    hit->mbDrivingOffCarrier = 1;
    mfPhaseEnd = 10.0f + orderGetTime(this);
}

cDriveOffCarrierOrder::~cDriveOffCarrierOrder() {
    if (mpOwner->isKindOf(&cGroundVehicle::sClass)) {
        sSurfaceDriveState* hit = mpOwner->getTerrainController();
        hit->mbDrivingOffCarrier = 0;
    }
}

bool cDriveOffCarrierOrder::update(f32) {
    bool expired = mfPhaseEnd <= orderGetTime(this);
    if (expired || mDistanceLeft <= 0.0f) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        return true;
    }
    sVector4 direction;
    direction.x = 0.0f;
    direction.y = 0.0f;
    direction.z = 8.0f;
    direction.w = 1.0f;
    unitSteerAlongDirection(unitGetMovement(mpOwner), &direction, 1, 0.0f);
    f32 speed = mpOwner->mSpeed;
    f32 frame = gFrameTime;
    mDistanceLeft -= speed * frame;
    return false;
}

// how far in front of the target's zone the point asked about is: the direction to approach from (up) and the height the action asks for
f32 cDriveOffCarrierOrder::getRequestedHeight(sActionQuery* query, sVector4* up) {
    // per army of the target: the half length of the zone behind the target, and the direction (y, z) of the
    // approach
    static f32 sAirZone[7] = {6.25f, 7.9f, 5.89f, 3.0f, 1.0f, 1.0f, 4.26f};                                                   // (the next word is the alignment of sAirDirection)
    static f32 sAirDirection[14] = {4.97f, -1.12f, 5.06f, -2.42f, 5.75f, -1.54f, 5.2f, -1.16f, 1.0f, -0.25f, 1.0f, -0.25f, 0.1f, 50.0f};
    sVector4 local;
    f32 zones[7] = {7.3f, 1.0f, 1.0f, 10.2f, 1.0f, 1.0f, 14.45f};
    f32 directions[14] = {4.57f, 1.2f, 1.0f, 0.25f, 1.0f, 0.25f, 4.7f, 1.1f, 1.0f, 0.25f, 1.0f, 0.25f, 5.0f, 0.001f};
    cOrderUnit* target = mpTarget;
    pointToFrameOf(&local, reinterpret_cast<const sVector4*>(query), reinterpret_cast<const sMatrix*>(&target->mRight));   // the record starts with the point
    f32 z = local.z;
    f32 depth = __fabsf(z);
    f32 zone;
    if (target->isKindOf(&cAirVehicle::sClass)) {
        zone = sAirZone[mpTarget->mArmy];
        up->y = sAirDirection[mpTarget->mArmy * 2];
        up->z = sAirDirection[mpTarget->mArmy * 2 + 1];
    } else {
        zone = zones[mpTarget->mArmy];
        up->y = directions[mpTarget->mArmy * 2];
        up->z = directions[mpTarget->mArmy * 2 + 1];
    }
    f32 height = -1.0f;
    if (depth < zone + up->y) {
        up->x = 0.0f;
        up->w = 0.0f;
        f32 slope = __fabsf(up->z) / up->y;
        if (depth < zone) {
            psCopyVec4(up, &gAxisY);
            height = mStartHeight;
        } else {
            psXformDirInPlace(up, up, &mpTarget->mRight);                // the direction in the target's frame to the world
            f32 length = psSqrtNewton(psLengthSq3(up));
            if (length > 1e-6f) {
                f32 inverse = 1.0f / length;
                up->x = up->x * inverse;
                up->y = up->y * inverse;
                up->z = up->z * inverse;
            } else {
                up->x = up->y = up->z = 0.0f;
            }
            f32 intoZone = depth - zone;
            height = mStartHeight - intoZone * slope;
        }
    }
    return height;
}

int cDriveOffCarrierOrder::getOrderType() const {
    return 0x2F;
}

extern "C" {

cActionStack::cActionStack() {
    mpCurrent = 0;
    mLastUpdateTime = -1.0f;
}

cActionStack::~cActionStack() {
    actionStackPopAll(this, this);
    actionStackDeleteFinished();
}

// the clock first, then the top action after the elapsed time
void actionStackUpdate(cActionStack* actions, cUnit* unit) {
    f32 now = gGameTime;
    f32 last = actions->mLastUpdateTime;
    bool started = last >= 0.0f;
    f32 elapsed = now - (started ? last : 0.0f);
    cOrder* current = actions->mpCurrent;
    if (current) {
        switch (current->update(elapsed)) {
        case 0:
            break;
        case 1:
            if (actions->mpCurrent == current) {
                actionStackPopTop(actions, actions, 0);
            }
            break;
        }
    }
    actionStackDeleteFinished();
    if (!actions->mpCurrent) {
        actionStackPushAction(actions, unit->createDefaultOrder(0));
    }
    actions->mLastUpdateTime = now;
}

int actionStackPushAction(cActionStack* actions, cOrder* action) {
    cOrder* order = static_cast<cOrder*>(action);
    cOrder* current;
    if (actionStackIsLinked(actions, order)
        || ((current = actions->mpCurrent) != 0 && (current->mpAbove || current->mKind == 5))) {
        return 0;
    }
    return actionStackLinkOnTop(actions, order, actions);
}

int actionStackStopCurrent(cActionStack* actions) {
    cOrder* current = actions->mpCurrent;
    if (!current || current->mpAbove || current->mKind == 5) {
        return 0;
    }
    return actionStackPopTop(actions, actions, 0);
}

int actionStackStopCurrentOfKind5(cActionStack* actions) {
    cOrder* current = actions->mpCurrent;
    if (!current || current->mpAbove || current->mKind != 5) {
        return 0;
    }
    return actionStackPopTop(actions, actions, 0);
}

// the action already sits in a stack (linked below another, or flagged): actionStackIsLinked's flag without the
// current-action tests
static inline int actionIsLinked(cOrder* action) {
    int linked = 0;
    if (action->mpBelow || action->mpAbove) {
        linked = 1;
    }
    return linked;
}

int actionStackInsertUnderCurrent(cActionStack* actions, cOrder* action) {
    int result;
    cOrder* current = actions->mpCurrent;
    if (!current || current->mpAbove || current->mKind != 5 || actionIsLinked(action)) {
        return 0;
    }
    result = 0;
    if (actionStackPopTop(actions, actions, 1)) {
        if (actionStackLinkOnTop(actions, action, actions)) {
            if (actionStackLinkOnTop(actions, current, actions)) {
                result = 1;
            }
        }
    }
    return result;
}

int actionStackClearUnderCurrent(cActionStack* actions) {
    int result;
    int cleared;
    cOrder* current = actions->mpCurrent;
    if (!current || current->mpAbove || current->mKind != 5) {
        return 0;
    }
    cleared = result = 0;
    if (actionStackPopTop(actions, actions, 1)) {
        if (actionStackPopAll(actions, actions)) {
            cleared = 1;
        }
    }
    if (cleared) {
        if (actionStackPushAction(actions, current)) {
            result = 1;
        }
    }
    return result;
}

void actionStackPopToBottomAction(cActionStack* actions) {
    cOrder* last = actionStackFindBottomAction(actions);
    if (last != actions->mpCurrent) {
        cOrder* kept = 0;
        if (actions->mpCurrent->mKind == 5) {
            kept = actions->mpCurrent;
            actionStackPopTop(actions, actions, 1);
        }
        while (actions->mpCurrent != last) {
            actionStackPopTop(actions, actions, 0);
        }
        if (kept) {
            actionStackPushAction(actions, kept);
        }
    }
}

void actionUnlink(cOrder* action) {
    if (action->mpBelow) {
        action->mpBelow->mpAbove = action->mpAbove;
    }
    if (action->mpAbove) {
        action->mpAbove->mpBelow = action->mpBelow;
    }
    action->mpAbove = 0;
    action->mpBelow = 0;
}

// the stack's top (an inline's read: the caller reads mpCurrent again for the pop)
static inline cOrder* topOf(const sActionStack* stack) { return stack->mpCurrent; }

int actionStackPopTop(cActionStack* actions, sActionStack* from, int keep) {
    cOrder* top = topOf(from);
    if (!top || (from != &gFinishedActionStack && from != actions)) {
        return 0;
    }
    bool fromActions = from == actions;
    from->mpCurrent = from->mpCurrent->mpBelow;
    actionUnlink(top);
    if (!keep) {
        if (fromActions) {
            actionStackLinkOnTop(actions, top, &gFinishedActionStack);
        } else {
            delete top;
        }
    }
    return 1;
}

int actionStackLinkOnTop(cActionStack* actions, cOrder* action, sActionStack* to) {
    if (actionStackIsLinked(actions, action) || action->mbFinished || (to != &gFinishedActionStack && to != actions)) {
        return 0;
    }
    action->mpBelow = to->mpCurrent;
    if (to == &gFinishedActionStack) {
        action->mbFinished = 1;
    } else {
        orderRaiseKindToLink(action);
        action->mpActions = actions;
    }
    to->mpCurrent = action;
    return 1;
}

int actionStackPopAll(cActionStack* actions, sActionStack* from) {
    if (from != &gFinishedActionStack && from != actions) {
        return 0;
    }
    while (from->mpCurrent) {
        if (!actionStackPopTop(actions, from, 0)) {
            return 0;
        }
    }
    return 1;
}

int actionStackIsLinked(cActionStack* actions, cOrder* action) {
    int linked = 0;
    if (action == gFinishedActionStack.mpCurrent || action == actions->mpCurrent || action->mpBelow || action->mpAbove) {
        linked = 1;
    }
    return linked;
}

cOrder* actionStackGetBottomAction(cActionStack* actions) {
    for (cOrder* action = actions->mpCurrent; action; action = action->mpBelow) {
        if (!action->mpBelow) {
            return action;
        }
    }
    return 0;
}

cOrder* actionStackFindBottomAction(cActionStack* actions) {
    for (cOrder* action = actions->mpCurrent; action; action = action->mpBelow) {
        if (!action->mpBelow) {
            return action;
        }
    }
    return 0;
}

int actionStackFindFirstAnswer(cActionStack* actions, cReflect** target, int fromBottom) {
    if (target) {
        *target = 0;
    }
    cOrder* action;
    if (fromBottom) {
        action = actionStackGetBottomAction(actions);
    } else {
        action = actions->mpCurrent;
    }
    for (; action; action = action->mpBelow) {
        int answer = action->getMarkerState();
        if (answer) {
            if (target) {
                *target = action->mTarget.mpObject;
            }
            return answer;
        }
    }
    return 0;
}

void actionStackForwardToBottomAction(cActionStack* actions, cReflect* a, cReflect* b, bool c) {
    cOrder* action = actionStackFindBottomAction(actions);
    if (action) {
        action->onTargetSwapped(a, b, c);
    }
}

int actionStackQueryBottomAction(cActionStack* actions) {
    cOrder* action = actionStackFindBottomAction(actions);
    if (action) {
        return action->isPlayerCommanded();
    }
    return 0;
}

cOrder* actionStackFindFirstVf60NotOne(cActionStack* actions) {
    for (cOrder* action = actions->mpCurrent; action; action = action->mpBelow) {
        if (action->getLinkGroup() != 1) {
            return action;
        }
    }
    return 0;
}

// the id of the target of the first attack action (kind 4 or 5), and its kind
void actionStackGetAttackTarget(cObjectId* target, void* __restrict actions, int* kind) {
    for (cOrder* action = static_cast<cActionStack*>(actions)->mpCurrent; action; action = action->mpBelow) {
        if ((u32)(action->getOrderType() - 4) <= 1) {
            cReflect* object = action->mTarget.mpObject;
            *kind = action->mKind;
            if (object) {
                target->mValue = object->mId;
            } else {
                target->mValue = gNoObject[0];
            }
            return;
        }
    }
    target->mValue = gNoObject[0];
}

// an attack action (kind 4 or 5) is in the chain
int actionStackIsAttacking(void* actions) {
    for (cOrder* action = static_cast<cActionStack*>(actions)->mpCurrent; action; action = action->mpBelow) {
        if ((u32)(action->getOrderType() - 4) <= 1) {
            return 1;
        }
    }
    return 0;
}

void actionStackGetBottomActionTarget(cObjectId* target, void* actions) {
    cOrder* last = actionStackGetBottomAction(static_cast<cActionStack*>(actions));
    if (last && last->mTarget.mpObject) {
        target->mValue = last->mTarget.mpObject->mId;
    } else {
        target->mValue = gNoObject[0];
    }
}

void actionStackReplaceWith(cActionStack* actions, cOrder* action) {
    if (actions->mpCurrent->mKind == 5) {
        actionStackClearUnderCurrent(actions);
        actionStackInsertUnderCurrent(actions, action);
    } else {
        actionStackPopAll(actions, actions);
        actionStackPushAction(actions, action);
    }
}

void actionStackDeleteFinished() {
    for (cOrder* action = gFinishedActionStack.mpCurrent; action;) {
        cOrder* next = action->mpBelow;
        actionUnlink(action);
        delete gFinishedActionStack.mpCurrent;
        gFinishedActionStack.mpCurrent = next;
        action = next;
    }
}

sActionData* actionStackGetActionData(cActionStack* actions) {
    for (cOrder* action = actions->mpCurrent; action; action = action->mpBelow) {
        sActionData* data = action->getActionData();
        if (data) {
            return data;
        }
    }
    return 0;
}

}
