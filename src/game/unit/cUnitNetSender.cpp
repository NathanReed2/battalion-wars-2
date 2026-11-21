// the unit network state sender
#include "game/cMovementController.h"
#include "game/cReflectionManager.h"
#include "game/net/cGame.h"
#include "game/cWaterVehicleNetState.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/cWeaponTable.h"
#include "game/cCapturePoint.h"

extern "C" {
void* unitGetWeapons(cUnit* unit);
}

cUnitNetSender::cUnitNetSender(cUnit* owner) {
    mpOwner = owner;
    mLastSendTimeMs[0] = 0;
    mLastSendTimeMs[1] = 0;
    mLastSendTimeMs[2] = 0;
    mValueKind = 0;
    mFloatValue = 0.0f;
    mObjectId = gNoObject[0];
    mbFiredThisFrame = 0;
}

// the state names an object
extern "C" void stateSetObject(cUnitNetSender* state, const cObjectId* object) {
    state->mValueKind = 1;
    state->mFloatValue = 0.0f;
    state->mObjectId = object->mValue;
}

// the state is a float
extern "C" void stateSetFloat(cUnitNetSender* state, f32 value) {
    state->mValueKind = 2;
    state->mFloatValue = value;
    state->mObjectId = gNoObject[0];
}

extern "C" void stateSetNone(cUnitNetSender* state) {
    state->mValueKind = 0;
    state->mFloatValue = 0.0f;
    state->mObjectId = gNoObject[0];
}

// The state object's vtable as calls it (cUnitNetSender declares slots 3, 5 and 7 without the arguments the call passes: merge item)
class sStateView {
public:
    virtual ~sStateView() {}
    virtual void fillMotionMessage() {}
    virtual f32 getMotionSendInterval();
    virtual f32 getStateSendInterval(int arg);
    virtual int getMotionMessageKind();
    virtual void sendMotion(int arg);
    virtual void fillStateMessage();
    virtual void sendState();
};

// every getMotionSendInterval() seconds (when arg is 0) sendMotion and every getStateSendInterval(arg) seconds sendState send it on; only for a unit
// carried by nothing or by a capture point
extern "C" void stateSendOnTimer(cUnitNetSender* state, int arg) {
    sStateView* view = reinterpret_cast<sStateView*>(state);
    int now;
    cObjectId carrier;
    carrier.mValue = state->mpOwner->mContainerId;
    cObjectHeader* header = cReflectionManager::get().findObject(carrier);
    cWorldObject* object = header ? static_cast<cWorldObject*>(header) : 0;
    if (!object || object->isKindOf(&cCapturePoint::sClass)) {
        getTimeMs(&now);
        if (arg == 0) {
            if (0.001f * (f32)(int)(now - state->mLastSendTimeMs[0]) > view->getMotionSendInterval()) {
                view->sendMotion(view->getMotionMessageKind());
                state->mLastSendTimeMs[0] = now;
            }
        }
        if (0.001f * (f32)(int)(now - state->mLastSendTimeMs[2]) > view->getStateSendInterval(arg)) {
            view->sendState();
            state->mLastSendTimeMs[2] = now;
        }
    }
}

void cUnitNetSender::sendExtraState() {
}

f32 cUnitNetSender::getMotionSendInterval() {
    return 0.083333336f;
}

f32 cUnitNetSender::getStateSendInterval(int) {
    return 0.33333334f;
}

int cUnitNetSender::getSendPriority() {
    return 0;
}

// puts a message on the network queue of a network game
extern "C" void netQueueMessageIfNetworkGame(void*, cNetProjectileShotMessage* message) {
    cGame* game = &gGame;
    if (game->mIsNetworkGame) {
        cNetObjectTable* queue = game->mpSession->mpMessages;
        msgQueueDispatch(queue, message, cNetProjectileShotMessage::typeId());
    }
}

extern "C" void stateFillMessageBytes(cUnitNetSender* state, sNetByteList* bytes) {
    weaponTableWriteSlotTargetIds(static_cast<cWeaponTable*>(unitGetWeapons(state->mpOwner)), bytes);
}
