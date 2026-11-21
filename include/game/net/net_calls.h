// Calls from the network code into other game systems.
// The network library calls (DWC, SO, GameSpy) are in sdk_calls.h.
#ifndef GAME_NET_NET_CALLS_H
#define GAME_NET_NET_CALLS_H

#include "game/net/mp_wrappers.h"
#include "game/gtypes.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/net/cNetPingTracker.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetPlatform.h"
#include "game/net/cSaveData.h"
#include "game/net/cNandQueue.h"
#include "game/net/cMpLevelStats.h"
#include "game/net/cWiiProfile.h"
#include "game/sHeapArena.h"
#include <stdio.h>
#include <string.h>

class cNetObjectMessage;
struct cLevelDescription;
class cNetCoopMarkerAnswerMessage;
class cNetCoopMarkerPositionMessage;
class cNetCoopMarkerPlaceMessage;
class cNetCoopMarkerClearMessage;
class cNetThrowUnitMessage;
class cNetCutsceneSkipMessage;
class cNetSlotVacateMessage;
class cNetSlotOccupantMessage;
class cNetSlotRequestMessage;
class cNetSkillMessage;
class cNetSkirmishScoreMessage;
class cNetMissionCompleteMessage;
class cNetDestroyableKillMessage;
class cNetPickupRemoveMessage;
class cNetPickupDropMessage;
class cNetScatterShotMessage;
class cNetProjectileShotMessage;
class cNetDamageMessage;
class cNetBuildingStateMessage;
class cNetAirVehicleStateMessage;
class cNetWaterVehicleStateMessage;
class cNetGroundVehicleStateMessage;
class cNetCharacterStateMessage;
class cNetPathingMessage;
class cNetAirVehicleMotionMessage;
class cNetMotionMessage;
class cNetPlayerUnitMessage;
class cNetDamageBatchMessage;
class cNetUnitKilledMessage;

extern "C" {
void* levelsGetMissions(void* object);                                                 // the level's missions member
}

#endif
