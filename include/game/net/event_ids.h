// Event type ids. Each event class numbers itself on first use from one global counter; the guard and id are
// the function-local statics of an inline function, shared between the units that instantiate it (the first
// instantiation owns them). One pair per class.
#ifndef GAME_NET_EVENT_IDS_H
#define GAME_NET_EVENT_IDS_H

#include "game/gtypes.h"

extern int gNetTypeCounter;             // the counter (msgQueue)

extern s8 gOrderMessageTypeIdGuard;
extern s32 gOrderMessageTypeId;
extern s8 gFollowWaypointOrderMessageTypeIdGuard;
extern s32 gFollowWaypointOrderMessageTypeId;
extern s8 gLandOrderMessageTypeIdGuard;
extern s32 gLandOrderMessageTypeId;
extern s8 gUnitRevivedMessageTypeIdGuard;
extern s32 gUnitRevivedMessageTypeId;
extern s8 gControlTransferMessageTypeIdGuard;
extern s32 gControlTransferMessageTypeId;
extern s8 gWaitOrderMessageTypeIdGuard;
extern s32 gWaitOrderMessageTypeId;
extern s8 gPassengerLeftMessageTypeIdGuard;
extern s32 gPassengerLeftMessageTypeId;
extern s8 gCapturePointTakenMessageTypeIdGuard;
extern s32 gCapturePointTakenMessageTypeId;
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gProjectileDodgeMessageTypeIdGuard;
extern s32 gProjectileDodgeMessageTypeId;
extern s8 gAttackTargetOrderMessageTypeIdGuard;
extern s32 gAttackTargetOrderMessageTypeId;
extern s8 gFollowObjectOrderMessageTypeIdGuard;
extern s32 gFollowObjectOrderMessageTypeId;
extern s8 gEnterVehicleOrderMessageTypeIdGuard;
extern s32 gEnterVehicleOrderMessageTypeId;
extern s8 gGoToAreaOrderMessageTypeIdGuard;
extern s32 gGoToAreaOrderMessageTypeId;
extern s8 gBeachOrderMessageTypeIdGuard;
extern s32 gBeachOrderMessageTypeId;
extern s8 gEnterCapturePointOrderMessageTypeIdGuard;
extern s32 gEnterCapturePointOrderMessageTypeId;
extern s8 gUnloadPassengersOrderMessageTypeIdGuard;
extern s32 gUnloadPassengersOrderMessageTypeId;
extern s8 gGuardPositionOrderMessageTypeIdGuard;
extern s32 gGuardPositionOrderMessageTypeId;
extern s8 gStopAndGuardOrderMessageTypeIdGuard;
extern s32 gStopAndGuardOrderMessageTypeId;
extern s8 gBraceOrderMessageTypeIdGuard;
extern s32 gBraceOrderMessageTypeId;
extern s8 gCowerOrderMessageTypeIdGuard;
extern s32 gCowerOrderMessageTypeId;
extern s8 gIdleOrderMessageTypeIdGuard;
extern s32 gIdleOrderMessageTypeId;
extern s8 gCarrierAttackOrderMessageTypeIdGuard;
extern s32 gCarrierAttackOrderMessageTypeId;
extern s8 gBoardRequestMessageTypeIdGuard;
extern s32 gBoardRequestMessageTypeId;
extern s8 gRunOverWarningMessageTypeIdGuard;
extern s32 gRunOverWarningMessageTypeId;
extern s8 gAerialManoeuvreOrderMessageTypeIdGuard;
extern s32 gAerialManoeuvreOrderMessageTypeId;
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
extern s8 gPassengerEnteredMessageTypeIdGuard;
extern s32 gPassengerEnteredMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;
extern s8 gFollowLeaderOrderMessageTypeIdGuard;
extern s32 gFollowLeaderOrderMessageTypeId;
extern s8 gVictoryDanceOrderMessageTypeIdGuard;
extern s32 gVictoryDanceOrderMessageTypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;

inline s32 getEventTypeId(s8& initialised, s32& id) {
    if (!initialised) {
        initialised = 1;
        id = ++gNetTypeCounter;
    }
    return id;
}

#endif
