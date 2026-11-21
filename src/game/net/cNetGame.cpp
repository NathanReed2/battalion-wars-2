// The online session (cNetGame): state machine, host / client role setup and the 1v1 side swap.
// the session messages' write / read / getType are defined below
#define NETGAME_MESSAGE_SLOTS_LATE
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cNetCutsceneSkipMessageBase.h"
#include "game/net/cNetThrowUnitMessageBase.h"
#include "game/net/cNetCoopMarkerClearMessageBase.h"
#include "game/net/cNetCoopMarkerPlaceMessageBase.h"
#include "game/net/cNetCoopMarkerPositionMessageBase.h"
#include "game/net/cNetCoopMarkerAnswerMessageBase.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetLobbyListener.h"
#include "game/net/cNetLobbyEnvInterface.h"
#include "game/net/cNetLobby.h"
#include "game/net/cNetObjectMessage.h"
#include "game/net/cNetMotionMessageBase.h"
#include "game/net/cNetAirVehicleMotionMessageBase.h"
#include "game/net/cNetPathingMessageBase.h"
#include "game/net/cNetUnitStateMessage.h"
#include "game/net/cNetCharacterStateMessageBase.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetAirVehicleStateMessageBase.h"
#include "game/net/cNetBuildingStateMessageBase.h"
#include "game/net/cNetDamageMessageBase.h"
#include "game/net/cNetProjectileShotMessageBase.h"
#include "game/net/cNetScatterShotMessageBase.h"
#include "game/net/cNetPickupDropMessageBase.h"
#include "game/net/cNetPickupRemoveMessageBase.h"
#include "game/net/cNetDestroyableKillMessageBase.h"
#include "game/net/cNetMissionCompleteMessageBase.h"
#include "game/net/cNetSkirmishScoreMessageBase.h"
#include "game/net/cNetSkillMessageBase.h"
#include "game/net/cNetSlotRequestMessageBase.h"
#include "game/net/cNetSlotOccupantMessageBase.h"
#include "game/net/cNetSlotVacateMessageBase.h"
#include "game/net/mp_wrappers.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/sProbeQuery.h"
// the message classes the table relays, in the table header's order (it only forward-declares the throw and pathing
// messages, so a file that includes it does not parse their type ids)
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
#include "game/net/cNetConnectionManager.h"
#include "game/net/cGame.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cSaveData.h"
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"
#include "game/net/net_calls.h"
#include "game/net/netheap.h"
#include "game/net/cNetLobbyLink.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cLoadProgressScope.h"
#include "game/engine_unit_calls.h"
#include "game/net/cLoadingScreen.h"
#include "game/cFontTable.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/cMemTag.h"
#include "game/net/settings_calls.h"
#include "game/collision_tests.h"
#include "game/net/cControlBindingList.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/sTreeNode.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/net/sProbe.h"
#include "game/cUnit.h"
#include "game/cWaterVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cGroundVehicle.h"
#include "game/cCharacter.h"
#include "game/net/cNetObject.h"
#include "game/cReflect.h"
#include "game/gamefile_calls.h"
#include "game/cStreamPlayer.h"
#include "game/gameLoop_calls.h"
#include "game/msl_math_calls.h"
#include "game/engine_core_calls.h"
#include "game/net/gcnConsoleReset.h"
#include "game/cStreamPlayer.h"
#include "game/cCheatCodeReaderBase.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/cLevelLoader.h"
#include "game/cLog.h"
#include "game/eObjtag.h"
#include "game/fxString.h"

extern cMemTag gGameTag;
extern const char sBandwidthReportFormat[];  // format: name, player, average
extern const char sBandwidthReportHeader[];
extern const char kNewline[2];  // separator
// milliseconds as seconds
static inline f32 secondsOf(int ms) { return (f32)ms * 0.001f; }

// time stamp in the units of getTimeMs
struct sTimeStamp {
    sTimeStamp() : mTime(0) {}
    int mTime;
};

struct sPathRecord {
  u8 pad_00[8];
  const char* mpName;
};     // memory tag of the net objects
// the KNET message table cNetGame hands its pool (setTable, 0x2C rows): each reads its message object
// (readNew) and passes it to its handler in cNetPlayerUnits
class cNetLobbyStateMessage;
class cNetLobbyEventMessage;
class cNetLobbyPlayerInfoMessage;
class cNetLobbyLeaveMessage;
class cNetMotionMessageBase;
class cNetAirVehicleMotionMessageBase;
class cNetPathingMessageBase;
class cNetCharacterStateMessageBase;
class cNetWaterVehicleStateMessageBase;
class cNetGroundVehicleStateMessageBase;
class cNetAirVehicleStateMessageBase;
class cNetUnitKilledMessage;
class cNetDamageMessageBase;
class cNetProjectileShotMessageBase;
class cNetScatterShotMessageBase;
class cNetPickupDropMessageBase;
class cNetPickupRemoveMessageBase;
class cNetDestroyableKillMessageBase;
class cNetBuildingStateMessageBase;
class cNetMissionCompleteMessageBase;
class cNetSkillMessageBase;
class cNetSlotRequestMessageBase;
class cNetSlotOccupantMessageBase;
class cNetSlotVacateMessageBase;
class cNetThrowUnitMessageBase;
class cNetCutsceneSkipMessageBase;
class cNetCoopMarkerClearMessageBase;
class cNetCoopMarkerPlaceMessageBase;
class cNetCoopMarkerPositionMessageBase;
class cNetCoopMarkerAnswerMessageBase;
class cNetUnitSpawnMessage;
class cNetUnitDeactivateMessage;
class cNetUnitReviveMessage;
class cNetCarrierReviveMessage;
class cNetInstallationArmyMessage;
class cNetTimerSyncMessage;
class cNetPlayerUnitMessage;
class cNetVariableBoolMessage;
class cNetVariableNumberMessage;
class cNetDamageBatchMessage;
class cNetLocalControlRequestMessage;
class cNetLocalControlGrantMessage;
class cNetKillBonusMessage;
class cNetSkirmishScoreMessageBase;

void receiveMotionMessage(u32 tick, int sender, const cNetMotionMessageBase& msg);
void receiveAirVehicleMotionMessage(u32 tick, int sender, const cNetAirVehicleMotionMessageBase& msg);
void receivePathingMessage(u32 tick, int sender, const cNetPathingMessageBase& msg);
void receiveCharacterStateMessage(u32 tick, int sender, const cNetCharacterStateMessageBase& msg);
void receiveWaterVehicleStateMessage(u32 tick, int sender, const cNetWaterVehicleStateMessageBase& msg);
void receiveGroundVehicleStateMessage(u32 tick, int sender, const cNetGroundVehicleStateMessageBase& msg);
void receiveAirVehicleStateMessage(u32 tick, int sender, const cNetAirVehicleStateMessageBase& msg);
void receiveBuildingStateMessage(u32 tick, int sender, const cNetBuildingStateMessageBase& msg);

typedef void* (*sNetRead)(cBitStream* stream);
typedef void (*sNetHandle)(int a, int b, void* object);

sNetHandler sNetHandlerTable[0x2C] = {
    {0, 0x2, (sNetRead)&cNetLobbyStateMessage::readNew, (sNetHandle)&forwardLobbyMessage},
    {0, 0x3, (sNetRead)&cNetLobbyEventMessage::readNew, (sNetHandle)&forwardLobbyEventMessage},
    {0, 0x4, (sNetRead)&cNetLobbyPlayerInfoMessage::readNew, (sNetHandle)&forwardLobbyPlayerInfoMessage},
    {0, 0x5, (sNetRead)&cNetLobbyLeaveMessage::readNew, (sNetHandle)&forwardLobbyLeaveMessage},
    {0, 0x6, (sNetRead)&cNetMotionMessage::readNew, (sNetHandle)&receiveMotionMessage},
    {0, 0x7, (sNetRead)&cNetAirVehicleMotionMessage::readNew, (sNetHandle)&receiveAirVehicleMotionMessage},
    {0, 0x8, (sNetRead)&cNetPathingMessage::readNew, (sNetHandle)&receivePathingMessage},
    {0, 0x9, (sNetRead)&cNetCharacterStateMessage::readNew, (sNetHandle)&receiveCharacterStateMessage},
    {0, 0x29, (sNetRead)&cNetWaterVehicleStateMessage::readNew, (sNetHandle)&receiveWaterVehicleStateMessage},
    {0, 0xA, (sNetRead)&cNetGroundVehicleStateMessage::readNew, (sNetHandle)&receiveGroundVehicleStateMessage},
    {0, 0xB, (sNetRead)&cNetAirVehicleStateMessage::readNew, (sNetHandle)&receiveAirVehicleStateMessage},
    {0, 0xE, (sNetRead)&cNetUnitKilledMessage::readNew, (sNetHandle)&receiveUnitKilledMessage},
    {0, 0xF, (sNetRead)&cNetDamageMessage::readNew, (sNetHandle)&receiveDamageMessage},
    {0, 0x10, (sNetRead)&cNetProjectileShotMessage::readNew, (sNetHandle)&receiveProjectileShotMessage},
    {0, 0x28, (sNetRead)&cNetScatterShotMessage::readNew, (sNetHandle)&receiveScatterShotMessage},
    {0, 0x11, (sNetRead)&cNetPickupDropMessage::readNew, (sNetHandle)&receivePickupDropMessage},
    {0, 0x12, (sNetRead)&cNetPickupRemoveMessage::readNew, (sNetHandle)&receivePickupRemoveMessage},
    {0, 0x13, (sNetRead)&cNetDestroyableKillMessage::readNew, (sNetHandle)&receiveDestroyableKillMessage},
    {0, 0xC, (sNetRead)&cNetBuildingStateMessage::readNew, (sNetHandle)&receiveBuildingStateMessage},
    {0, 0x19, (sNetRead)&cNetMissionCompleteMessage::readNew, (sNetHandle)&receiveMissionCompleteMessage},
    {0, 0x1A, (sNetRead)&cNetSkillMessage::readNew, (sNetHandle)&receiveSkillMessage},
    {0, 0x1B, (sNetRead)&cNetSlotRequestMessage::readNew, (sNetHandle)&receiveSlotRequestMessage},
    {0, 0x1C, (sNetRead)&cNetSlotOccupantMessage::readNew, (sNetHandle)&receiveSlotOccupantMessage},
    {0, 0x1D, (sNetRead)&cNetSlotVacateMessage::readNew, (sNetHandle)&receiveSlotVacateMessage},
    {0, 0xD, (sNetRead)&cNetThrowUnitMessage::readNew, (sNetHandle)&receiveThrowUnitMessage},
    {0, 0x14, (sNetRead)&cNetCutsceneSkipMessage::readNew, (sNetHandle)&receiveCutsceneSkipMessage},
    {0, 0x15, (sNetRead)&cNetCoopMarkerClearMessage::readNew, (sNetHandle)&receiveCoopMarkerClearMessage},
    {0, 0x16, (sNetRead)&cNetCoopMarkerPlaceMessage::readNew, (sNetHandle)&receiveCoopMarkerPlaceMessage},
    {0, 0x17, (sNetRead)&cNetCoopMarkerPositionMessage::readNew, (sNetHandle)&receiveCoopMarkerPositionMessage},
    {0, 0x18, (sNetRead)&cNetCoopMarkerAnswerMessage::readNew, (sNetHandle)&receiveCoopMarkerAnswerMessage},
    {0, 0x1E, (sNetRead)&cNetUnitSpawnMessage::readNew, (sNetHandle)&receiveUnitSpawnMessage},
    {0, 0x1F, (sNetRead)&cNetUnitDeactivateMessage::readNew, (sNetHandle)&receiveUnitDeactivateMessage},
    {0, 0x20, (sNetRead)&cNetUnitReviveMessage::readNew, (sNetHandle)&receiveUnitReviveMessage},
    {0, 0x21, (sNetRead)&cNetCarrierReviveMessage::readNew, (sNetHandle)&receiveCarrierReviveMessage},
    {0, 0x22, (sNetRead)&cNetInstallationArmyMessage::readNew, (sNetHandle)&receiveInstallationArmyMessage},
    {0, 0x23, (sNetRead)&cNetTimerSyncMessage::readNew, (sNetHandle)&receiveTimerSyncMessage},
    {0, 0x24, (sNetRead)&cNetPlayerUnitMessage::readNew, (sNetHandle)&receivePlayerUnitMessage},
    {0, 0x25, (sNetRead)&cNetVariableBoolMessage::readNew, (sNetHandle)&receiveVariableBoolMessage},
    {0, 0x26, (sNetRead)&cNetVariableNumberMessage::readNew, (sNetHandle)&receiveVariableNumberMessage},
    {0, 0x27, (sNetRead)&cNetDamageBatchMessage::readNew, (sNetHandle)&receiveDamageBatchMessage},
    {0, 0x2A, (sNetRead)&cNetLocalControlRequestMessage::readNew, (sNetHandle)&receiveLocalControlRequestMessage},
    {0, 0x2B, (sNetRead)&cNetLocalControlGrantMessage::readNew, (sNetHandle)&receiveLocalControlGrantMessage},
    {0, 0x2C, (sNetRead)&cNetKillBonusMessage::readNew, (sNetHandle)&receiveKillBonusMessage},
    {0, 0x2D, (sNetRead)&cNetSkirmishScoreMessage::readNew, (sNetHandle)&receiveSkirmishScoreMessage},
};

inline void cNetObjectMessage::dispatch(void* ctx) {
    static int sTypeId = ++gNetTypeCounter;
    msgQueueDispatch(ctx, this, sTypeId);
}

inline void cNetUnitStateMessage::dispatch(void* ctx) {
    static int sTypeId = ++gNetTypeCounter;
    msgQueueDispatch(ctx, this, sTypeId);
}

void cLoadingScreen::finish() {
    mFilled = 1;
}

void cLoadingScreen::reset() {
    mProgress = 0;
    mFilled = 0;
}

void cLoadingScreen::addTotal(int count) {
    mTotal += count;
}

bool isPlayerOwned(sTreeNode* node, void*) {
    u8 playerOwned = objtagCoverFlag(node->mpOwner->mId);
    return playerOwned != 0;
}

void collectNodes(sTreeNode* node, sTreeNode* parent, sNodeCollect* out, const u8* skipIds, u32 skipCount) {
    if (out) {
        for (; node; node = node->mpNext) {
            if (node->mpOwner && node->mpOwner->mId == out->mOwnerId && out->mCount < out->mMax) {
                sTreeNode** parents = out->mpParents;
                sTreeNode** nodes = out->mpNodes;
                if (parents) {
                    *parents = parent;
                    out->mpParents = out->mpParents + 1;
                }
                if (nodes) {
                    *nodes = node;
                    out->mpNodes = out->mpNodes + 1;
                }
                out->mCount++;
            }
            bool descend = true;
            for (u32 i = 0; i < skipCount; i++) {
                if (node->mpOwner->mId == skipIds[i]) {
                    descend = false;
                }
            }
            if (descend && node->mpChild) {
                collectNodes(node->mpChild, node, out, skipIds, skipCount);
            }
        }
    }
}

cNetGame::cNetGame(cNetPlatform* glue, void* heapMem, u32 heapSize)
    : mpKnet(0), mpPool(0), mFlag1C(1), mFlagE4(1), mFlagE5(0) {
    mHeap.initFromBuffer("cNetGame Heap", heapMem, heapSize);
    mpKnet = new (gGameTag, 1) cKNETWiiSession(&mHeap);
    mpPool = new (gGameTag, 1) cNetMessageDispatcher(mpKnet);
    mpPool->setTable(sNetHandlerTable, 0x2C);
    mpGlue = glue;

    static cNetLobbyLink sContext(mpKnet, mpPool);
    mpLobby = new (gGameTag, 1) cNetLobby(&sContext, &sContext);
    mpMessages = new (gGameTag, 1) cNetObjectTable(mpPool);
    mpPlayerUnits = new (gGameTag, 1) cNetPlayerUnits(mpPool);
    mpGlue->mGame = mpKnet;
    mpCreateProfileList();
    mState = 0;
    strcpy(mName, "UNKNOWN NAME");
    mpKnet->setTrackOpenState(1);
    knetSetTextCallback(sendNetMessage);
}

// The bandwidth report lines.
const char sBandwidthReportFormat[] = "BANDWIDTH %s %d %f\n";
const char sBandwidthReportHeader[] = "                Name curr   max      cost  max cost\n";

void cNetGame::begin(int arg, bool flag) {
    mpSetCurrentProfile(arg);
    mpAttachProfileList(mpGlue);
    if (mState == 0) {
        mState = 1;
    }
    mFlagE4 = flag;
}

void cNetGame::stop() {
    netLock();
    mpKnet->shutdown();
    mpGlue->shutdown(1);
    netUnlock();
    mState = 0;
}

void cNetGame::onSessionEventA(int, int, const char*) {}

void cNetGame::leave() {
    closeKnet();
}

void cNetGame::closeKnet() {
    mpGlue->unhookReceive();
    mpLobby->shutdown();
    netLock();
    mpKnet->stopAndDestroy();
    netUnlock();
    mState = 3;
    mpGlue->setPlayerSwap(0);
}

void cNetGame::onSessionEventB(int, int, const char*) {}

void cNetGame::dropRemoteSlot() {
    mLocalPlayer = getLocalPlayer();
    mpKnet->mpConnections->removePeer2(1 - mLocalPlayer);  // 2 players
    mpGlue->unhookReceive();
}

bool cNetGame::swapSides() {
    mpKnet->mpConnections->removePeer2(mLocalPlayer);
    mpLobby->shutdown();
    mpGlue->setPlayerSwap(1);
    if (!mpGlue->isPlayerConnected(mLocalPlayer)) {
        return false;
    }
    setupRoles(1 - mLocalPlayer, mLocalPlayer);  // 2 players
    return true;
}

void cNetGame::beginSwapped() {
    if (mpGlue->mSwapPlayers) {
        bool bothConnected = false;
        if (mpGlue->isPlayerConnected(mLocalPlayer) && mpGlue->isPlayerConnected(1 - mLocalPlayer)) {  // 2 players
            bothConnected = true;
        }
        if (bothConnected) {
            mpLobby->setAllStates(9);
            mLocalPlayer = getLocalPlayer();
            mpKnet->mpConnections->removePeer2(1 - mLocalPlayer);  // 2 players
            mpGlue->unhookReceive();
        }
    }
}

void cNetGame::endSwapped() {
    if (mpGlue->mSwapPlayers) {
        bool bothConnected = false;
        if (mpGlue->isPlayerConnected(mLocalPlayer) && mpGlue->isPlayerConnected(1 - mLocalPlayer)) {  // 2 players
            bothConnected = true;
        }
        mpKnet->mpConnections->removePeer2(mLocalPlayer);
        mpLobby->shutdown();
        if (bothConnected) {
            mpGlue->setPlayerSwap(0);
            registerPlayers(1 - mLocalPlayer, mLocalPlayer, true);  // 2 players
        }
    }
}

int cNetGame::getReserved() {
    return 0;
}

int cNetGame::update() {
    bool pumpGlue = true;
    bool pumpNet = false;
    switch (mState) {
    case 0:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        pumpGlue = false;
        break;
    case 1:
        pumpGlue = false;
        if (mpGlue) {
            mpGlue->step();
            mState = stateAfterMode();
        }
        break;
    case 2:
        if (mpKnet) {
            mpKnet->reset(0);
            mpKnet->mp8C = this;
            mpKnet->mp88 = mpPool;
            mState = 3;
            mFlagE5 = 1;
        } else {
            mState = stateAfterMode();
        }
        break;
    case 3:
        pumpNet = true;
        break;
    case 4:
        if (mpKnet->mState == 2) {
            mFlag1C = 0;
            mpLobby->onSessionStart();
            sendProfile();
            mpLobby->setReady(1);
            mState = 5;
        }
        pumpNet = true;
        break;
    case 5:
        pumpNet = true;
        break;
    case 6:
        if (mpKnet->mState == 0) {
            mFlag1C = 0;
            mState = 3;
            mpKnet->shutdownAndReset();
        }
        pumpNet = true;
        break;
    case 7:
        if (mpKnet->isShutdownComplete()) {
            mpKnet->onShutdown();
            mState = 3;
        }
        pumpNet = true;
        break;
    case 8: {
        cNetConnectionManager* players = mpKnet->mpConnections;
        if (players->getState() == 7 || players->getState() == 8) {
            if (players->getState() == 8) {
                mState = 16;
            } else {
                mFlag1C = 1;
                mState = 3;
                mpLobby->onSessionStart();
                sendProfile();
                mpLobby->setReady(1);
            }
        }
        if (mpKnet->mState == 0) {
            mState = 16;
        }
        pumpNet = true;
        break;
    }
    case 12:
        if (mpKnet->mState == 0) {
            mFlag1C = 0;
            mState = 3;
            mpKnet->shutdownAndReset();
        }
        pumpNet = true;
        break;
    case 9:
        pumpNet = true;
        break;
    case 10:
        pumpNet = true;
        break;
    case 11:
        pumpNet = true;
        break;
    }
    if (mpLobby) {
        int now;
        getTimeMs(&now);
        mpLobby->update(&now);
    }
    if (mpMessages) {
        sNetTime now;
        getTimeMs(&now.mTicks);
        mpMessages->update(now);
    }
    if (mpPlayerUnits) {
        sNetTime now;
        getTimeMs(&now.mTicks);
        mpPlayerUnits->update(now);
    }
    if (pumpGlue) {
        mpGlue->update();
    }
    if (pumpNet) {
        int now;
        getTimeMs(&now);
        this->pumpKnet(&now, 0, 1);
    }
    return mState;
}

void cNetGame::onPeerJoin(int player) {
    mpLobby->markJoined(player);
}

void cNetGame::onPeerLeave(int player) {
    mpKnet->refreshOpenState(0);
    mpLobby->handlePlayerRemove(player);
}

void cNetGame::onClosed() {
    mpLobby->handleSessionEnd();
}

void cNetGame::quitMatch() {
    mpLobby->onLeave();
}

int cNetGame::getSwapFlag() const {
    return mpGlue->mSwapPlayers;
}

int cNetGame::isSwapDone(u8 map) const {
    if (mpGetSide() == 0) {
        return 1;
    } else {
        return getSwapFlag() == 1;
    }
}

int cNetGame::getGlueType() const {
    return mpGlue->mError;
}

int cNetGame::getGlueMode() const {
    switch (mpGlue->mIngamesnCheck) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    default:
        return 0;
    }
}

int cNetGame::getLocalPlayer() {
    return mapPlayerToAid(this, getKnetLocalIndex());
}

int cNetGame::getKnetLocalIndex() const {
    cKNETWiiSession* knet = mpKnet;
    if (knet->mpConnections->hasLocalIndex()) {
        return mpKnet->mpConnections->getLocalIndex();
    }
    return -1;
}

int cNetGame::stateAfterMode() const {
    switch (mpGlue->mState) {
    case 9:
        return 13;
    case 10:
        return 14;
    case 11:
        return 15;
    case 8:
        return 2;
    case 12:
        return 18;
    case 0:
        return 0;
    default:
        return mState;
    }
}

void cNetGame::sendProfile() {
    sNetPlayerInfo info;
    info.mValid = 1;
    wideStrncpy(info.mName, gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mName, 24);
    info.mName[23] = 0;
    info.mSkill = mpGetSkill();
    info.mUncertainty = mpGetSkillUncertainty();
    info.mUnfinishedLevels0To9 = 0;
    info.mFinishedLevels0To9 = 0;
    info.mUnfinishedLevels10To19 = 0;
    info.mFinishedLevels10To19 = 0;
    info.mFinishedLevels20To29 = 0;
    info.mStat5Levels20To29 = 0;
    int i = 10;
    while (--i >= 0) {
        info.mFinishedLevels0To9 += mpGetStatistic(-1, i, 2) + (mpGetStatistic(-1, i, 3) + (mpGetStatistic(-1, i, 5) + mpGetStatistic(-1, i, 4)));
        info.mUnfinishedLevels0To9 += mpGetStatistic(-1, i, 0);
    }
    i = 20;
    while (--i >= 10) {
        info.mFinishedLevels10To19 += mpGetStatistic(-1, i, 2) + (mpGetStatistic(-1, i, 3) + (mpGetStatistic(-1, i, 5) + mpGetStatistic(-1, i, 4)));
        info.mUnfinishedLevels10To19 += mpGetStatistic(-1, i, 0);
    }
    i = 30;
    while (--i >= 20) {
        info.mStat5Levels20To29 += mpGetStatistic(-1, i, 5);
        info.mFinishedLevels20To29 += mpGetStatistic(-1, i, 1) +
                      (mpGetStatistic(-1, i, 2) + (mpGetStatistic(-1, i, 3) + (mpGetStatistic(-1, i, 5) + mpGetStatistic(-1, i, 4))));
    }
    u32 lo = info.mUnfinishedLevels0To9;
    if (info.mFinishedLevels0To9 < lo) {
        lo = info.mFinishedLevels0To9;
    }
    u32 lo2 = info.mUnfinishedLevels10To19;
    info.mFinishedLevels0To9 = lo;
    if (info.mFinishedLevels10To19 < lo2) {
        lo2 = info.mFinishedLevels10To19;
    }
    info.mFinishedLevels10To19 = lo2;
    info.mUnfinishedLevels0To9 -= info.mFinishedLevels0To9;
    info.mUnfinishedLevels10To19 -= lo2;
    mpLobby->setPlayerInfo(0, &info);
}

int cNetGame::mapPlayerToAid(cNetGame*, int player) {
    return player;
}

int cNetGame::findPlayerByAid(u32 aid) {
    for (int i = 0; i < 4; i++) {
        if (aid == mapPlayerToAid(this, i)) {
            return i;
        }
    }
    return 0;
}

const wchar_t* cNetGame::getPlayerName(int index) {
    return mpLobby->getPlayerInfo(index)->mName;
}

void cNetGame::pumpKnet(const int* now, int arg, int flush) {
    cNetMessageDispatcher* pool = mpPool;
    mpKnet->update(now);
    if (mpKnet->isOpen()) {
        if (flush) {
            pool->update(now);
        }
        reportBandwidth();
        return;
    }
    mState = stateAfterMode();
}
void sendNetMessage(const char* text) {
    gGame.mpSession->mpKnet->sendDebugText(text);
}

// the profiling counters (cProfileCounterManager::get(), created on first use at every access)
void cNetGame::reportBandwidth() {
    static sTimeStamp sLastTime;
    int now;
    getTimeMs(&now);
    if ((f32)(now - sLastTime.mTime) * 0.001f > 30.0f) {
        u16 slot = gGame.mMissionId & 0xFFFF;
        void* list = levelsGetMissions(gGame.mpLevelLoader);
        void* head = circularListGetAt(list, slot, 0);
        sPathRecord* record = *(sPathRecord**)levelGetFile(head);
        const char* path = record ? record->mpName : fxEmptyString8();

        // file name without directory and extension
        int end;
        for (end = strlen(path); end > 1; end--) {
            if (path[end] == '.') {
                break;
            }
        }
        int start;
        for (start = end - 1; start > 0; start--) {
            char c = path[start];
            if (c == '\\' || c == '/' || c == ':') {
                start++;
                break;
            }
        }
        char name[0x80];
        int nameLength = end - start;
        strncpy(name, path + start, nameLength);
        name[nameLength] = 0;

        char message[0x1000];
        char field[0x100];
        f32 maxTotal = cProfileCounterManager::get().mMaxTotal;
        sprintf(message, sBandwidthReportFormat, name, getLocalPlayer(), maxTotal);
        strcat(message, sBandwidthReportHeader);
        for (u32 i = 0; i < cProfileCounterManager::get().mCount; i++) {
            cProfileCounterManager::get().mCounters[i]->report(field, 0x100);
            strcat(message, field);
            strcat(message, kNewline);
        }
        cProfileCounterManager::get().report(field, 0x100);
        strcat(message, field);
        strcat(message, kNewline);
        gGame.mpSession->mpKnet->sendDebugText(message);
        int after;
        getTimeMs(&after);
        sLastTime.mTime = after;
    }
}

const char kNewline[2] = "\n";     // the bandwidth report's separator

void cNetGame::setupRoles(int me, int other) {
    gSaveData.mBits.mission = 0;
    gSaveData.mBits.roleSpare = 0;
    gSaveData.mBits.isHost = 0;
    gSaveData.mBits.isClient = 0;
    if (me == 0) {
        gSaveData.mBits.isHost = 1;
    } else {
        gSaveData.mBits.isClient = 1;
    }
    registerPlayers(me, other, false);
}

void cNetGame::registerPlayers(int me, int other, bool isHost) {
    mpKnet->mpConnections->addLocal(me, "local");
    mpLobby->onSessionStart();
    sendProfile();
    mpKnet->mpConnections->addPeer2(other, "remote");  // one remote only
    if (isHost) {
        mpLobby->setLocalState(8, 0);
    } else {
        mpLobby->setReady(1);
    }
    mpGlue->hookReceive();
}

void cNetGame::setGlueCallbackArg(u32 timeout) {
    mpGlue->setConnectionHook(timeout);
}

// called through the KNET session's vtable
void cKNETWiiSession::setTrackOpenState(int value) {
    mbTrackOpenState = value;
}

void netGameDispatchCopies(cNetUnitStateMessage* a, cNetObjectMessage* b, void* ctx) {
    a->cNetUnitStateMessage::dispatch(ctx);
    b->cNetObjectMessage::dispatch(ctx);
}

inline cNetCoopMarkerAnswerMessageBase& cNetCoopMarkerAnswerMessage::readNew(cBitStream* stream) {
    static cNetCoopMarkerAnswerMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetCoopMarkerPositionMessageBase& cNetCoopMarkerPositionMessage::readNew(cBitStream* stream) {
    static cNetCoopMarkerPositionMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetCoopMarkerPlaceMessageBase& cNetCoopMarkerPlaceMessage::readNew(cBitStream* stream) {
    static cNetCoopMarkerPlaceMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetCoopMarkerClearMessageBase& cNetCoopMarkerClearMessage::readNew(cBitStream* stream) {
    static cNetCoopMarkerClearMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetThrowUnitMessageBase& cNetThrowUnitMessage::readNew(cBitStream* stream) {
    static cNetThrowUnitMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetCutsceneSkipMessageBase& cNetCutsceneSkipMessage::readNew(cBitStream* stream) {
    static cNetCutsceneSkipMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

inline cNetSlotVacateMessageBase& cNetSlotVacateMessage::readNew(cBitStream* stream) {
    static cNetSlotVacateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetSlotVacateMessageBase::getType() {
    return 29;
}

inline cNetSlotOccupantMessageBase& cNetSlotOccupantMessage::readNew(cBitStream* stream) {
    static cNetSlotOccupantMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetSlotOccupantMessageBase::getType() {
    return 28;
}

inline cNetSlotRequestMessageBase& cNetSlotRequestMessage::readNew(cBitStream* stream) {
    static cNetSlotRequestMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetSlotRequestMessageBase::getType() {
    return 27;
}

inline cNetSkillMessageBase& cNetSkillMessage::readNew(cBitStream* stream) {
    static cNetSkillMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetSkillMessageBase::getType() {
    return 26;
}

inline cNetSkirmishScoreMessageBase& cNetSkirmishScoreMessage::readNew(cBitStream* stream) {
    static cNetSkirmishScoreMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetSkirmishScoreMessageBase::getType() {
    return 45;
}

inline cNetMissionCompleteMessageBase& cNetMissionCompleteMessage::readNew(cBitStream* stream) {
    static cNetMissionCompleteMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetMissionCompleteMessageBase::getType() {
    return 25;
}

inline cNetDestroyableKillMessageBase& cNetDestroyableKillMessage::readNew(cBitStream* stream) {
    static cNetDestroyableKillMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetDestroyableKillMessageBase::getType() {
    return 19;
}

inline cNetPickupRemoveMessageBase& cNetPickupRemoveMessage::readNew(cBitStream* stream) {
    static cNetPickupRemoveMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetPickupRemoveMessageBase::getType() {
    return 18;
}

inline cNetPickupDropMessageBase& cNetPickupDropMessage::readNew(cBitStream* stream) {
    static cNetPickupDropMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetPickupDropMessageBase::getType() {
    return 17;
}

inline cNetScatterShotMessageBase& cNetScatterShotMessage::readNew(cBitStream* stream) {
    static cNetScatterShotMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetScatterShotMessageBase::getType() {
    return 40;
}

inline cNetProjectileShotMessageBase& cNetProjectileShotMessage::readNew(cBitStream* stream) {
    static cNetProjectileShotMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetProjectileShotMessageBase::getType() {
    return 16;
}

inline cNetDamageMessageBase& cNetDamageMessage::readNew(cBitStream* stream) {
    static cNetDamageMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetDamageMessageBase::getType() {
    return 15;
}

inline cNetBuildingStateMessageBase& cNetBuildingStateMessage::readNew(cBitStream* stream) {
    static cNetBuildingStateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetBuildingStateMessageBase::getType() {
    return 12;
}

inline cNetAirVehicleStateMessageBase& cNetAirVehicleStateMessage::readNew(cBitStream* stream) {
    static cNetAirVehicleStateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetAirVehicleStateMessageBase::getType() {
    return 11;
}

inline cNetWaterVehicleStateMessageBase& cNetWaterVehicleStateMessage::readNew(cBitStream* stream) {
    static cNetWaterVehicleStateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetWaterVehicleStateMessageBase::getType() {
    return 41;
}

inline cNetGroundVehicleStateMessageBase& cNetGroundVehicleStateMessage::readNew(cBitStream* stream) {
    static cNetGroundVehicleStateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetGroundVehicleStateMessageBase::getType() {
    return 10;
}

inline cNetCharacterStateMessageBase& cNetCharacterStateMessage::readNew(cBitStream* stream) {
    static cNetCharacterStateMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetCharacterStateMessageBase::getType() {
    return 9;
}

inline cNetPathingMessageBase& cNetPathingMessage::readNew(cBitStream* stream) {
    static cNetPathingMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetPathingMessageBase::getType() {
    return 8;
}

inline cNetAirVehicleMotionMessageBase& cNetAirVehicleMotionMessage::readNew(cBitStream* stream) {
    static cNetAirVehicleMotionMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetAirVehicleMotionMessageBase::getType() {
    return 7;
}

inline cNetMotionMessageBase& cNetMotionMessage::readNew(cBitStream* stream) {
    static cNetMotionMessage sMessage;
    sMessage.read(stream);
    return sMessage;
}

int cNetMotionMessageBase::getType() {
    return 6;
}

inline cNetVariableNumberMessage* cNetVariableNumberMessage::readNew(cBitStream* stream) {
    static cNetVariableNumberMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetVariableBoolMessage* cNetVariableBoolMessage::readNew(cBitStream* stream) {
    static cNetVariableBoolMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetTimerSyncMessage* cNetTimerSyncMessage::readNew(cBitStream* stream) {
    static cNetTimerSyncMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetDamageBatchMessage* cNetDamageBatchMessage::readNew(cBitStream* stream) {
    static cNetDamageBatchMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetInstallationArmyMessage* cNetInstallationArmyMessage::readNew(cBitStream* stream) {
    static cNetInstallationArmyMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetCarrierReviveMessage* cNetCarrierReviveMessage::readNew(cBitStream* stream) {
    static cNetCarrierReviveMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLocalControlGrantMessage* cNetLocalControlGrantMessage::readNew(cBitStream* stream) {
    static cNetLocalControlGrantMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLocalControlRequestMessage* cNetLocalControlRequestMessage::readNew(cBitStream* stream) {
    static cNetLocalControlRequestMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetUnitReviveMessage* cNetUnitReviveMessage::readNew(cBitStream* stream) {
    static cNetUnitReviveMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetUnitDeactivateMessage* cNetUnitDeactivateMessage::readNew(cBitStream* stream) {
    static cNetUnitDeactivateMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetUnitSpawnMessage* cNetUnitSpawnMessage::readNew(cBitStream* stream) {
    static cNetUnitSpawnMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetKillBonusMessage* cNetKillBonusMessage::readNew(cBitStream* stream) {
    static cNetKillBonusMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetUnitKilledMessage* cNetUnitKilledMessage::readNew(cBitStream* stream) {
    static cNetUnitKilledMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLobbyLeaveMessage* cNetLobbyLeaveMessage::readNew(cBitStream* stream) {
    static cNetLobbyLeaveMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLobbyPlayerInfoMessage* cNetLobbyPlayerInfoMessage::readNew(cBitStream* stream) {
    static cNetLobbyPlayerInfoMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLobbyEventMessage* cNetLobbyEventMessage::readNew(cBitStream* stream) {
    static cNetLobbyEventMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetLobbyStateMessage* cNetLobbyStateMessage::readNew(cBitStream* stream) {
    static cNetLobbyStateMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

inline cNetPlayerUnitMessage* cNetPlayerUnitMessage::readNew(cBitStream* stream) {
    static cNetPlayerUnitMessage sMessage;
    sMessage.read(stream);
    return &sMessage;
}

// the state messages' destructors
inline cNetGroundVehicleStateMessage::~cNetGroundVehicleStateMessage() {}

inline cNetWaterVehicleStateMessage::~cNetWaterVehicleStateMessage() {}

inline cNetAirVehicleStateMessage::~cNetAirVehicleStateMessage() {}

inline cNetBuildingStateMessage::~cNetBuildingStateMessage() {}

int cNetCoopMarkerAnswerMessageBase::getType() {
    return 24;
}

int cNetCoopMarkerPositionMessageBase::getType() {
    return 23;
}

int cNetCoopMarkerPlaceMessageBase::getType() {
    return 22;
}

int cNetCoopMarkerClearMessageBase::getType() {
    return 21;
}

int cNetThrowUnitMessageBase::getType() {
    return 13;
}

int cNetCutsceneSkipMessageBase::getType() {
    return 20;
}

int cNetVariableNumberMessage::getType() {
    return 38;
}

int cNetVariableBoolMessage::getType() {
    return 37;
}

int cNetTimerSyncMessage::getType() {
    return 35;
}

int cNetInstallationArmyMessage::getType() {
    return 34;
}

int cNetCarrierReviveMessage::getType() {
    return 33;
}

int cNetLocalControlGrantMessage::getType() {
    return 43;
}

int cNetLocalControlRequestMessage::getType() {
    return 42;
}

int cNetUnitReviveMessage::getType() {
    return 32;
}

int cNetUnitDeactivateMessage::getType() {
    return 31;
}

int cNetUnitSpawnMessage::getType() {
    return 30;
}

int cNetKillBonusMessage::getType() {
    return 44;
}

// ---- virtual bodies shared by many classes ----

int cNetUnitKilledMessage::getType() {
    return 0xE;
}

int cNetLobbyLeaveMessage::getType() {
    return 5;
}

int cNetLobbyPlayerInfoMessage::getType() {
    return 4;
}

int cNetLobbyEventMessage::getType() {
    return 3;
}

int cNetLobbyStateMessage::getType() {
    return 2;
}

int cNetPlayerUnitMessage::getType() {
    return 0x24;
}

inline void cNetVariableNumberMessage::read(cBitStream* stream) {
    mPlayer = stream->readVarUInt();
    stream->readBitArray(mName, 0x100);
    stream->readBitArray(&mValue, 0x40);
}

inline void cNetVariableBoolMessage::read(cBitStream* stream) {
    mPlayer = stream->readVarUInt();
    stream->readBitArray(mName, 0x100);
    mbValue = stream->readBit();
}

inline void cNetTimerSyncMessage::read(cBitStream* stream) {
    mTime = stream->readFloat();
}

void cNetVariableNumberMessage::write(cBitStream* stream) const {
    stream->writeVarUInt(mPlayer);
    stream->writeBitArray(mName, 0x100);
    stream->writeBitArray(&mValue, 0x40);
}

void cNetVariableBoolMessage::write(cBitStream* stream) const {
    stream->writeVarUInt(mPlayer);
    stream->writeBitArray(mName, 0x100);
    stream->writeBit(mbValue);
}

void cNetTimerSyncMessage::write(cBitStream* stream) const {
    stream->writeFloat(mTime);
}

inline void cNetInstallationArmyMessage::read(cBitStream* stream) {
    mTypeSlotIndex = stream->readBits(8);
    mArmy = stream->readBits(8);
}

inline void cNetCarrierReviveMessage::read(cBitStream* stream) {
    mCarrierId = stream->readBits(8);
    mSequence = stream->readBits(4);
    mbHasSpot = stream->readBit();
    mBlock.x = stream->readFloat();
    mBlock.y = stream->readFloat();
    mBlock.z = stream->readFloat();
    mBlock.w = stream->readFloat();
    mCount = stream->readBits(32);
    stream->readBitArray(mUnitIds, 80);
}

inline void cNetLocalControlGrantMessage::read(cBitStream* stream) {
    mObjectId = stream->readBits(8);
}

inline void cNetLocalControlRequestMessage::read(cBitStream* stream) {
    mObjectId = stream->readBits(8);
}

inline void cNetUnitReviveMessage::read(cBitStream* stream) {
    mUnitId = stream->readBits(8);
    mSequence = stream->readBits(4);
    mbHasSpot = stream->readBit();
    mBlock.x = stream->readFloat();
    mBlock.y = stream->readFloat();
    mBlock.z = stream->readFloat();
    mBlock.w = stream->readFloat();
}

inline void cNetUnitDeactivateMessage::read(cBitStream* stream) {
    mUnitId = stream->readBits(8);
    mbKeepOnMap = stream->readBit();
}

inline void cNetUnitSpawnMessage::read(cBitStream* stream) {
    mKind = stream->readRangeU(0, 3);
    mUnitId = stream->readBits(8);
    mTargetId = stream->readBits(8);
    mBlock.x = stream->readFloat();
    mBlock.y = stream->readFloat();
    mBlock.z = stream->readFloat();
    mBlock.w = stream->readFloat();
    mCount = stream->readBits(32);
    stream->readBitArray(mUnitIds, 80);
}

inline void cNetKillBonusMessage::read(cBitStream* stream) {
    mVictimId = stream->readBits(8);
    mKillerId = stream->readBits(8);
}

void cNetInstallationArmyMessage::write(cBitStream* stream) const {
    stream->writeBits(mTypeSlotIndex, 8);
    stream->writeBits(mArmy, 8);
}

void cNetCarrierReviveMessage::write(cBitStream* stream) const {
    stream->writeBits(mCarrierId, 8);
    stream->writeBits(mSequence, 4);
    stream->writeBit(mbHasSpot);
    stream->writeFloat(mBlock.x);
    stream->writeFloat(mBlock.y);
    stream->writeFloat(mBlock.z);
    stream->writeFloat(mBlock.w);
    stream->writeBits(mCount, 32);
    stream->writeBitArray(mUnitIds, 80);
}

void cNetLocalControlGrantMessage::write(cBitStream* stream) const {
    stream->writeBits(mObjectId, 8);
}

void cNetLocalControlRequestMessage::write(cBitStream* stream) const {
    stream->writeBits(mObjectId, 8);
}

void cNetUnitReviveMessage::write(cBitStream* stream) const {
    stream->writeBits(mUnitId, 8);
    stream->writeBits(mSequence, 4);
    stream->writeBit(mbHasSpot);
    stream->writeFloat(mBlock.x);
    stream->writeFloat(mBlock.y);
    stream->writeFloat(mBlock.z);
    stream->writeFloat(mBlock.w);
}

void cNetUnitDeactivateMessage::write(cBitStream* stream) const {
    stream->writeBits(mUnitId, 8);
    stream->writeBit(mbKeepOnMap);
}

void cNetUnitSpawnMessage::write(cBitStream* stream) const {
    stream->writeRangeU(mKind, 0, 3);
    stream->writeBits(mUnitId, 8);
    stream->writeBits(mTargetId, 8);
    stream->writeFloat(mBlock.x);
    stream->writeFloat(mBlock.y);
    stream->writeFloat(mBlock.z);
    stream->writeFloat(mBlock.w);
    stream->writeBits(mCount, 32);
    stream->writeBitArray(mUnitIds, 80);
}

void cNetKillBonusMessage::write(cBitStream* stream) const {
    stream->writeBits(mVictimId, 8);
    stream->writeBits(mKillerId, 8);
}

inline void cNetLobbyLeaveMessage::read(cBitStream* stream) {

}

inline void cNetLobbyPlayerInfoMessage::read(cBitStream* stream) {
    mInfo.mValid = stream->readBit();
    if (mInfo.mValid) {
        stream->readBitArray(mInfo.mName, 384);
        mInfo.mSkill = stream->readFloat();
        mInfo.mUncertainty = stream->readFloat();
        mInfo.mFinishedLevels0To9 = stream->readBits(32);
        mInfo.mUnfinishedLevels0To9 = stream->readBits(32);
        mInfo.mFinishedLevels10To19 = stream->readBits(32);
        mInfo.mUnfinishedLevels10To19 = stream->readBits(32);
        mInfo.mStat5Levels20To29 = stream->readBits(32);
        mInfo.mFinishedLevels20To29 = stream->readBits(32);
    }
}

inline void cNetLobbyEventMessage::read(cBitStream* stream) {
    mType = stream->readBits(8);
    mArg = stream->readBits(8);
    mQuitLocal = stream->readBit();
    mQuitRemote = stream->readBit();
}

inline void cNetLobbyStateMessage::read(cBitStream* stream) {
    mState = stream->readBits(8);
    mChoice1 = stream->readSigned(8);
    mChoice2 = stream->readSigned(8);
    mChoice3 = stream->readSigned(8);
}

void cNetLobbyLeaveMessage::write(cBitStream* stream) const {

}

void cNetLobbyPlayerInfoMessage::write(cBitStream* stream) const {
    stream->writeBit(mInfo.mValid);
    if (mInfo.mValid) {
        stream->writeBitArray(mInfo.mName, 384);
        stream->writeFloat(mInfo.mSkill);
        stream->writeFloat(mInfo.mUncertainty);
        stream->writeBits(mInfo.mFinishedLevels0To9, 32);
        stream->writeBits(mInfo.mUnfinishedLevels0To9, 32);
        stream->writeBits(mInfo.mFinishedLevels10To19, 32);
        stream->writeBits(mInfo.mUnfinishedLevels10To19, 32);
        stream->writeBits(mInfo.mStat5Levels20To29, 32);
        stream->writeBits(mInfo.mFinishedLevels20To29, 32);
    }
}

void cNetLobbyEventMessage::write(cBitStream* stream) const {
    stream->writeBits(mType, 8);
    stream->writeBits(mArg, 8);
    stream->writeBit(mQuitLocal);
    stream->writeBit(mQuitRemote);
}

void cNetLobbyStateMessage::write(cBitStream* stream) const {
    stream->writeBits(mState, 8);
    stream->writeSigned(mChoice1, 8);
    stream->writeSigned(mChoice2, 8);
    stream->writeSigned(mChoice3, 8);
}

int cHitTestInterface::getHitTestFlags() {
    return 0;
}

