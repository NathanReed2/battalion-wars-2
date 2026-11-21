// cSurfaceVehicleControlOrder: a surface vehicle's controller behaviour and its message handler list.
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

extern f32 gFrameTime;                        // time of one frame
extern const f32 gReverseDirectionHysteresis;                        // -pi / 5
extern f32 gGameTime;                        // game time (seconds)

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
u8 surfaceVehicleSetPlayerBurst(cOrderUnit* unit, int mode);
int vehicleWeaponIsAiming(cMovingUnit* unit);
}

struct sVehicleNetState;  // cTroop: a state object (a cUnitNetSender)
extern "C" {
void unitStateSetFloat(sVehicleNetState* state, f32 value);
float __fabsf(float x);
}

// v seen from the frame of a matrix: v turned by the rigid inverse
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix* frame) {
    sVector4 inverse[4];
    invertRigid(inverse, frame->mRow);
    turnDirection(out, &v, inverse);
}

cSurfaceVehicleControlOrder::cSurfaceVehicleControlOrder(cOrderUnit* owner, int kind) : cPadControlOrder(owner, kind) {
    mDirectionHysteresis = 0.7853982f;                        // pi / 4
}

// the end-of-mission message reaches the unit first; then the aim input of the controller (stored angles with the camera control held) goes to the steering
bool cSurfaceVehicleControlOrder::update(f32 time) {
    cPlayerController* controller;
    cPlayerInput* screen;
    cOrderUnit* owner;
    cSurfaceVehicleController* steer;
    if (gGame.mVictoryArmy != -1) {
        cMissionEndMessage message(gGame.mVictoryArmy, 0, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    owner = mpOwner;
    if (gGame.mVictoryDanceArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mVictoryDanceArmy, 1, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    if (gGame.mDefeatLamentArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mDefeatLamentArmy, 0, 1);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    controller = owner->mpController;
    screen = controller->mpScreen;
    steer = reinterpret_cast<cSurfaceVehicleController*>(owner->getSurfaceController());
    if (!controller->mbLookModifierHeld || screen->mControl60Output) {
        steerSetTurretAim(steer, 0, 0.0f, 0.0f);
    } else {
        steerSetTurretAim(steer, 1, owner->mAimAngles.y, owner->mAimAngles.x);
    }
    vehicleSteerFromControllerInput(this, controller, owner, steer);
    return cPadControlOrder::update(time);
}

extern "C" {
void vehicleSteerFromControllerInput(cSurfaceVehicleControlOrder* self, cPlayerController* controller, cOrderUnit* owner, cSurfaceVehicleController* steer) {
    if (!controller || (controller && controller->mFlags178C)) {
        steerSetDriveSpeed(steer, 0.0f);
        return;
    }
    sControllerCameraView* view = controller->mpCamera;
    cSurfaceVehiclePhysics* physics = owner->getPhysicsController();
    cUnitNetSender* network = 0;
    if (gGame.mIsNetworkGame && self->mpOwner->mpNetSender) {
        network = self->mpOwner->mpNetSender;
    }
    f32 speed = psDot3(&owner->mRect, &owner->mForward);
    f32 turn = 0.0f;
    int steering = 0;
    int hold = 0;
    if (reinterpret_cast<cReflect*>(owner->getInfo())->isKindOf(&cGroundVehicleBase::sClass)) {
        if (inputOf(controller, 8)) {
            surfaceVehicleSetPlayerBurst(owner, 1);
        } else {
            surfaceVehicleSetPlayerBurst(owner, 0);
        }
    }
    int driving;
    if (controller->interaction().mbCanUseCursor && owner->getInfo()->mDisableStrafeWhenNotLocked) {
        driving = controller->mActive;
    } else {
        driving = 1;
        if (!controller->interaction().mbCanUseCursor) {
            if (!inputOf(controller, 60)) {
                driving = 0;
            }
        }
    }
    f32 forward;
    f32 backward;
    if (driving) {
        steering = 1;
        // the unit's forward vector in the view's frame; the result is not used
        sVector4 stick;
        sVector4 local;
        toFrameOf(&local, owner->mForward, reinterpret_cast<const sMatrix*>(&view->pad_000[0x30]));
        f32 left = inputOf(controller, 22);
        f32 right = inputOf(controller, 23);
        stick.x = right - left;
        stick.y = 0.0f;
        f32 back = inputOf(controller, 1);
        f32 front = inputOf(controller, 0);
        stick.w = 1.0f;
        stick.z = front - back;
        turn = atan2(stick.x, stick.z);
        f32 magnitude = vecLength(&stick);
        if (magnitude < 0.1f) {
            if (!controller->interaction().mbCanUseCursor) {
                if (vehicleWeaponIsAiming(reinterpret_cast<cMovingUnit*>(owner))) {
                    hold = 1;
                } else {
                    steering = 0;
                }
            } else {
                steering = 0;
            }
        }
        f32 absTurn = __fabs(turn);
        bool inFront = absTurn <= 1.5707964f + self->mDirectionHysteresis;
        f32 limit;
        cOrderUnit* own = controller->mpOwnUnit;
        if (own) {
            if (controller->mActive) {
                limit = 0.017453292f * own->getInfo()->mSteeringClampAngleLocked;
            } else {
                limit = 0.017453292f * own->getInfo()->mSteeringClampAngle;
            }
        } else {
            limit = 0.7853982f;
        }
        if (inFront) {
            self->mDirectionHysteresis = 0.7853982f;
            turn = clampInPlaceBySteps(turn, -limit, limit);
            forward = magnitude;
            backward = 0.0f;
        } else {
            forward = 0.0f;
            backward = magnitude;
            self->mDirectionHysteresis = gReverseDirectionHysteresis;
            limit = 3.1415927f - limit;
            if (turn > -limit) {
                turn = turn >= 0.0f ? turn : -limit;
            }
            if (turn < limit) {
                turn = -turn >= 0.0f ? turn : limit;
            }
            turn += 3.1415927f;
        }
        if (turn > 3.1415927f) {
            turn -= 6.2831855f;
        } else if (turn < -3.1415927f) {
            turn += 6.2831855f;
        }
    } else {
        forward = inputOf(controller, 0);
        backward = inputOf(controller, 1);
    }
    f32 throttle = forward - backward;
    if (throttle == 0.0f) {
        if (__fabsf(speed) > 0.1f) {
            throttle = -(speed / physics->getParams()->attackSpeed);
            if (__fabsf(throttle) < 0.25f) {
                throttle = -(0.25f * (speed < 0.0f ? -1 : 1));
            }
        }
        steer->mbBraking = 1;
    } else {
        int throttleSign = throttle < 0.0f ? -1 : 1;
        int speedSign = speed < 0.0f ? -1 : 1;
        if (speedSign == throttleSign) {
            steer->mbBraking = 0;
        } else {
            steer->mbBraking = 1;
        }
    }
    throttle = throttle * physics->getParams()->attackSpeed;
    if (network) {
        stateSetNone(network);
        bool aimsAtTarget = false;
        cOrderUnit* unit = self->mpOwner;
        if (controller->interaction().mbCanUseCursor && controller->mActive) {
            aimsAtTarget = true;
        }
        cOrderUnit* object;
        if (aimsAtTarget) {
            object = controller->mTimer.mpTarget;
        } else {
            object = controller->mpPicked;
        }
        if (object && controller->mActive) {
            cObjectId id;
            id.mValue = object->mId;
            stateSetObject(network, &id);
        } else {
            stateSetFloat(network, unit->mAimAngles.x);
            unitStateSetFloat(reinterpret_cast<sVehicleNetState*>(network), self->mpOwner->mAimAngles.y);
        }
    }
    steerSetDrive(steer, steering, hold, throttle, atan2f(view->mForward.x, view->mForward.z), turn);
}

u8 vehiclePhysicsIsSimulated(cSurfaceVehiclePhysics* controller) {
    return controller->mFlag1C;
}

const sVector4* unitGetRotationAngles(cPhysicsObject* unit) {
    return &unit->mAngles;
}

cOrderUnit* aimGetPickedObject(cPlayerAim* aim) {
    return aim->mpPicked;
}

const sVector4* unitGetAngularVelocity(cPhysicsObject* unit) {
    return &unit->mAngularVelocity;
}
}

// takes the button (item 0x35) when it is pressed, then item 0x36's bit 1 is cleared and the owner's slot 0x420 runs
int cSurfaceVehicleControlOrder::handleActionButton(cPlayerController* controller) {
    int pressed;
    if (controller->mItemDisabled35) {
        pressed = 0;
    } else {
        pressed = controller->mItem35.mState1;
    }
    if (pressed) {
        controller->mItem36.mState1 = 0;
        return mpOwner->useSpecialAbility();
    }
    return 0;
}

// the type id of the message class (the statics live with the message senders)
extern s8 gSubmarineDiveMessageTypeIdGuard;
extern s32 gSubmarineDiveMessageTypeId;

template <class M>
s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cSubmarineDiveMessage>() { return getMsgTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId); }

// a submarine's dive or surface message: the matching order is started when the submarine can do it
bool cSurfaceVehicleControlOrder::onSubmarineDiveMessage(cSubmarineDiveMessage* msg) {
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    if (submarine->mBase->mWaterVehicleFlags & 1) {
        cOrder* order = 0;
        if (submarine->mSubmerged > 0.9f) {
            if (msg->mDive == 0 && waterVehicleCanSurface(submarine)) {
                order = new cSubmarineDiveControlOrder(mpOwner, 0);
            }
        } else if (msg->mDive == 1 && waterVehicleCanDive(submarine)) {
            order = new cSubmarineDiveControlOrder(mpOwner, 1);
        }
        if (order) {
            actionStackPushAction(mpActions, order);
        }
    }
    return false;
}

// inline, its copy follows cPadControlOrder::getOrderType's at the end of the file
inline void* cSurfaceVehicleControlOrder::getClassId() {
    return &gSurfaceVehicleControlOrderMsgClassId;
}

inline cSurfaceVehicleControlOrder::~cSurfaceVehicleControlOrder() {}

// the static initialiser registers the handler
cMsgClassId gSurfaceVehicleControlOrderMsgClassId(&gPadControlOrderMsgClassId);
static cMsgNode<cSurfaceVehicleControlOrder, cSubmarineDiveMessage> sSubmarineDiveMessageNode(gSurfaceVehicleControlOrderMsgClassId, &cSurfaceVehicleControlOrder::onSubmarineDiveMessage);
