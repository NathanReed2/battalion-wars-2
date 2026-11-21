// cDodgeOrder: an order of a unit, a step away from an object picked at random.
#include "game/cDodgeOrder.h"
#include "game/cCowerOrder.h"
#include "game/cTroop.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cMsgNode.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cCombatDiveOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/physics_calls.h"
#include "game/sprite_calls.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/net/cStrafeOrder.h"
#include "game/msl_math_calls.h"
#include "game/net/sTargetRef.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCubicCurve.h"

// functions of units not written yet
extern "C" {
void characterUpdateLastAim(cOrderUnit* unit);
}
cDodgeOrder::cDodgeOrder(cOrderUnit* unit, cOrderUnit* target) : cOrder(unit, 0, 0) {
    targetRefSetPosition(&mTarget, &target->mPosition, 0.0f);
    characterUpdateLastAim(mpOwner);
}

bool cDodgeOrder::update(f32) {
    f32 z;
    f32 distance;
    mpOwner->getMoveController();
    cOrderUnit* unit = mpOwner;
    sVector4 away = psSub3(unit->mPosition, *targetRefGetPosition(&mTarget));        // from the target to the unit, flat
    away.y = 0.0f;
    f32 length = psSqrtNewton(psLengthSq3(&away));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        away.x *= inverse;
        away.y *= inverse;
        away.z *= inverse;
    } else {
        away.x = away.y = away.z = 0.0f;
    }
    int choice = randomU32Below(7);
    cOrder* order = 0;
    if (unit->getTypeData()->mCanDoEvasiveJump == 0) {
        switch (choice) {
        case 0:
            choice = 5;
            break;
        case 1:
            choice = 6;
            break;
        case 2:
            choice = randomFloatBelow(1.0f) < 0.5f ? 5 : 6;
            break;
        }
    }
    sVector4 destination;
    switch (choice) {
    case 0:
    case 1:
    case 2:
        if (choice == 2) {
            destination.x = 0.0f;
            destination.z = 0.0f;
        } else {
            f32 sine = (f32)sin(1.5707964f);
            f32 cosine = (f32)cos(1.5707964f);
            f32 x = away.x;
            z = away.z;
            away.z = cosine * z - sine * x;
            away.x = sine * z + cosine * x;
            distance = 5.0f;
            scaleInPlace(&away, distance);
            if (choice == 0) {
                sVector4 negated;
                psNeg3(&negated, away);
                psCopyVec4(&away, &negated);
            }
            destination.x = away.x;
            destination.z = away.z;
        }
        destination.y = unit->getTypeData()->mJumpHeight;
        order = new cJumpOrder(mpOwner, &destination.x, false, 0, 0.0f, 0);
        break;
    case 5:
        order = new cCombatDiveOrder(mpOwner, 0);
        break;
    case 6:
        order = new cCombatDiveOrder(mpOwner, 1);
        break;
    case 3: {
        assign(destination, psScale4(mpOwner->mRight, -unit->getTypeData()->mStrafeSpeed));
        order = new cStrafeOrder(mpOwner, destination, 2.0f);
        break;
    }
    case 4: {
        assign(destination, psScale4(mpOwner->mRight, unit->getTypeData()->mStrafeSpeed));
        order = new cStrafeOrder(mpOwner, destination, 2.0f);
        break;
    }
    }
    if (order) {
        actionStackStopCurrent(mpActions);
        actionStackPushAction(mpActions, order);
        return false;
    }
    return true;
}

int cDodgeOrder::getOrderType() const {
    return 4;
}

cDodgeOrder::~cDodgeOrder() {}
