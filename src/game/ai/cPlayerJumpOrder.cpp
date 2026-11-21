// cPlayerJumpOrder: the jump order cJumpOrder with its own update, and its message handler list.
#include "game/cObject.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/event_ids.h"
#include "game/net/net6_calls.h"
#include "game/cUnitCarrier.h"
#include "game/cUnit.h"
#include "game/cPhysicsObject.h"
#include "game/cAnimatedModel.h"
#include "game/cCapturePoint.h"
#include "game/cSeatList.h"
#include "game/cCharacterMovementController.h"
#include "game/cWorld.h"
#include "game/kuju_ps.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cPlayerController.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cOccupyCapturePointOrder.h"
#include "game/net/cOccupyCarrierOrder.h"

extern s8 gOutOfBoundsMessageTypeIdGuard;                         // type id of the message cOutOfBoundsMessage (the statics live with the sender)
extern s32 gOutOfBoundsMessageTypeId;
f32 gSidewaysInputScale = 3.0f;                        // the sideways input's scale
f32 gForwardInputScale = 8.0f;                        // the forward input's scale
extern f32 gFrameRate;                        // the frame rate

// the query of the big update: the two units to leave out and the carrier found
struct sCarrierQuery {
  cOrderUnit* mpUnit;
  cOrderUnit* mpOther;
  cOrderUnit* mpFound;
};

// the type id of the message class cOutOfBoundsMessage
template <class M> int msgTypeId();
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cPlayerJumpOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) {
    return onMsgA(msg);
}

extern "C" bool carrierQueryStoreCarrierWithSeat(sVector4* sphere, void* user) {
    sCarrierQuery* query = static_cast<sCarrierQuery*>(user);
    cPhysicsObject* object = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50)->mpOwner;   // the query passes &shape->mSphere
    cOrderUnit* view = reinterpret_cast<cOrderUnit*>(object);
    if (view != query->mpUnit && view != query->mpOther && view->isKindOf(&cUnitCarrier::sClass) && objectIsLive(reinterpret_cast<cObject*>(view))) {
        if (object->mTeam == query->mpUnit->getArmy() || ((object->mFlags2EC & 0x100000) && !view->isManned())) {
            if (view->getSeats()->getBoardingSeat(query->mpUnit) != -1) {
                query->mpFound = view;
                return false;
            }
        }
    }
    return true;
}

// a player's unit boarding: the base update without a pad; else it looks for a carrier with a seat for the unit
// around it (carrierQueryStoreCarrierWithSeat), steers by the pad (sideways, forward and the turn, a tenth of the input over
// nine tenths of the last direction), and gets in once controllerHasBoardDelayElapsed allows it: a carrier of its army (or a neutral one that
// isManned refuses not), not a capture point it cannot take, not full, that accepts the unit (takeAboard): a cOccupyCapturePointOrder (a
// capture point) or cOccupyCarrierOrder order replaces the actions; otherwise the base update runs
bool cPlayerJumpOrder::update(f32 dt) {
    cPlayerController* pad = mpOwner->mpController;
    if (!pad) {
        return cJumpOrder::update(dt);
    }
    cCharacterMovementController* controller = mpOwner->getMoveController();
    sCarrierQuery query;
    sVector4 sphere;
    cOrderUnit* other = reinterpret_cast<cOrderUnit*>(mpOther);
    query.mpUnit = mpOwner;
    query.mpOther = other;
    query.mpFound = 0;
    cAnimatedModel* model = mpOwner->mpModel;
    sphere.x = model->mWorldEntry[0];
    sphere.y = model->mWorldEntry[1];
    sphere.z = model->mWorldEntry[2];
    sphere.w = model->mBoundingRadius;
    sphere.w *= 1.25f;
    worldQuerySphere(gWorld, &sphere, 0x21C23, carrierQueryStoreCarrierWithSeat, &query, 3);
    cOrderUnit* carrier = query.mpFound;
    if (pad) {
        f32 down = pad->mbDownDisabled ? 0.0f : pad->mInputDown;
        f32 up = pad->mbUpDisabled ? 0.0f : pad->mInputUp;
        f32 forward = up - down;
        f32 turnLeft = pad->mbTurnLeftDisabled ? 0.0f : pad->mInputTurnLeft;
        f32 turnRight = pad->mbTurnRightDisabled ? 0.0f : pad->mInputTurnRight;
        f32 turn = 0.05f * (turnRight - turnLeft);
        f32 left = pad->mbLeftDisabled ? 0.0f : pad->mInputLeft;
        f32 right = pad->mbRightDisabled ? 0.0f : pad->mInputRight;
        f32 sideways = right - left;
        f32 rate = turn * gFrameRate;
        sVector4 input;
        input.x = sideways * gSidewaysInputScale;
        input.y = 0.0f;
        input.z = forward * gForwardInputScale;
        input.w = 0.0f;
        sVector4 world;
        psXformDir3(&world, &input, &mpOwner->mRight);
        world.w = input.w;
        sVector4 last = controller->mDesiredVelocity;
        sVector4 blended = psAdd3(psScale4ZwOwn(world, 0.1f), psScale4(last, 0.9f));
        psCopyVec4Pairs(world, &blended);
        characterControllerSetVelocityAndTurn(controller, &world, rate);
    }
    bool untakeable = false;
    if (carrier && carrier->isKindOf(&cCapturePoint::sClass) &&
        !capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(carrier))) {
        untakeable = true;
    }
    bool allowed = true;
    if (gGame.mIsNetworkGame && carrier) {
        allowed = false;
        if (!carrier->mRemote) {
            allowed = true;
        } else if (!mNotified) {
            mNotified = 1;
            gGame.mpSession->mpMessages->sendLocalControlRequest(static_cast<cNetObject*>(static_cast<cReflect*>(carrier)));
        }
    }
    if (carrier && allowed && pad && controllerHasBoardDelayElapsed(pad) &&
        (mpOwner->mArmy == carrier->mArmy ||
         ((reinterpret_cast<cPhysicsObject*>(carrier)->mFlags2EC & 0x100000) && !carrier->isManned())) &&
        !untakeable) {
        if (carrier->getSeats()->isFull()) {
            return cJumpOrder::update(dt);
        }
        controller->endJump(0);
        if (carrier->getSeats()->takeAboard(reinterpret_cast<cUnit*>(mpOwner))) {
            cOrder* order;
            if (carrier->isKindOf(&cCapturePoint::sClass)) {
                order = new cOccupyCapturePointOrder(mpOwner, carrier);
            } else {
                order = new cOccupyCarrierOrder(mpOwner, carrier);
            }
            actionStackPopAll(mpActions, mpActions);
            actionStackPushAction(mpActions, order);
            if (gGame.mIsNetworkGame) {
                gGame.mpSession->mpMessages->sendSlotRequestForUnit(static_cast<cNetObject*>(static_cast<cReflect*>(mpOwner)),
                                                              static_cast<cNetObject*>(static_cast<cReflect*>(carrier)),
                                                              mpOwner->mSeatIndex);
            }
            return false;
        }
    }
    return cJumpOrder::update(dt);
}

void* cPlayerJumpOrder::getClassId() {
    return &gPlayerJumpOrderMsgClassId;
}

// the base destructor is empty: inline here, so the derived destructor calls the order base's directly
inline cJumpOrder::~cJumpOrder() {}

cPlayerJumpOrder::~cPlayerJumpOrder() {}

// the static initialiser registers the handler
cMsgClassId gPlayerJumpOrderMsgClassId(&gJumpOrderMsgClassId);
static cMsgNode<cPlayerJumpOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gPlayerJumpOrderMsgClassId, &cPlayerJumpOrder::onOutOfBoundsMessage);
