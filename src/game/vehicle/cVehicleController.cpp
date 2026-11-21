// the vehicle movement controller base
#include "game/cMovingUnit.h"
#include "game/net/cGame.h"
#include "game/cAnimatedModel.h"
#include "game/cWaterVehicleController.h"
#include "game/cWaterVehicleBase.h"

extern "C" {
int unitIsInvulnerable(cMovingUnit* unit);
void unitStartPlayerRumble(cPhysicsObject* unit, f32 strength);
}

cVehicleController::cVehicleController(cMovingUnit* unit)
    : cMovementController(unit) {
}

cVehicleController::~cVehicleController() {
}

// hurts the unit that sank below the ground by `height`, in proportion to its depth
// a remote unit in a network game takes no damage here
extern "C" void unitApplySinkDamage(cSurfaceVehicleController* controller, f32 height, f32 scale) {
    if (unitIsInvulnerable(controller->mpUnit) == 0) {
        f32 damage;
        if (gGame.mIsNetworkGame && controller->mpUnit->mRemote) {
            damage = 0.0f;
        } else if (controller->mpUnit->getHealth() > 0.0f) {
            cMovingUnit* unit = controller->mpUnit;
            f32 depth = height - unit->mPosition.y;
            cNodeHierarchy* resource = unit->mpModel->mpResource;
            f32 extent = resource->mMax.y - resource->mMin.y;
            if (depth > scale) {
                damage = 0.01f * unit->getInfo()->mMaxHealth;
                damage *= 0.75f * depth / extent;
                if (damage < 1.0f) {
                    damage = 1.0f;
                }
                controller->mpUnit->reduceHealth((s16)damage, 0);
                unitStartPlayerRumble(reinterpret_cast<cPhysicsObject*>(controller->mpUnit), damage);   // cPhysicsObject: the partial interface of the unit classes
                f32 limit = (controller->mpUnit->getInfo()->mSmoulderingThreshold + controller->mpUnit->getInfo()->mBurningThreshold) * 0.5f;
                f32 heat = controller->mpUnit->mHeat;
                if (heat > limit) {
                    controller->mpUnit->mHeat = limit;
                }
            }
        }
    }
}
