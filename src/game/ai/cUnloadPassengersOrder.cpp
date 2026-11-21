// cUnloadPassengersOrder: a short behaviour of a unit that calls the unit's slot 0x5D0 once, and its (empty) handler list.
#include "game/net/cUnloadPassengersOrder.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/event_calls.h"
#include "game/cCapturePoint.h"
#include "game/cBuildingImp.h"
#include "game/cCharacterMovementController.h"

cUnloadPassengersOrder::cUnloadPassengersOrder(cOrderUnit* owner, u8 flagA, u8 flagB) : cOrder(owner, 0, 0) {
    mFlagA = flagA;
    mFlagB = flagB;
    if (mpOwner->isKindOf(&cCapturePoint::sClass)) {
        mFlagA = 1;
    }
}

bool cUnloadPassengersOrder::update(f32) {
    if (mFlags == 0) {
        if (!mpOwner->isKindOf(&cBuildingImp::sClass) && unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
            mpOwner->getMoveController()->stop();
        }
        mFlags = 1;
    }
    if (mFlags == 1) {
        mpOwner->unloadPassengers(mFlagA, mFlagB);
        mFlags = 2;
        if (mFlagA == 0) {
            return true;
        }
    }
    return false;
}

int cUnloadPassengersOrder::getMarkerState() const {
    return 0xB;
}

void* cUnloadPassengersOrder::getClassId() {
    return &gUnloadPassengersOrderMsgClassId;
}

int cUnloadPassengersOrder::getOrderType() const {
    return 0;
}

int cUnloadPassengersOrder::getLinkGroup() {
    return 0;
}

cUnloadPassengersOrder::~cUnloadPassengersOrder() {}

// the static initialiser
cMsgClassId gUnloadPassengersOrderMsgClassId(&gOrderMsgClassId);
