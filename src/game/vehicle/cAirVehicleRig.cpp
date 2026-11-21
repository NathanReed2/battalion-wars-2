// The air vehicle's animation rig.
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
#include "game/fxMath.h"

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
}

static inline cAirVehicle* airOf(cUnit* unit) {
    return reinterpret_cast<cAirVehicle*>(unit);
}

// the unit seen through the table of all its virtuals (cOrderUnit)
static inline cOrderUnit* slotsOf(cUnit* unit) {
    return reinterpret_cast<cOrderUnit*>(unit);
}

extern f32 gGameTime;                // the game time (table entries run out when it passes their expiry)
extern f32 gFrameTime;                // the time of one frame
extern "C" {
int unitIsActive(cUnit* unit);
}

cAirVehicleRig::cAirVehicleRig() {
    mBladeAngle = 0.0f;
    mBladeSpeed = 0.0f;
    mpRigSetup = 0;
    mpPoseNodes[0] = 0;
    mpPoseNodes[1] = 0;
    mpPoseNodes[2] = 0;
    mpPoseNodes[3] = 0;
    mpPoseNodes[4] = 0;
    mpPoseNodes[5] = 0;
    mpPoseNodes[6] = 0;
    mpVehicleBase = 0;
    clear();
}

cAirVehicleRig::~cAirVehicleRig() {
}

void cAirVehicleRig::clear() {
    for (int i = 0; i < 8; i++) {
        mpRotorNodesA[i] = 0;
        mpRotorNodesB[i] = 0;
    }
}

void cAirVehicleRig::initRig(cUnit* unit, void* b, void* c) {
    mpOwnerUnit = reinterpret_cast<int>(unit);
    mpVehicleBase = b;
    mpRigSetup = c;
}

extern const sQuaternion kQuaternionIdentity;      // (0, 0, 0, 1), the rotation that turns nothing

// the rig's unit
static inline cUnit* unitOf(cAirVehicleRig* helper) {
    return reinterpret_cast<cUnit*>(helper->mpOwnerUnit);
}

static inline void setIdentity(sQuaternion* q) {
    q->x = kQuaternionIdentity.x;
    q->y = kQuaternionIdentity.y;
    q->z = kQuaternionIdentity.z;
    q->w = kQuaternionIdentity.w;
}

// the rotation turned about the x axis by the half angle (a product with (sin, 0, 0, cos), computed once)
static inline void rotateXByHalf(sQuaternion* rotation, f32 half) {
    sQuaternion q = *rotation;
    f32 c = (f32)cos(half);
    f32 s = (f32)sin(half);
    rotation->x = q.w * s + q.x * c;
    rotation->y = q.y * c + q.z * s;
    rotation->z = q.z * c - q.y * s;
    rotation->w = q.w * c - q.x * s;
}

// by the angle
static inline void rotateX(sQuaternion* rotation, f32 angle) {
    f32 half = angle;
    half *= 0.5f;
    rotateXByHalf(rotation, half);
}

// rotateX with the half angle as a division by 2
static inline void rotateXDiv(sQuaternion* rotation, f32 angle) {
    f32 half = angle / 2.0f;
    rotateXByHalf(rotation, half);
}

// ... and about the y axis
static inline void rotateY(sQuaternion* rotation, f32 angle) {
    sQuaternion q = *rotation;
    f32 c = (f32)cos(angle * 0.5f);
    f32 s = (f32)sin(angle * 0.5f);
    rotation->x = q.x * c - q.z * s;
    rotation->y = q.w * s + q.y * c;
    rotation->z = q.z * c + q.x * s;
    rotation->w = q.w * c - q.y * s;
}

// rotateY with both half angles as a division by 2
static inline void rotateYDiv1(sQuaternion* rotation, f32 angle) {
    sQuaternion q = *rotation;
    f32 c = (f32)cos(angle / 2.0f);
    f32 s = (f32)sin(angle / 2.0f);
    rotation->x = q.x * c - q.z * s;
    rotation->y = q.w * s + q.y * c;
    rotation->z = q.z * c + q.x * s;
    rotation->w = q.w * c - q.y * s;
}
// rotateY with the half angle divided by 2.0f
static inline void rotateYDiv2(sQuaternion* rotation, f32 angle) {
    sQuaternion q = *rotation;
    f32 c = (f32)cos(angle / 2.0f);
    f32 s = (f32)sin(angle / 2.0f);
    rotation->x = q.x * c - q.z * s;
    rotation->y = q.w * s + q.y * c;
    rotation->z = q.z * c + q.x * s;
    rotation->w = q.w * c - q.y * s;
}

// the rotation a node starts from, stored in the joint data the node points to
struct sJointBase {
  u8 pad_00[0x50];
  sQuaternion mRotation;
};

static inline const sQuaternion* baseRotation(const cModelNode* node) {
    return &static_cast<const sJointBase*>(node->mpPolynode)->mRotation;
}

// the control input of the helper's unit
static inline sFlightPhysicsView* inputOf(cAirVehicleRig* helper) {
    return airOf(unitOf(helper))->mpFlightPhysics;
}

// nodes 0 and 1 turned about x by a quarter of the input's mBankTarget (node 1 the other way, each after its
// joint's base rotation), node 6 by half of its mPitchTarget
extern "C" void airRigPoseNodes0And1And6(cAirVehicleRig* helper) {
    sFlightPhysicsView* input = inputOf(helper);
    sQuaternion rotA;
    sQuaternion rotB;
    if (helper->mpPoseNodes[0] && helper->mpPoseNodes[1]) {
        setIdentity(&rotA);
        f32 bankTarget = input->mBankTarget;
        if (bankTarget > 0.0f) {
            f32 angle = 0.25f * -bankTarget;
            rotateX(&rotA, angle);
        } else if (bankTarget < 0.0f) {
            f32 angle = 0.25f * -bankTarget;
            rotateX(&rotA, angle);
        }
        rotB = rotA;
        rotB.w *= -1.0f;
        if (helper->mpPoseNodes[0]) {
            const sJointBase* joint = static_cast<const sJointBase*>(helper->mpPoseNodes[0]->mpPolynode);
            if (joint) {
                rotA = quaternionMultiply(joint->mRotation, rotA);
            }
        }
        if (helper->mpPoseNodes[1]) {
            const sJointBase* joint = static_cast<const sJointBase*>(helper->mpPoseNodes[1]->mpPolynode);
            if (joint) {
                rotB = quaternionMultiply(joint->mRotation, rotB);
            }
        }
        helper->mpPoseNodes[0]->mRotation = rotA;
        helper->mpPoseNodes[1]->mRotation = rotB;
    }
    if (helper->mpPoseNodes[6]) {
        setIdentity(&helper->mpPoseNodes[6]->mRotation);
        f32 pitchTarget = input->mPitchTarget;
        if (input->mPitchTarget > 0.0f) {
            f32 angle = 0.5f * input->mPitchTarget;
            rotateX(&helper->mpPoseNodes[6]->mRotation, angle);
        } else {
            f32 angle = 0.5f * input->mPitchTarget;
            rotateX(&helper->mpPoseNodes[6]->mRotation, angle);
        }
    }
}

extern "C" void airRigPoseNodes2And3(cAirVehicleRig* helper) {
    f32 angle;
    if (unitOf(helper)->mSpeed > 5.0f) {
        angle = 0.0f;
    } else {
        angle = -1.5707964f * (5.0f - unitOf(helper)->mSpeed);
    }
    if (helper->mpPoseNodes[2]) {
        setIdentity(&helper->mpPoseNodes[2]->mRotation);
        rotateXDiv(&helper->mpPoseNodes[2]->mRotation, angle);
    }
    if (helper->mpPoseNodes[3]) {
        setIdentity(&helper->mpPoseNodes[3]->mRotation);
        rotateXDiv(&helper->mpPoseNodes[3]->mRotation, angle);
    }
}

extern "C" void airRigPoseNodes4And5(cAirVehicleRig* helper) {
    if (helper->mpPoseNodes[4] || helper->mpPoseNodes[5]) {
        sFlightPhysicsView* input = inputOf(helper);
        sQuaternion turn;
        setIdentity(&turn);
        rotateYDiv2(&turn, -input->mBankTarget / 3.0f);
        if (helper->mpPoseNodes[4]) {
            const sJointBase* joint = static_cast<const sJointBase*>(helper->mpPoseNodes[4]->mpPolynode);
            if (joint) {
                sQuaternion product = quaternionMultiply(joint->mRotation, turn);
                helper->mpPoseNodes[4]->mRotation = product;
            }
        }
        if (helper->mpPoseNodes[5]) {
            const sJointBase* joint = static_cast<const sJointBase*>(helper->mpPoseNodes[5]->mpPolynode);
            if (joint) {
                sQuaternion product = quaternionMultiply(joint->mRotation, turn);
                helper->mpPoseNodes[5]->mRotation = product;
            }
        }
    }
}

extern "C" void airRigSpinNodes(cAirVehicleRig* helper) {
    helper->mBladeAngle = helper->mBladeAngle + helper->mBladeSpeed;
    sQuaternion turn = kQuaternionIdentity;
    rotateYDiv1(&turn, helper->mBladeAngle);
    for (u32 i = 0; i < helper->mRotorNodeCount; i++) {
        helper->mpRotorNodesA[i]->mRotation = turn;
        helper->mpRotorNodesB[i]->mRotation = turn;
    }
}

// when the unit is alive and its life state is 1 (or 2 with bit 0x10 of its flags clear), updates the rig
// and marks the unit (bit 0x20000 of its flags)
void cAirVehicleRig::animateJoints() {
    if (objectIsLive(reinterpret_cast<cObject*>(mpOwnerUnit))) {
        bool run = false;
        unitOf(this)->getLifeState();         // result unused: the life state is read twice
        switch (unitOf(this)->getLifeState()) {
        case 1:
            run = true;
            break;
        case 2:
            if (!(airOf(unitOf(this))->mAirFlags & 0x10)) {
                run = true;
            }
            break;
        }
        if (run) {
            airRigFollowControllerState(this);
            airRigSpinNodes(this);
            airRigPoseNodes0And1And6(this);
            airRigPoseNodes2And3(this);
            airRigPoseNodes4And5(this);
            unitOf(this)->mFlags |= 0x20000;
        }
    }
}
#undef UNIT

// the animation of the unit follows the state of its controller: the state it wants is picked from the controller's state,
// the model's animation is switched from the one it plays, and the model advances one frame
extern "C" void airRigFollowControllerState(cAirVehicleRig* helper) {
    u16 before;
    u32 wanted;
    switch (slotsOf(unitOf(helper))->getAirController()->mFlightState) {
    case 2:
    case 3:
    case 7:
        if (airOf(unitOf(helper))->mbFiresFallingBullets) {
            f32 now = gGameTime;
            if (airOf(unitOf(helper))->mFireAnimEndTime > now) {
                wanted = 6;
            } else {
                wanted = 4;
            }
        } else {
            wanted = 1;
        }
        break;
    case 5: {
        cUnit* unit = unitOf(helper);
        f32 ground = airOf(unit)->getAirController()->traceGround();
        if (unit->mPosition.y - ground < 8.0f) {
            wanted = 3;
        } else {
            wanted = 1;
        }
        break;
    }
    default:
        wanted = 3;
    }
    cAnimatedModel* model = unitOf(helper)->getModel();
    cAnimatedModel* animation = model->getAnimatedModel();
    if (animation) {
        if (wanted != animation->mAnimationState) {
            switch (animation->mAnimationState) {
            case 4:
                animation->playAnimation(5, 0.0f);
                break;
            case 5:
                if (wanted == 6) {
                    animation->queueAnimation(6, 0.0f);
                } else {
                    animation->playAnimation(7, 0.0f);
                }
                break;
            case 6:
                animation->playAnimation(7, 0.0f);
                break;
            case 7:
                if (wanted == 4) {
                    animation->queueAnimation(4, 0.0f);
                } else {
                    animation->playAnimation(5, 0.0f);
                }
                break;
            case 0:
                animation->queueAnimation(1, 0.0f);
                break;
            case 1:
                if (wanted != 4) {
                    if (wanted == 6) {
                        animation->playAnimation(5, 0.0f);
                    } else {
                        animation->playAnimation(2, 0.0f);
                    }
                    if (airOf(unitOf(helper))->mpSounds) {
                        airOf(unitOf(helper))->mpSounds->playLandingGearDown(&unitOf(helper)->mPosition);
                    }
                }
                break;
            case 2:
                animation->queueAnimation(3, 0.0f);
                break;
            case 3:
                animation->queueAnimation(0, 0.0f);
                if (airOf(unitOf(helper))->mpSounds) {
                    airOf(unitOf(helper))->mpSounds->playLandingGearUp(&unitOf(helper)->mPosition);
                }
                break;
            default:
                model->queueAnimation(3, 0.0f);
            }
        }
        before = animation->mAnimationState;
        f32 dt = gFrameTime;
        model->advanceAnimation(dt);
        if (before != animation->mAnimationState) {
            if (animation->mAnimationState == 1 || animation->mAnimationState == 3) {
                if (airOf(unitOf(helper))->mpSounds) {
                    airOf(unitOf(helper))->mpSounds->stopLandingGearLoop();
                }
            }
        }
    }
}

// empty
extern "C" void modelInstanceQueueAnimation() {
}

cAirVehicleRigSetup gAirVehicleRigSetup;
