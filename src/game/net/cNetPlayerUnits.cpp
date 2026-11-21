// KNET message receivers for the lobby and the networked game objects, and the player units (cNetPlayerUnits).
// Each receiver is the handler of one entry of the session's message table: (time, sender, message).
#include "game/cObject.h"
#include "game/net/cBitStream.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetMessage.h"
#include "game/net/cNetObject.h"
// the message classes the table relays, in the table header's order (it only forward-declares the throw and pathing
// messages, so a file that includes it does not parse their type ids)
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/sNetVec3.h"
#include "game/net/sNetVec4.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetRelayHandler.h"
#include "game/net/cMsgClassId.h"
#include "game/net/cNetLobby.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/cProfileCounter.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cGame.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cCoverObject.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cDespawnMessage.h"
#include "game/net/cNetTypeSlot.h"
#include "game/cStrategicInstallation.h"
#include "game/net/cNetTarget.h"
#include "game/cDamagedMessage.h"
#include "game/net/cSpawnMessage.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/cReflectionManager.h"
#include "game/cCapturePoint.h"
#include "game/cTroop.h"
#include "game/cUnitCarrier.h"
#include "game/net/net6_calls.h"
#include "game/cDestroyableObject.h"
#include "game/cCutsceneSkip.h"
#include "game/kuju_ps.h"
#include "game/cPickup.h"
#include "game/mpScript.h"
#include "game/scriptBindings.h"

// Lobby messages: copied and handed to the lobby (the lobby methods take the message by value).
void forwardLobbyMessage(u32 tick, int sender, const cNetLobbyStateMessage& msg)
{
    cNetLobbyStateMessage copy(msg);
    gGame.mpSession->mpLobby->onStateMessage(sender, copy);
}

void forwardLobbyEventMessage(u32 tick, int sender, const cNetLobbyEventMessage& msg)
{
    cNetLobbyEventMessage copy(msg);
    gGame.mpSession->mpLobby->onMessage(sender, copy);
}

void forwardLobbyPlayerInfoMessage(u32 tick, int sender, const cNetLobbyPlayerInfoMessage& msg)
{
    cNetLobbyPlayerInfoMessage copy(msg);
    gGame.mpSession->mpLobby->onPlayerInfoMessage(sender, copy);
}

void forwardLobbyLeaveMessage(u32 tick, int sender, const cNetLobbyLeaveMessage& msg)
{
    cNetLobbyLeaveMessage copy(msg);
    gGame.mpSession->mpLobby->onRemoteQuit(sender, copy);
}

// Object messages that are only taken when newer than the last one of their type for that object (time stamp table).
// The received message is the second base of the concrete class; the type id is taken from the table on first use.

#define RECEIVE_NEWER(Name, Class, Interface)                                                       \
    void Name(u32 tick, int sender, const Interface& received)                                      \
    {                                                                                               \
        if (!gGame.mpSession->mpLobby->isPostGame())                                                \
            return;                                                                                 \
        Class msg(static_cast<const Class&>(received));                                             \
        cNetObjectTable* table = gGame.mpSession->mpMessages;                                          \
        static u8 sNetTypeId = 0xFF;                                                                \
        if (sNetTypeId == 0xFF)                                                                     \
            sNetTypeId = table->mNextTypeId++;                                                      \
        cNetObject* object = table->getObject(msg.mObjectId);                                       \
        if (object && tick > table->mLastTime[sNetTypeId][msg.mObjectId]) {                         \
            table->mLastTime[sNetTypeId][msg.mObjectId] = tick;                                     \
            msg.dispatch(&object->mQueue);                                                          \
        }                                                                                           \
    }

RECEIVE_NEWER(receiveMotionMessage, cNetMotionMessage, cNetMotionMessageBase)
RECEIVE_NEWER(receiveAirVehicleMotionMessage, cNetAirVehicleMotionMessage, cNetAirVehicleMotionMessageBase)
RECEIVE_NEWER(receivePathingMessage, cNetPathingMessage, cNetPathingMessageBase)
RECEIVE_NEWER(receiveCharacterStateMessage, cNetCharacterStateMessage, cNetCharacterStateMessageBase)
RECEIVE_NEWER(receiveGroundVehicleStateMessage, cNetGroundVehicleStateMessage, cNetGroundVehicleStateMessageBase)
RECEIVE_NEWER(receiveWaterVehicleStateMessage, cNetWaterVehicleStateMessage, cNetWaterVehicleStateMessageBase)
RECEIVE_NEWER(receiveAirVehicleStateMessage, cNetAirVehicleStateMessage, cNetAirVehicleStateMessageBase)
RECEIVE_NEWER(receiveBuildingStateMessage, cNetBuildingStateMessage, cNetBuildingStateMessageBase)

void receiveUnitKilledMessage(u32 tick, int sender, const cNetUnitKilledMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveDamageMessage(u32 tick, int sender, const cNetDamageMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetDamageMessage msg(static_cast<const cNetDamageMessage&>(received));
    cNetObject* object = gGame.mpSession->mpMessages->getObject(msg.mObjectId);
    if (object)
        msg.dispatch(&object->mQueue);
}

void receiveProjectileShotMessage(u32 tick, int sender, const cNetProjectileShotMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, cNetProjectileShotMessage(static_cast<const cNetProjectileShotMessage&>(received))); // a copy
}

void receiveScatterShotMessage(u32 tick, int sender, const cNetScatterShotMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, cNetScatterShotMessage(static_cast<const cNetScatterShotMessage&>(received))); // a copy
}

void receivePickupDropMessage(u32 tick, int sender, const cNetPickupDropMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetPickupDropMessage msg(static_cast<const cNetPickupDropMessage&>(received));
    pickupSpawnRemoteDrop(msg.mObjectId, msg.mBaseIndex, &msg.mPosition, &msg.mVelocity, msg.mbAirDrop);
}

void receivePickupRemoveMessage(u32 tick, int sender, const cNetPickupRemoveMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    pickupOnRemoteTaken(static_cast<const cNetPickupRemoveMessage&>(received).mObjectId);
}

void receiveDestroyableKillMessage(u32 tick, int sender, const cNetDestroyableKillMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    destroyableKillByIndex(static_cast<const cNetDestroyableKillMessage&>(received).mIndex);
}

void receiveMissionCompleteMessage(u32 tick, int sender, const cNetMissionCompleteMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    u32 player = static_cast<const cNetMissionCompleteMessage&>(received).mPlayer;
    u32 flag = static_cast<const cNetMissionCompleteMessage&>(received).mbWon;
    u32 value = static_cast<const cNetMissionCompleteMessage&>(received).mReasonForDefeat;
    gMissionWon[player] = flag; // player byte of the message, no bound check
    if ((u8)gGame.mpSession->getLocalPlayer() == player) {
        gMissionComplete = 1;
        if (flag) {
            gSaveData.mStatus = (gSaveData.mStatus & 0xF0000000) | 0x8000;
        } else {
            gSaveData.mStatus = (gSaveData.mStatus & 0xF0000000) | 0x4000;
            if (value != 0xFFFF)
                gSaveData.mReasonForDefeat = value;
        }
    }
}

void receiveSkirmishScoreMessage(u32 tick, int sender, const cNetSkirmishScoreMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetSkirmishScoreMessage msg(static_cast<const cNetSkirmishScoreMessage&>(received));
    for (int i = 0; i < 7; i++) {
        gMissionData->mScores[(u32)i].mCur[3] = msg.mScores[i];
        gMissionData->mKills[(u32)i].mType[0].mCur[1] = msg.mKills[i][0];
        gMissionData->mKills[(u32)i].mType[1].mCur[1] = msg.mKills[i][1];
        gMissionData->mKills[(u32)i].mType[2].mCur[1] = msg.mKills[i][2];
        gMissionData->mKills[(u32)i].mType[3].mCur[1] = msg.mKills[i][3];
    }
    gMissionData->publish();
    gMissionData->mbScoreLocked = 1;
}

void receiveSkillMessage(u32 tick, int sender, const cNetSkillMessageBase& received)
{
    cNetSkillMessage msg(static_cast<const cNetSkillMessage&>(received));
    mpSetOpponentSkill(msg.mSkill, msg.mSkillUncertainty);
}

void receiveSlotRequestMessage(u32 tick, int sender, const cNetSlotRequestMessageBase& received)
{
    if (static_cast<const cNetSlotRequestMessage&>(received).mbHolderIsObject)
        receiveSlotRequestForUnit(tick, sender, received);
    else
        receiveSlotRequestForCover(tick, sender, received);
}

void receiveSlotRequestForCover(u32 tick, int sender, const cNetSlotRequestMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotRequestMessage& msg = static_cast<const cNetSlotRequestMessage&>(received);
    int objectId = msg.mObjectId;
    int slot = (u8)msg.mSlot;                                  // used unsigned here; elsewhere the field is sign-extended
    cCoverObject* group = gDestroyableObjectsById[msg.mHolderId];
    if (group && !group->mSlots[slot].mpObject)
        destroyableObjectOccupyCoverSlot(group, slot, gGame.mpSession->mpMessages->getObject(objectId));
}

void receiveSlotRequestForUnit(u32 tick, int sender, const cNetSlotRequestMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotRequestMessage& msg = static_cast<const cNetSlotRequestMessage&>(received);
    int objectId = msg.mObjectId;
    int id = msg.mHolderId;
    int slot = *(const u8*)&msg.mSlot;
    cNetObjectTable* objects = gGame.mpSession->mpMessages;
    cNetObject* holder = objects->getObject(id);
    if (!holder)
        return;
    cSeatList* part = holder->getPart3F4();
    if (!part)
        return;
    cNetObject* target;
    if (part->isSeatFree((s8)slot))
        target = objects->getObject(objectId);
    else
        target = reinterpret_cast<cNetObject*>(part->getSeatUnit((s8)slot));
    cNetSlotOccupantMessage reply;
    reply.mObjectId = target ? target->mNetId : 0xFF;
    reply.mHolderId = id;
    reply.mSlot = slot;
    reply.mbHolderIsObject = 1;
    cNetMessageDispatcher* knet = gGame.mpSession->mpPool;
    sNetMask mask = gGame.mpSession->mpPool->getTargets(0);
    knet->send1(static_cast<cNetSlotOccupantMessageBase*>(&reply), mask);
}

void receiveSlotOccupantMessage(u32 tick, int sender, const cNetSlotOccupantMessageBase& received)
{
    if (static_cast<const cNetSlotOccupantMessage&>(received).mbHolderIsObject)
        receiveSlotOccupantForUnit(tick, sender, received);
    else
        receiveSlotOccupantForCover(tick, sender, received);
}

void receiveSlotOccupantForCover(u32 tick, int sender, const cNetSlotOccupantMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotOccupantMessage& msg = static_cast<const cNetSlotOccupantMessage&>(received);
    int objectId = msg.mObjectId;
    int slot = (u8)msg.mSlot;                                  // used unsigned here; elsewhere the field is sign-extended
    cCoverObject* group = gDestroyableObjectsById[msg.mHolderId];
    if (!group)
        return;
    cNetObject* object = gGame.mpSession->mpMessages->getObject(objectId);
    cNetObject* current = group->mSlots[slot].mpObject;
    if (object && !objectIsLive(reinterpret_cast<cObject*>(object)))
        return;
    if (current == object)
        return;
    if (current)
        destroyableObjectVacateCoverSlot(group, slot, current);
    if (object && object->mRemote)
        destroyableObjectOccupyCoverSlot(group, slot, object);
}

void receiveSlotOccupantForUnit(u32 tick, int sender, const cNetSlotOccupantMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotOccupantMessage& msg = static_cast<const cNetSlotOccupantMessage&>(received);
    int targetId = msg.mObjectId;
    int slot = (u8)msg.mSlot;                                  // used unsigned here; elsewhere the field is sign-extended
    cNetObjectTable* objects = gGame.mpSession->mpMessages;
    cNetObject* holder = objects->getObject(msg.mHolderId);
    if (!holder)
        return;
    cNetUnit* unit = static_cast<cNetUnit*>(holder->getPart3F4());
    if (!unit)
        return;
    cNetObject* target = objects->getObject(targetId);
    cNetObject* current = unit->seatListGetSeatUnit(slot);
    if (target && !objectIsLive(reinterpret_cast<cObject*>(target)) && unit->isKindOf(&cCapturePoint::sClass))
        return;
    if (current == target)
        return;
    if (current && !current->mRemote) {
        cExitCarrierMessage event(current->mForward);
        event.send(&current->mQueue);
        if (unit->mpOwner && unit->seatListGetSeatCount() == 1 && current->mOwner == unit->mpOwner->getArmy())
            unitTransferPlayer(unit, current, 1, 5, 1);
    }
    if (target && target->mRemote)
        unit->seatListPutInSeat(slot, target, unit->getSeatData());
}

void receiveSlotVacateMessage(u32 tick, int sender, const cNetSlotVacateMessageBase& received)
{
    if (static_cast<const cNetSlotVacateMessage&>(received).mbHolderIsObject)
        receiveSlotVacateForUnit(tick, sender, received);
    else
        receiveSlotVacateForCover(tick, sender, received);
}

void receiveSlotVacateForCover(u32 tick, int sender, const cNetSlotVacateMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotVacateMessage& msg = static_cast<const cNetSlotVacateMessage&>(received);
    int objectId = msg.mObjectId;
    int slot = (u8)msg.mSlot;                                  // used unsigned here; elsewhere the field is sign-extended
    int extra = msg.mbNotifyHolder;
    cCoverObject* group = gDestroyableObjectsById[msg.mHolderId];
    if (!group)
        return;
    gGame.mpSession->mpMessages->getObject(objectId);     // result unused
    cNetObject* current = group->mSlots[slot].mpObject;
    if (current && current->mRemote) {
        if (extra)
            group->part88().setNetworkFlag();
        destroyableObjectVacateCoverSlot(group, slot, current);
    }
}

void receiveSlotVacateForUnit(u32 tick, int sender, const cNetSlotVacateMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    const cNetSlotVacateMessage& msg = static_cast<const cNetSlotVacateMessage&>(received);
    int holderId = msg.mHolderId;
    int objectId = msg.mObjectId;
    int slot = *(const u8*)&msg.mSlot;
    int extra = msg.mbNotifyHolder;
    cNetObjectTable* objects = gGame.mpSession->mpMessages;
    cNetUnit* unit = static_cast<cNetUnit*>(objects->getObject(holderId)->getPart3F4());
    objects->getObject(objectId);                               // result unused
    cNetObject* object = unit->seatListGetSeatUnit(slot);
    if (object && object->mRemote) {
        if (extra) {
            unit->part88().setNetworkFlag();
            object->part88().setNetworkFlag();
        }
        unit->seatListRemoveUnitFromSeat(slot);
    }
}

void receiveCutsceneSkipMessage(u32 tick, int sender, const cNetCutsceneSkipMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    u32 value = static_cast<const cNetCutsceneSkipMessage&>(received).mState;
    cNetGame* netGame = gGame.mpSession;
    if (gGame.isLocalPlayerFirst())
        gCutsceneSkip.markSkipped(cNetGame::mapPlayerToAid(netGame, sender));
    else
        gCutsceneSkip.receiveState(value);
}

void receiveThrowUnitMessage(u32 tick, int sender, const cNetThrowUnitMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, cNetThrowUnitMessage(static_cast<const cNetThrowUnitMessage&>(received)));
}

void receiveCoopMarkerClearMessage(u32 tick, int sender, const cNetCoopMarkerClearMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gCoopMarkers.clear(cNetGame::mapPlayerToAid(gGame.mpSession, sender));
}

void receiveCoopMarkerPlaceMessage(u32 tick, int sender, const cNetCoopMarkerPlaceMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    u8 objectId = static_cast<const cNetCoopMarkerPlaceMessage&>(received).mMarkedObjectId;
    cNetGame* netGame = gGame.mpSession;
    int player = cNetGame::mapPlayerToAid(netGame, sender);
    gCoopMarkers.place(player, netGame->mpMessages->getObject(objectId));
}

void receiveCoopMarkerPositionMessage(u32 tick, int sender, const cNetCoopMarkerPositionMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetCoopMarkerPositionMessage msg(static_cast<const cNetCoopMarkerPositionMessage&>(received));
    gCoopMarkers.placeAt(cNetGame::mapPlayerToAid(gGame.mpSession, sender), &msg.mPositionX);
}

void receiveCoopMarkerAnswerMessage(u32 tick, int sender, const cNetCoopMarkerAnswerMessageBase& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    int value = static_cast<const cNetCoopMarkerAnswerMessage&>(received).mbAgree;
    int player = cNetGame::mapPlayerToAid(gGame.mpSession, sender);
    gCoopMarkers.answer(player, value);
}

void receiveUnitSpawnMessage(u32 tick, int sender, const cNetUnitSpawnMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveUnitDeactivateMessage(u32 tick, int sender, const cNetUnitDeactivateMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveUnitReviveMessage(u32 tick, int sender, const cNetUnitReviveMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, cNetUnitReviveMessage(msg)); // a copy
}

void receiveCarrierReviveMessage(u32 tick, int sender, const cNetCarrierReviveMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, cNetCarrierReviveMessage(msg)); // a copy
}

void receiveInstallationArmyMessage(u32 tick, int sender, const cNetInstallationArmyMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveTimerSyncMessage(u32 tick, int sender, const cNetTimerSyncMessage& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    if (!gShowTimer)
        return;
    cNetTimerSyncMessage msg(received);
    setTimer(msg.mTime);
}

void receivePlayerUnitMessage(u32 tick, int sender, const cNetPlayerUnitMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpPlayerUnits->setSlot(sender, msg);
}

void sendNetVariableBool(int id, const char* name, bool flag)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetVariableBoolMessage msg;
    strlen(name); // result unused
    msg.mPlayer = id;
    strncpy(msg.mName, name, 0x20);
    msg.mbValue = flag;
    cNetMessageDispatcher* knet = gGame.mpSession->mpPool;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&msg, mask);
}

void sendNetVariableNumber(int id, const char* name, f64 value)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetVariableNumberMessage msg;
    strlen(name); // result unused
    msg.mPlayer = id;
    strncpy(msg.mName, name, 0x20);
    msg.mValue = value;
    cNetMessageDispatcher* knet = gGame.mpSession->mpPool;
    sNetMask mask = knet->getTargets(1);
    knet->send1(&msg, mask);
}

void receiveVariableBoolMessage(u32 tick, int sender, const cNetVariableBoolMessage& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetVariableBoolMessage msg(received);
    setNetVariable(gScriptManager.mManager.mL, msg.mPlayer, msg.mName, msg.mbValue);
}

void receiveVariableNumberMessage(u32 tick, int sender, const cNetVariableNumberMessage& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetVariableNumberMessage msg(received);
    setNetVariable(gScriptManager.mManager.mL, msg.mPlayer, msg.mName, msg.mValue);
}

void receiveDamageBatchMessage(u32 tick, int sender, const cNetDamageBatchMessage& received)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    cNetDamageBatchMessage msg(received);
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveLocalControlRequestMessage(u32 tick, int sender, const cNetLocalControlRequestMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveLocalControlGrantMessage(u32 tick, int sender, const cNetLocalControlGrantMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

void receiveKillBonusMessage(u32 tick, int sender, const cNetKillBonusMessage& msg)
{
    if (!gGame.mpSession->mpLobby->isPostGame())
        return;
    gGame.mpSession->mpMessages->receive(sender, msg);
}

int cNetDamageBatchMessage::getType()
{
    return 0x27;
}

void cNetPlayerUnitMessage::write(cBitStream* stream) const
{
    int flag = mFlag;
    stream->writeBit(flag);
    stream->writeRangeU(mObjectId, 0u, 0xFFu);
}

void cNetPlayerUnitMessage::read(cBitStream* stream)
{
    mFlag = stream->readBit();
    mObjectId = stream->readRangeU(0u, 0xFFu);
}

cNetPlayerUnits::cNetPlayerUnits(cNetMessageDispatcher* knet)
    : mRepeatCount(0)
    , mLastSendTime(0)
{
    mpKnet = knet;
    for (int i = 0; i < 4; i++) {
        mSlots[i].mFlag = 0;
        mSlots[i].mObjectId = 0xFF;
    }
}

#pragma opt_propagation off
void cNetPlayerUnits::update(const sNetTime& now)
{
    cPlayerControllerView* player = gPlayerControllers->mpPlayer[0];
    cNetLobby* lobby = gGame.mpSession->mpLobby;
    if (lobby->stateOf(lobby->mLocal) == 6 && player) {
        cNetPlayerUnitMessage current;
        current.mFlag = player->mbNoTransferPoint;
        if (player->mpLocalUnit)
            current.mObjectId = player->mpLocalUnit->mNetId;
        else
            current.mObjectId = 0xFF;
        f32 interval = 0.25f;
        u8 flag = current.mFlag;
        u16 match = flag == mLocal.mFlag; // only the flag is compared; the unit id is not
        bool same = match;
        if (same) {
            for (u32 i = 0; i < mRepeatCount; i++) {
                interval *= 2.0f;
                if (interval >= 5.0f) {
                    interval = 5.0f;
                    break;
                }
            }
        } else {
            mLocal.mFlag = flag;
            mLocal.mObjectId = current.mObjectId;
            mRepeatCount = 0;
        }
        int wait = interval; // ticks are ms: 0.25 and 0.5 truncate to 0
        if (now.mTicks >= mLastSendTime + wait) {
            cNetMessageDispatcher* knet = mpKnet;
            sNetMask mask = knet->getTargets(1);
            knet->send0(&current, mask);
            mLastSendTime = now.mTicks;
        }
        int local = gGame.mpSession->getLocalPlayer();
        mSlots[local].mFlag = current.mFlag;
        mSlots[local].mObjectId = current.mObjectId;
    }
}
#pragma opt_propagation reset

void cNetPlayerUnits::setSlot(int sender, cNetPlayerUnitMessage msg)
{
    int player = cNetGame::mapPlayerToAid(gGame.mpSession, sender);
    mSlots[player].mFlag = msg.mFlag;
    mSlots[player].mObjectId = msg.mObjectId;
}

int cNetPlayerUnits::isPlayerObject(cNetObject* object)
{
    return findSlot(object) > -1;
}

int cNetPlayerUnits::findSlot(cNetObject* object)
{
    for (int i = 0; i < 4; i++) {
        if (mSlots[i].hasObject() && gGame.mpSession->mpMessages->getObject(mSlots[i].mObjectId) == object)
            return i;
    }
    return -1;
}

cNetObject* cNetPlayerUnits::getSlotObject(int slot)
{
    if (mSlots[slot].hasObject())
        return gGame.mpSession->mpMessages->getObject(mSlots[slot].mObjectId);
    return 0;
}

void cNetPlayerUnits::sendCutsceneSkipState(u32 value)
{
    cNetCutsceneSkipMessage msg;
    msg.mState = value;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetCutsceneSkipMessageBase*>(&msg), mask);
}

void cNetPlayerUnits::sendCutsceneSkipRequest()
{
    cNetCutsceneSkipMessage msg;
    msg.mState = 0;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(2);
    knet->send1(static_cast<cNetCutsceneSkipMessageBase*>(&msg), mask);
}

void cNetPlayerUnits::sendCoopMarkerClear()
{
    cNetCoopMarkerClearMessage msg;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetCoopMarkerClearMessageBase*>(&msg), mask);
}

void cNetPlayerUnits::sendCoopMarkerPlace(const cNetObject* object)
{
    cNetCoopMarkerPlaceMessage msg;
    msg.mMarkedObjectId = object->mNetId;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetCoopMarkerPlaceMessageBase*>(&msg), mask);
}

void cNetPlayerUnits::sendCoopMarkerAnswer(u8 value)
{
    cNetCoopMarkerAnswerMessage msg;
    msg.mbAgree = value;
    cNetMessageDispatcher* knet = mpKnet;
    sNetMask mask = knet->getTargets(1);
    knet->send1(static_cast<cNetCoopMarkerAnswerMessageBase*>(&msg), mask);
}
