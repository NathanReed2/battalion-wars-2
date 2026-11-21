// The player table of the net game: the net object of each player, by the player's slot.
// The constructor fills the slots with empty records.
#ifndef GAME_CNETPLAYERUNITS_H
#define GAME_CNETPLAYERUNITS_H

#include "game/gtypes.h"
#include "game/net/cNetPlayerUnitMessage.h"

class cNetObject;
class cNetMessageDispatcher;
#include "game/net/sNetTime.h"

class cNetCarrierReviveMessage;
class cNetCoopMarkerAnswerMessageBase;
class cNetCoopMarkerClearMessageBase;
class cNetCoopMarkerPlaceMessageBase;
class cNetCoopMarkerPositionMessageBase;
class cNetCutsceneSkipMessageBase;
class cNetDamageBatchMessage;
class cNetDamageMessageBase;
class cNetDestroyableKillMessageBase;
class cNetInstallationArmyMessage;
class cNetKillBonusMessage;
class cNetLobbyEventMessage;
class cNetLobbyLeaveMessage;
class cNetLobbyPlayerInfoMessage;
class cNetLobbyStateMessage;
class cNetLocalControlGrantMessage;
class cNetLocalControlRequestMessage;
class cNetMissionCompleteMessageBase;
class cNetPickupDropMessageBase;
class cNetPickupRemoveMessageBase;
class cNetPlayerUnitMessage;
class cNetProjectileShotMessageBase;
class cNetScatterShotMessageBase;
class cNetSkillMessageBase;
class cNetSkirmishScoreMessageBase;
class cNetSlotOccupantMessageBase;
class cNetSlotRequestMessageBase;
class cNetSlotVacateMessageBase;
class cNetThrowUnitMessageBase;
class cNetTimerSyncMessage;
class cNetUnitDeactivateMessage;
class cNetUnitKilledMessage;
class cNetUnitReviveMessage;
class cNetUnitSpawnMessage;
class cNetVariableBoolMessage;
class cNetVariableNumberMessage;

class cNetPlayerUnits {
public:
    cNetPlayerUnits(cNetMessageDispatcher* knet);
    void update(const sNetTime& now);               // tells the other players which unit the local player controls
    void setSlot(int sender, cNetPlayerUnitMessage msg);     // stores the message in the sender's slot
    int isPlayerObject(cNetObject* object);
    int findSlot(cNetObject* object);               // slot of the object, -1 if none
    cNetObject* getSlotObject(int slot);

    void sendCutsceneSkipState(u32 value);
    void sendCutsceneSkipRequest();                    // value 0, packet mode 2
    void sendCoopMarkerClear();
    void sendCoopMarkerPlace(const cNetObject* object);
    void sendCoopMarkerAnswer(u8 value);

  cNetMessageDispatcher* mpKnet;                   // handed to the packet writer
  cNetPlayerUnitMessage mSlots[4];              // flag and object id (0xFF = none)
  cNetPlayerUnitMessage mLocal;                 // the record last sent: flag and object id
  u32 mRepeatCount;                    // resends of mLocal; stretches the interval
  s32 mLastSendTime;                   // KNET time of the last send
};

void forwardLobbyLeaveMessage(u32 tick, int sender, const cNetLobbyLeaveMessage& msg);
void forwardLobbyPlayerInfoMessage(u32 tick, int sender, const cNetLobbyPlayerInfoMessage& msg);
void forwardLobbyEventMessage(u32 tick, int sender, const cNetLobbyEventMessage& msg);
void forwardLobbyMessage(u32 tick, int sender, const cNetLobbyStateMessage& msg);
void receiveVariableNumberMessage(u32 tick, int sender, const cNetVariableNumberMessage& received);
void receiveVariableBoolMessage(u32 tick, int sender, const cNetVariableBoolMessage& received);
void receiveTimerSyncMessage(u32 tick, int sender, const cNetTimerSyncMessage& received);
void receiveInstallationArmyMessage(u32 tick, int sender, const cNetInstallationArmyMessage& msg);
void receiveCarrierReviveMessage(u32 tick, int sender, const cNetCarrierReviveMessage& msg);
void receiveLocalControlGrantMessage(u32 tick, int sender, const cNetLocalControlGrantMessage& msg);
void receiveLocalControlRequestMessage(u32 tick, int sender, const cNetLocalControlRequestMessage& msg);
void receiveUnitReviveMessage(u32 tick, int sender, const cNetUnitReviveMessage& msg);
void receiveUnitDeactivateMessage(u32 tick, int sender, const cNetUnitDeactivateMessage& msg);
void receiveUnitSpawnMessage(u32 tick, int sender, const cNetUnitSpawnMessage& msg);
void receiveKillBonusMessage(u32 tick, int sender, const cNetKillBonusMessage& msg);
void receiveCoopMarkerAnswerMessage(u32 tick, int sender, const cNetCoopMarkerAnswerMessageBase& received);
void receiveCoopMarkerPositionMessage(u32 tick, int sender, const cNetCoopMarkerPositionMessageBase& received);
void receiveCoopMarkerPlaceMessage(u32 tick, int sender, const cNetCoopMarkerPlaceMessageBase& received);
void receiveCoopMarkerClearMessage(u32 tick, int sender, const cNetCoopMarkerClearMessageBase& received);
void receiveThrowUnitMessage(u32 tick, int sender, const cNetThrowUnitMessageBase& received);
void receiveCutsceneSkipMessage(u32 tick, int sender, const cNetCutsceneSkipMessageBase& received);
void receiveSlotVacateMessage(u32 tick, int sender, const cNetSlotVacateMessageBase& received);
void receiveSlotVacateForCover(u32 tick, int sender, const cNetSlotVacateMessageBase& received);
void receiveSlotVacateForUnit(u32 tick, int sender, const cNetSlotVacateMessageBase& received);
void receiveSlotOccupantMessage(u32 tick, int sender, const cNetSlotOccupantMessageBase& received);
void receiveSlotOccupantForCover(u32 tick, int sender, const cNetSlotOccupantMessageBase& received);
void receiveSlotOccupantForUnit(u32 tick, int sender, const cNetSlotOccupantMessageBase& received);
void receiveSlotRequestMessage(u32 tick, int sender, const cNetSlotRequestMessageBase& received);
void receiveSlotRequestForCover(u32 tick, int sender, const cNetSlotRequestMessageBase& received);
void receiveSlotRequestForUnit(u32 tick, int sender, const cNetSlotRequestMessageBase& received);
void receiveSkillMessage(u32 tick, int sender, const cNetSkillMessageBase& received);
void receiveSkirmishScoreMessage(u32 tick, int sender, const cNetSkirmishScoreMessageBase& received);
void receiveMissionCompleteMessage(u32 tick, int sender, const cNetMissionCompleteMessageBase& received);
void receiveDestroyableKillMessage(u32 tick, int sender, const cNetDestroyableKillMessageBase& received);
void receivePickupRemoveMessage(u32 tick, int sender, const cNetPickupRemoveMessageBase& received);
void receivePickupDropMessage(u32 tick, int sender, const cNetPickupDropMessageBase& received);
void receiveScatterShotMessage(u32 tick, int sender, const cNetScatterShotMessageBase& received);
void receiveProjectileShotMessage(u32 tick, int sender, const cNetProjectileShotMessageBase& received);
void receiveDamageMessage(u32 tick, int sender, const cNetDamageMessageBase& received);
void receivePlayerUnitMessage(u32 tick, int sender, const cNetPlayerUnitMessage& msg);
void receiveDamageBatchMessage(u32 tick, int sender, const cNetDamageBatchMessage& received);
void receiveUnitKilledMessage(u32 tick, int sender, const cNetUnitKilledMessage& msg);

void sendNetVariableNumber(int id, const char* name, f64 value);
void sendNetVariableBool(int id, const char* name, bool flag);

#endif
