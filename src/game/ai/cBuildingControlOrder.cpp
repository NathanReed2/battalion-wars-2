// cBuildingControlOrder: a building's controller behaviour (derived from cPadControlOrder) and its message handler.
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/net/cAirVehicleControlOrder.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/cCamera.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/event_ids.h"
#include "game/cPhysicsObject.h"
#include "game/cCapturePoint.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/cObjectId.h"
#include "game/cUnit.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehiclePhysics.h"
#include "game/net/cGame.h"
#include "game/net/cMissionEndMessage.h"
#include "game/unit_inlines.h"
#include "game/sProjectileBase.h"
#include "game/cAnimatedModel.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/cObjectRef.h"
#include "game/cMatrix4x4.h"
#include "game/cNodeHierarchy.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cUnitBase.h"
#include "game/cWeapon.h"

extern "C" {
bool controllerIsFiring(cPlayerController* controller);
void weaponAimMatrixAtTarget(cAttachedWeapon* weapon, const sVector4* direction, cObjectId* target);   // cWeapon
int unitCanFireSelectedWeapon(cOrderUnit* unit);
class cWeapon;
}
extern f32 gFrameTime;                                // the frame time
extern sVector4 gZeroVector4;

// a building's behaviour: a capture point hands the unit over
cBuildingControlOrder::cBuildingControlOrder(cOrderUnit* owner, cOrderUnit* unit) : cPadControlOrder(owner, 1) {
    if (mpOwner->isKindOf(&cCapturePoint::sClass) && unit) {
        cOrderUnit* capturePoint = mpOwner;
        capturePointStartCapture(reinterpret_cast<cCapturePoint*>(capturePoint), reinterpret_cast<cUnit*>(unit));
        if (reinterpret_cast<cCapturePoint*>(capturePoint)->mActive) {
            if (!unitArmiesAreEqualOrArmy5(unit, mpOwner, 0)) {
                reinterpret_cast<cCapturePoint*>(capturePoint)->mActive = 0;
                reinterpret_cast<cCapturePoint*>(capturePoint)->mbFlagWasLowered = 1;
            }
        }
    }
    mElapsedTime = 0.0f;
}

// a building with a weapon turns it toward the aim point (the int is its address), places the model and fires at the
// selected (or aimed) object while the player fires; a capture point updates; the time since the start grows
void cBuildingControlOrder::updateWeapons(cPlayerController* controller, int aim) {
    cOrderUnit* owner = mpOwner;
    if (unitCanFireSelectedWeapon(owner)) {
        cAttachedWeapon* weapon = unitSelectWeapon(owner, 1);
        weaponTurnTowardPoint(reinterpret_cast<cWeapon*>(weapon), reinterpret_cast<const sVector4*>(aim));
        owner->mFlags14 |= 0x20000;
        owner->mpModel->placeJoints();
        weapon->mFlags |= 2;
        if (controllerIsFiring(owner->mpController)) {
            cOrderUnit* target;
            bool useSelection = controller->interaction().mbCanUseCursor && controller->mActive;
            if (useSelection) {
                target = controller->mTimer.mpTarget;
            } else {
                target = controller->mpPicked;
            }
            if (target) {
                cObjectIdRef id;
                id.mValue = target->mId;
                weapon->fireShot(id, &gZeroVector4);
            } else {
                cObjectIdRef id;
                id.mValue = gNoObject[0];
                weapon->fireShot(id, &gZeroVector4);
            }
        }
    }
    if (mpOwner->isKindOf(&cCapturePoint::sClass)) {
        capturePointUpdate(reinterpret_cast<cCapturePoint*>(mpOwner), 1);
    }
    f32 dt = gFrameTime;
    mElapsedTime += dt;
}

// the message goes on to the units in the capture point's seats
bool cBuildingControlOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    if (mpOwner->isKindOf(&cCapturePoint::sClass)) {
        for (u32 seat = 0; seat < 10; seat++) {
            cUnit* occupant = mpOwner->getSeats()->getSeat(seat)->mpUnit;
            if (occupant) {
                cOrderUnit* view = static_cast<cOrderUnit*>(static_cast<cReflect*>(occupant));      // the unit as an order unit
                void* queue = view->mMessages;
                msgQueueDispatch(queue, msg, getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId));
            }
        }
    }
    return true;
}

bool cBuildingControlOrder::canLeave() {
    bool result = false;
    if (mElapsedTime >= 1.5f) {
        cPlayerController* controller = mpOwner->mpController;
        bool targeted = false;
        if (controller->mTimer.mpTarget && controller->mActive) {
            targeted = true;
        }
        if (!targeted) {
            result = true;
        }
    }
    return result;
}

void* cBuildingControlOrder::getClassId() {
    return &gBuildingControlOrderMsgClassId;
}

cBuildingControlOrder::~cBuildingControlOrder() {}

// the type id of the message class cIncomingProjectileMessage (the statics live with the sender)
template <class M> int msgTypeId();
template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the static initialiser registers the handler
cMsgClassId gBuildingControlOrderMsgClassId(&gPadControlOrderMsgClassId);
static cMsgNode<cBuildingControlOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gBuildingControlOrderMsgClassId, &cBuildingControlOrder::onIncomingProjectileMessage);
