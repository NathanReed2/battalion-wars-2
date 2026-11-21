// cUnoccupiedAirVehicleOrder, the air-vehicle form of the building order cUnoccupiedOrder: its per-frame update keeps it above the ground.
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/net/cAirVehicleControlOrder.h"
#include "game/cUnoccupiedAirVehicleOrder.h"
#include "game/net/cCapturePointOrder.h"
#include "game/cAirVehicle.h"
#include "game/cBuildingImp.h"
#include "game/cBuilding.h"
#include "game/cCapturePoint.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWorld.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/sSeatArray.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/cMsgNode.h"
#include "game/net/event_ids.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cActionStack.h"
#include "game/cWorldObject.h"
#include "game/cWorldQuadtree.h"

cUnoccupiedAirVehicleOrder::cUnoccupiedAirVehicleOrder(cOrderUnit* unit) : cUnoccupiedOrder(unit), mFirstFrame(1) {}

bool cUnoccupiedAirVehicleOrder::update(f32 time) {
    if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
        f32 height = objectProbeGroundHeight(reinterpret_cast<cWorldObject*>(mpOwner));
        if (mpOwner->mPosition.y < height) {
            mpOwner->mPosition.y = height;
            worldPlaceModel(gWorld, mpOwner->mpModel, &mpOwner->mRight, 1);
        }
    }
    if (mFirstFrame) {
        sAirMovementControl* state = mpOwner->getAirController();
        state->mFlightState = 9;
        mFirstFrame = 0;
    }
    return cUnoccupiedOrder::update(time);
}

inline cUnoccupiedAirVehicleOrder::~cUnoccupiedAirVehicleOrder() {}
