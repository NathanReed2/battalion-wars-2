// The unit animation commands (cUnitAnimationCommand: work on the unit's animation controller).
#include "game/cObject.h"
#include "game/cUnitAnimationCommand.h"
#include "game/cCharacter.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimatedModel.h"
#include "game/cUnitMovementCommand.h"
#include "game/cUnitObjectTable.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleSounds.h"
#include "game/cPickup.h"
#include "game/sPickupBase.h"
#include "game/cWaterVehicle.h"
#include "game/cMovementController.h"
#include "game/cCharacterMovementController.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cAirVehicleRig.h"
#include "game/net/cHillSlideOrder.h"
#include "game/physics_calls.h"
#include "game/net/cOrderUnit.h"
#include "game/sControlOrder.h"
#include "game/cSurfaceVehicle.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cAnimatedModel.h"
#include "game/fastSqrt.h"
#include "game/cVehicle.h"
#include "game/sUnitScanQuery.h"
#include "game/cAirVehicleNetState.h"
#include "game/sQuaternion.h"
#include "game/net/cGame.h"
#include "game/net/sAirMovementControl.h"
#include "game/cReflectionManager.h"
#include "game/cObjectId.h"
#include "game/msl_math_calls.h"
#include "game/cAirVehicleRigSetup.h"
#include "game/pathSearchKeys.h"

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
}

cUnitAnimationCommand::cUnitAnimationCommand(cUnit* owner) {
    mpOwner = owner;
}

extern "C" int unitPlayAnimation(void* block, u32 value) {
    cUnitAnimationCommand* self = static_cast<cUnitAnimationCommand*>(block);
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        u32 anim = value < 0x52 ? value : 0x52;
        anim = anim > 1 ? anim : 1;
        return animEnterState(self->mpOwner->getAnimationStateMachine(), anim, 1.0f);
    }
    cAnimatedModel* model = static_cast<cWorldObject*>(self->mpOwner)->mpModel;
    if (model->mpResource->mAnimationCount) {
        model->queueAnimation(value, 0.0f);
        return 1;
    }
    return 0;
}

// the unit's controllers: the movement controller (cMovementController) and the animation controller
static inline cMovementController* moveController(cUnit* unit) {
    return reinterpret_cast<cMovementController*>(unit->getMoveController());
}

extern "C" int unitGetAnimationState(cUnitAnimationCommand* self) {
    return self->mpOwner->getAnimationStateMachine()->mState;
}

extern "C" void unitSetIdleAnimation(cUnitAnimationCommand* self, int animation) {
    self->mpOwner->getAnimationStateMachine()->mIdleAnim = animation;
}

extern "C" void unitAnimationSetDiveRight(cUnitAnimationCommand* self, u8 value) {
    self->mpOwner->getAnimationStateMachine()->mbDiveRight = value;
}

extern "C" f32 characterGetTableValue(cUnitAnimationCommand* self, int i) {
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        return self->mpOwner->getAnimationStateMachine()->mRunSpeed[i];
    }
    return 0.0f;
}
