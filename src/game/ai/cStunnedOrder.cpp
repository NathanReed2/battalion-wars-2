// cStunnedOrder (cOrder): a unit behaviour that plays an effect and two animations in turn.
#include "game/net/cStunnedOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/cUnit.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCharacterMovementController.h"
#include "game/cMatrix4x4.h"
#include "game/cEffectHandle.h"
#include "game/cEffectManager.h"
#include "game/cAttachPoint.h"
#include "game/cCharacter.h"
#include "game/cUnitAnimationCommand.h"
#include "game/fxMath.h"

extern f32 gFrameTime;                        // the frame time

extern "C" {
void* unitGetMovement(cOrderUnit* unit);
void* unitGetAnimation(cOrderUnit* unit);
void unitStopMovement(void* block, int value);
int unitGetAnimationState(void* block);                                       // the animation the block plays
void unitSetVelocity(cOrderUnit* unit, const sVector4* velocity);
}

cStunnedOrder::cStunnedOrder(cOrderUnit* owner, f32 time) : cOrder(owner, 5, 0) {
    mTime = time;
    mState = 0;
}

cStunnedOrder::~cStunnedOrder() {}

// states 0 effect and animation 0x18, 1 countdown, 2 animation 0x19 until 0xB, 3 until 0xB again, 4 done
bool cStunnedOrder::update(f32) {
    cOrderUnit* owner = mpOwner;
    unitStopMovement(unitGetMovement(owner), 1);
    unitSetVelocity(mpOwner, &gOrigin);
    switch (mState) {
    case 0:
        if (owner->getTypeData()->mpStunnedEffect) {
            if (!(reinterpret_cast<cCharacter*>(owner)->mCharacterFlags & 0x80000000)) {
                owner->refreshModelPlacement(0);
            }
            cEffectHandle handle;
            cMatrix4x4 attach = gIdentityMatrix;
            sVector4 position = owner->getHeadPosition();
            psCopyVec4(attach.m[3], &position.x);
            cEffectManager* effects = gEffectManager;
            effects->start(owner->getTypeData()->mpStunnedEffect, &handle, 0, 0, 0);
            handle.setAttachPoint((const cAttachPoint*)&attach);
        }
        unitPlayAnimation(unitGetAnimation(mpOwner), 0x18);
        mState = 1;
        break;
    case 1: {
        f32 frameTime = gFrameTime;
        mTime -= frameTime;
        if (mTime < 0.0f) {
            matrixLayOnSurface(&owner->mRight, &gAxisY);                 // the unit lies on the ground again
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x19);
            cTroopAnimationStateMachine* state = mpOwner->getAnimationStateMachine();
            state->mIdleAnim = 0xB;
            mActionMode = 4;
            mState = 2;
        } else {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x18);
        }
        break;
    }
    case 2:
        if (unitGetAnimationState(unitGetAnimation(mpOwner)) == 0xB) {
            mState = 3;
            mActionMode = 0;
        } else if (unitGetAnimationState(unitGetAnimation(mpOwner)) == 0x18) {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x19);
            cTroopAnimationStateMachine* state = mpOwner->getAnimationStateMachine();
            state->mIdleAnim = 0xB;
        }
        break;
    case 3:
        if (unitGetAnimationState(unitGetAnimation(mpOwner)) == 0xB) {
            mActionMode = 0;
            mState = 4;
            return true;
        }
        break;
    }
    return false;
}

bool cStunnedOrder::mayRecordPosition() {
    return false;
}

int cStunnedOrder::getOrderType() const {
    return 22;
}
