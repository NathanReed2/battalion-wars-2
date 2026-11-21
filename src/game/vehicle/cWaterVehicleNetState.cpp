// the water vehicle network state
#include "game/cMovingUnit.h"
#include "game/net/cGame.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleNetState.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/cTroop.h"

void cWaterVehicleNetState::sendState() {
    cNetWaterVehicleStateMessage message;
    unitStateFillMessage(this, &message);
    cWaterVehicle* vehicle = static_cast<cWaterVehicle*>(mpOwner);
    message.mbDive = vehicle->mDiveFlag;
    message.mbBeached = vehicle->mbBeached;
    if (gGame.mIsNetworkGame) {
        cNetObjectTable* queue = gGame.mpSession->mpMessages;
        msgQueueDispatch(queue, &message, cNetWaterVehicleStateMessage::typeId());
    }
}

cWaterVehicleNetState::~cWaterVehicleNetState() {
}
