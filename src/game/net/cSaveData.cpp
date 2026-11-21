// Save data, game options and the control binding lists, with the static initialiser of gSaveData.
#include "game/net/mp_wrappers.h"
#include "game/version.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/sProbeQuery.h"
#include "game/net/cNetGame.h"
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
#include "game/net/cNetConnectionManager.h"
#include "game/net/cGame.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cSaveData.h"
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"
#include "game/net/net_calls.h"
#include "game/net/netheap.h"
#include "game/net/cNetLobbyLink.h"
#include "game/net/cNetSlotVacateMessageBase.h"
#include "game/net/cNetSlotOccupantMessageBase.h"
#include "game/net/cNetSlotRequestMessageBase.h"
#include "game/net/cNetSkillMessageBase.h"
#include "game/net/cNetSkirmishScoreMessageBase.h"
#include "game/net/cNetMissionCompleteMessageBase.h"
#include "game/net/cNetDestroyableKillMessageBase.h"
#include "game/net/cNetPickupRemoveMessageBase.h"
#include "game/net/cNetPickupDropMessageBase.h"
#include "game/net/cNetScatterShotMessageBase.h"
#include "game/net/cNetProjectileShotMessageBase.h"
#include "game/net/cNetDamageMessageBase.h"
#include "game/net/cNetBuildingStateMessageBase.h"
#include "game/net/cNetAirVehicleStateMessageBase.h"
#include "game/net/cNetCharacterStateMessageBase.h"
#include "game/net/cNetPathingMessageBase.h"
#include "game/net/cNetAirVehicleMotionMessageBase.h"
#include "game/net/cNetMotionMessageBase.h"
#include "game/net/cNetCoopMarkerAnswerMessageBase.h"
#include "game/net/cNetCoopMarkerPositionMessageBase.h"
#include "game/net/cNetCoopMarkerPlaceMessageBase.h"
#include "game/net/cNetCoopMarkerClearMessageBase.h"
#include "game/net/cNetThrowUnitMessageBase.h"
#include "game/net/cNetCutsceneSkipMessageBase.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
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
#include "game/net/cNetObjectMessage.h"
#include "game/net/cLoadProgressScope.h"
#include "game/engine_unit_calls.h"
#include "game/net/cLoadingScreen.h"
#include "game/cFontTable.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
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
#include "game/cLog.h"
#include "game/soundEngine.h"
#include "game/video.h"

extern u32 gBindingHighRangeFrom;
extern u32 gBindingHighRangeTo;
extern u32 gBindingLowRangeTo;
extern u32 gBindingHighWideRangeFrom;
extern u32 gBindingLowWideRangeTo;
extern u32 gBindingHighWideRangeTo;
extern u32 gBindingLowRangeFrom;
extern u32 gBindingLowWideRangeFrom;
extern u8 gWideScreen;          // 16:9 flag
extern u8 gControlsNoTransferYet;
extern f32 gCoVoiceVolume;           // volume 2
extern f32 gMusicVolume;           // volume 0
extern f32 gSfxVolume;           // volume 1
extern cStreamPlayer* gStreamPlayer;

// sBindingRow (cControlBindingList.h) with its 30 words as five inputs of 6 words
struct sBindingInputDef {
    u32 mKind;
    f32 mMin;
    f32 mMax;
    u32 mKey;
    void* mpA;
    void* mpB;
};

struct sBindingRowDef {
    u32 mType;
    u32 mSub;
    sBindingInputDef mInputs[5];
};

extern const sBindingRowDef sBindingRowsRemoteAlt[0x14];
extern const sBindingRowDef sBindingRowsRemoteMain[0x54];
extern const sBindingRowDef sBindingRowsDefaultAlt[0x1A];

// 20 rows
const sBindingRowDef sBindingRowsRemoteAlt[0x14] = {
    {0x60, 0x3C, {{0x11}, {0xC}}},
    {0x6A, 0x2E, {{0x11}, {0xC}}},
    {0x69, 0x2D, {{0x11}, {0xC}}},
    {0x63, 0x38, {{0x11}, {0xC}}},
    {0x64, 0x39, {{0x11}, {0xC}}},
    {0x6C, 0x35, {{3, 0.0f, 0.0f, 0x35}, {0x11}, {0xC}}},
    {0x6B, 0x39, {{0x11}, {0xC}}},
    {0x6D, 0x2A, {{1, 50.0f}, {0xC}}},
    {0x6E, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x6F, 0x29, {{1, 50.0f}, {0xC}}},
    {0x70, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x71, 0x2C, {{1, 50.0f}, {0xC}}},
    {0x72, 0x2C, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x73, 0x3A, {{4, 0.0f, 0.0f, 0x31}, {0x11}, {0xC}}},
    {0x61, 0x34, {{3, 0.0f, 0.0f, 0x33}, {3, 0.0f, 0.0f, 0x31}, {3, 0.0f, 0.0f, 0x32}, {0x11}, {0xC}}},
    {0x74, 0x32, {{0x11}, {0xC}}},
    {0x75, 0x31, {{0x11}, {0xC}}},
    {0x65, 0x2A, {{1, 50.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x34}, {0xC}}},
    {0x66, 0x2A, {{1, 50.0f, 100.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x33}, {0xC}}},
    {0x77, 0x3B, {{0x11}, {0xC}}},
};

// 84 rows
const sBindingRowDef sBindingRowsRemoteMain[0x54] = {
    {0x32, 0x38, {{0xC}}},
    {0x33, 0x38, {{0xC}}},
    {0x3E, 0x38, {{0x11}, {0xC}}},
    {0x8B, 0x38, {{0xC}}},
    {0x8C, 0x3C, {{0xC}}},
    {0x87, 0x35, {{0xC}}},
    {0x88, 0x3A, {{0xC}}},
    {0x34, 0x39, {{0xC}}},
    {0x35, 0x39, {{0x11}, {0xC}}},
    {0x37, 0x39, {{4, 0.0f, 0.0f, 0x2D}, {0x11}, {0xC}}},
    {0x3F, 0x39, {{0x11}, {0xC}}},
    {0x2B, 0x35, {{0xC}}},
    {0x2C, 0x35, {{0xC}}},
    {0x2E, 0x3B, {{0xC}}},
    {0x2D, 0x3A, {{0xC}}},
    {0x21, 0x2B, {{1, 10.0f}, {0xC}}},
    {0x1F, 0x2B, {{1, 90.0f, 100.0f}, {0xC}}},
    {0x27, 0x2C, {{1, 5.0f}, {0xC}}},
    {0x26, 0x2C, {{1, 95.0f, 100.0f}, {0xC}}},
    {0x3B, 0x2E, {{0xC}}},
    {0x3C, 0x2D, {{0xC}}},
    {0x3D, 0x37, {{0xC}}},
    {0x12, 0x2A, {{1, 50.0f}, {0xC}}},
    {0x13, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x14, 0x29, {{1, 50.0f}, {0xC}}},
    {0x15, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x18, 0x2A, {{1, 50.0f}, {0xC}}},
    {0x19, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x16, 0x29, {{1, 50.0f}, {0xC}}},
    {0x17, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x1B, 0x38, {{0xC}}},
    {0x1C, 0x39, {{0x11}, {0xC}}},
    {0, 0x2A, {{1, 50.0f}, {0xC}}},
    {1, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {6, 0x29, {{1, 50.0f}, {0xC}}},
    {7, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {4, 0x2A, {{1, 50.0f}, {0xC}}},
    {5, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {9, 0x2A, {{1, 50.0f}, {0xC}}},
    {0xA, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0xB, 0x2D, {{0xC}}},
    {8, 0x39, {{0xC}}},
    {0x40, 0x31, {{3, 0.0f, 0.0f, 0x32}, {0xC}}},
    {0x43, 0x2A, {{1, 50.0f}, {0xC}}},
    {0x44, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x45, 0x29, {{1, 50.0f}, {0xC}}},
    {0x46, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x2F, 0x3B, {{0xC}}},
    {0x31, 0x3A, {{0xC}}},
    {0x41, 0x2E, {{0xC}}},
    {0x42, 0x37, {{0xC}}},
    {0x51, 0x38, {{0x11}, {0xC}}},
    {0x52, 0x39, {{0x11}, {0xC}}},
    {0x49, 0x2A, {{1, 50.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x34}, {0x11}, {0xC}}},
    {0x4A, 0x2A, {{1, 50.0f, 100.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x33}, {0x11}, {0xC}}},
    {0x4B, 0x29, {{1, 50.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x31}, {0x11}, {0xC}}},
    {0x4C, 0x29, {{1, 50.0f, 100.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x32}, {0x11}, {0xC}}},
    {0x4D, 0x29, {{1, 50.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x31}, {0xC}}},
    {0x4E, 0x29, {{1, 50.0f, 100.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x32}, {0xC}}},
    {0x4F, 0x36, {{0x11}, {0xC}}},
    {0x50, 0x37, {{0x11}, {0xC}}},
    {0x53, 0x3C, {{0x11}, {0xC}}},
    {0x56, 0x2E, {{0xC}}},
    {0x57, 0x2D, {{0xC}}},
    {0x58, 0x2E, {{0x11}, {0xC}}},
    {0x59, 0x2D, {{0x11}, {0xC}}},
    {0x5A, 0x3A, {{0x11}, {0xC}}},
    {0x5B, 0x3B, {{0x11}, {0xC}}},
    {0x5C, 0x35, {{0x11}, {0xC}}},
    {0x60, 0x3C, {{0x11}, {0xC}}},
    {0x7D, 0x2B, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x7C, 0x2B, {{1, 50.0f}, {0xC}}},
    {0x7B, 0x2C, {{1, 50.0f}, {0xC}}},
    {0x7A, 0x2C, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x78, 0x2A, {{1, 50.0f}, {0xC}}},
    {0x79, 0x2A, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x81, 0x29, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x80, 0x29, {{1, 50.0f}, {0xC}}},
    {0x7E, 0x36, {{0xC}}},
    {0x7F, 0x37, {{0xC}}},
    {0x82, 0x38, {{0x11}, {0xC}}},
    {0x83, 0x39, {{0x11}, {0xC}}},
    {0x85, 0x34, {{0xC}}},
    {0x86, 0x33, {{0xC}}},
};

// 26 rows
const sBindingRowDef sBindingRowsDefaultAlt[0x1A] = {
    {0x60, 4, {{0x11}, {0xC}}},
    {0x76, 6, {{0x11}, {0xC}}},
    {0x63, 0, {{0x11}, {0xC}}},
    {0x64, 1, {{0x11}, {0xC}}},
    {0x6C, 0, {{3, 0.0f, 0.0f, 0x35}, {0x11}, {0xC}}},
    {0x6D, 0x26, {{1, 50.0f}, {0xC}}},
    {0x6E, 0x26, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x6F, 0x25, {{1, 50.0f}, {0xC}}},
    {0x70, 0x25, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x71, 0x26, {{1, 50.0f}, {0xC}}},
    {0x72, 0x26, {{1, 50.0f, 100.0f}, {0xC}}},
    {0x65, 0xA, {{0xC}}},
    {0x66, 9, {{0xC}}},
    {0x67, 0x26, {{1, 50.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x34}, {0xC}}},
    {0x68, 0x26, {{1, 50.0f, 100.0f}, {2, 50.0f, 100.0f}, {3, 0.0f, 0.0f, 0x33}, {0xC}}},
    {0x21, 7, {{0xC}}},
    {0x1F, 8, {{0xC}}},
    {0x20, 9, {{0xC}}},
    {0x27, 0xA, {{0xC}}},
    {0x26, 9, {{0xC}}},
    {0x2E, 0, {{0xC}}},
    {0x2D, 0, {{0xC}}},
    {0x1D, 0x27, {{0xC}}},
    {0x30, 2, {{0xC}}},
    {0x87, 2, {{0xC}}},
    {0x88, 3, {{0xC}}},
};

// the words the rows below point to (their units define them; only the address is used here)

// the binding rows of the default mode (0x4F rows, patchRows edits them), u32 words as sBindingRow
// declares them: five inputs of 6 words (kind, min and max as float bits, key, two pointers) after mType / mSub
sBindingRow sBindingRowsDefaultMain[0x4F] = {
    {0x32, 1, {0xC}},
    {0x33, 1, {0xC}},
    {0x8B, 0, {0xC}},
    {0x8C, 6, {0xC}},
    {0x87, 2, {0xC}},
    {0x88, 3, {0xC}},
    {0x34, 0, {0xC}},
    {0x35, 0x23, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x36, 0x24, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x37, 0x23, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x38, 0x1A, {1, 0x42180000, 0, 0, 0, 0, 0xC}},
    {0x39, 0x1A, {1, 0x42780000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x3A, 0x1A, {1, 0x42300000, 0x42600000, 0, 0, 0, 0xC}},
    {0x2B, 0, {0xC}},
    {0x2C, 0, {0xC}},
    {0x2E, 0, {0xC}},
    {0x2D, 0, {0xC}},
    {0x30, 2, {0xC}},
    {0x62, 0, {3, 0, 0, 1, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x21, 7, {0xC}},
    {0x1F, 8, {0xC}},
    {0x20, 9, {0xC}},
    {0x23, 0x13, {0x12, 0, 0, 0x38, (u32)&gBindingLowRangeFrom, (u32)&gBindingLowRangeTo, 0xC}},
    {0x22, 0x13, {0x12, 0, 0, 0x38, (u32)&gBindingHighRangeFrom, (u32)&gBindingHighRangeTo, 0xC}},
    {0x24, 0x13, {0x12, 0, 0, 0x38, (u32)&gBindingHighWideRangeFrom, (u32)&gBindingHighWideRangeTo, 0xC}},
    {0x25, 0x13, {0x12, 0, 0, 0x38, (u32)&gBindingLowWideRangeFrom, (u32)&gBindingLowWideRangeTo, 0xC}},
    {0x27, 0xA, {0xC}},
    {0x26, 9, {0xC}},
    {0x3C, 0x25, {0xC}},
    {0x12, 0x26, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x13, 0x26, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x16, 0x25, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x17, 0x25, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x14, 0xB, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x15, 0xB, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x18, 0xC, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x19, 0xC, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x16, 0x25, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x17, 0x25, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x1B, 1, {0xC}},
    {0x1C, 0, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0, 0x26, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {1, 0x26, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {6, 0xB, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {7, 0xB, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {4, 0xC, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {5, 0xC, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {9, 0xC, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0xA, 0xC, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0xB, 3, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0xC, 0xB, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0xD, 0xB, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x10, 0x1A, {1, 0x42780000, 0x42C80000, 0, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x11, 0x1A, {1, 0x42180000, 0, 0, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0xF, 0x13, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0xE, 0x13, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x1D, 0x27, {0xC}},
    {0x1E, 0, {0xC}},
    {0x40, 0x28, {3, 0, 0, 0x32, 0, 0, 0xC}},
    {0x43, 0xC, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x44, 0xC, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x45, 0xB, {1, 0x42480000, 0, 0, 0, 0, 0xC}},
    {0x46, 0xB, {1, 0x42480000, 0x42C80000, 0, 0, 0, 0xC}},
    {0x51, 0, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x52, 1, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x49, 0x26, {1, 0x42480000, 0, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 0xA, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x4A, 0x26, {1, 0x42480000, 0x42C80000, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 9, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x4B, 0x25, {1, 0x42480000, 0, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 7, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x4C, 0x25, {1, 0x42480000, 0x42C80000, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 8, 0, 0, 0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x4D, 0x25, {1, 0x42480000, 0, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 7, 0, 0, 0xC}},
    {0x4E, 0x25, {1, 0x42480000, 0x42C80000, 0, 0, 0, 2, 0x42480000, 0x42C80000, 0, 0, 0, 3, 0, 0, 8, 0, 0, 0xC}},
    {0x53, 6, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x54, 4, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x55, 5, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x5A, 3, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x5D, 2, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x5E, 0x13, {0xC}},
    {0x76, 6, {0x11, 0, 0, 0, 0, 0, 0xC}},
    {0x60, 4, {0x11, 0, 0, 0, 0, 0, 0xC}},
};

// the row tables by mode and sub-mode cControlBindingList::fill picks
sBindingTable sBindingTablesRemote[2][2] = {{{(const sBindingRow*)sBindingRowsRemoteMain, 0x54}, {(const sBindingRow*)sBindingRowsRemoteAlt, 0x14}}, {{(const sBindingRow*)sBindingRowsRemoteMain, 0x54}, {(const sBindingRow*)sBindingRowsRemoteAlt, 0x14}}};
sBindingTable sBindingTablesDefault[2][2] = {{{(const sBindingRow*)sBindingRowsDefaultMain, 0x4F}, {(const sBindingRow*)sBindingRowsDefaultAlt, 0x1A}}, {{(const sBindingRow*)sBindingRowsDefaultMain, 0x4F}, {(const sBindingRow*)sBindingRowsDefaultAlt, 0x1A}}};

// ---- save data, options and control bindings ----

const char* gNandRootPath = "/";
const char* gNandSaveFileName = "BWii.dat";

cControlBindingList::cControlBindingList() {
    memset(mRows, 0, sizeof(mRows));
    mCount = 0;
}

bool cControlBindingList::fill(u32 mode, u32 sub) {
    mCount = 0;
    memset(mRows, 0, sizeof(mRows));
    mMode = mode;
    mSub = sub;
    const sBindingTable* table;
    if (mpOwner->mpHandle) {
        if (!padIsDevType3(mpOwner->mpHandle)) {
            table = &sBindingTablesDefault[mMode][sub];
        } else {
            table = &sBindingTablesRemote[mMode][sub];
        }
    } else {
        table = &sBindingTablesRemote[mode][sub];
    }
    while (mCount < table->mCount) {
        mRows[mCount] = table->mpRows[mCount];
        mCount++;
    }
    return true;
}

bool cControlBindingList::refill(u32 sub) {
    return fill(mMode, sub);
}

bool cControlBindingList::patchRows() {
    for (int i = 0; i < 0x4F; i++) {
        if (sBindingRowsDefaultMain[i].mType == 0x2D) {
            sBindingRowsDefaultMain[i].mSub = 3;
        }
    }
    return fill(mMode, mSub);
}

bool cControlBindingList::fillAgain(u32 mode, u32 sub) {
    return fill(mode, sub);
}

bool cControlBindingList::refillAgain(u32 sub) {
    return refill(sub);
}

extern "C" void controlsReapplyTransferFlag() {
    controlsSetTransferFlag(gControlsNoTransferYet);
}

extern "C" void controlsSetTransferFlag(u8 value) {
    gControlsNoTransferYet = value;
}

void cPlayerInput::update() {
    controlFilterApplyBindings(this, mControls, mpHandle, mpBindings, mpBindings->mCount);
}

cMissionStats::cMissionStats()
    : mByte0(0), mByte1(0), mByte2(0), mByte3(0), mTime(0.0f), mCount(0), mMask(0) {}

bool cMissionStats::isSet(int bit) const {
    return (mMask & (1 << bit)) != 0;
}

void cMissionStats::set(int bit) {
    u32 flag = 1 << bit;
    if (mMask & flag) {
        return;
    }
    mMask |= flag;
    mCount++;
}

cGameOptions::cGameOptions() {
    init(false);
}

void cGameOptions::init(bool apply) {
    mVolume0 = 25;
    mVolume1 = 31;
    mVolume2 = 25;
    mFlags = 3;
    mRumble = 0;
#if BUILD_VERSION == BW2_JP
    mLanguage = 5;      // JP: Japanese
#else
    mLanguage = 0;
#endif
#if BUILD_VERSION >= BW2_EU
    mFlags |= 2;
#endif
    if (apply) {
        resetLanguage();
        readAspect();
        readSoundMode();
    }
}

// The three volume bytes become floats for the sound system.

void cGameOptions::applyVolume0() {
    gMusicVolume = mVolume0 / 31.0f;
    if (gStreamPlayer) {
        streamPlayerSetStereoBVolume(gStreamPlayer, gStreamPlayer->mField18);
    }
}

void cGameOptions::applyVolume1() {
    gSfxVolume = mVolume1 / 31.0f;
}

void cGameOptions::applyVolume2() {
    gCoVoiceVolume = mVolume2 / 31.0f;
}

void cGameOptions::reserved0() {}
void cGameOptions::reserved1() {}
void cGameOptions::reserved2() {}
void cGameOptions::refreshRumble() {
    applyRumble();
}
void cGameOptions::reserved4() {}
void cGameOptions::reserved5() {}

void cGameOptions::readAspect() {
    int ratio = SCGetAspectRatio();
    if (ratio != 1) {
        mFlags &= ~0x8;
    } else {
        mFlags |= 0x8;
    }
}

void cGameOptions::applyAspect() {
    readAspect();
    if (((mFlags >> 3) & 1) != 1) {
        videoSetWideScreen(0);
        gWideScreen = 0;
    } else {
        videoSetWideScreen(1);
        gWideScreen = 1;
    }
}

void cGameOptions::applyRumble() {
    if (gPlayerControllers && gPlayerControllers->mpPlayer[0]) {
        gPlayerControllers->mpPlayer[0]->mRumble = mRumble;
    }
}

void cGameOptions::readSoundMode() {
    switch (SCGetSoundMode()) {
        case 0:
        default:
            mFlags &= ~0x30;
            break;
        case 1:
            mFlags = (mFlags & ~0x30) | 0x10;
            break;
        case 2:
            mFlags = (mFlags & ~0x30) | 0x20;
            break;
    }
}

void cGameOptions::applySound() {
    readSoundMode();
    u8 mode = (mFlags & 0x20) ? 2 : mBits.stereo;
    switch (mode) {
        case 0:
        default:
            soundApplyAXOutputMode(2);
            break;
        case 1:
            soundApplyAXOutputMode(0);
            break;
        case 2:
            soundApplyAXOutputMode(4);
            break;
    }
}

void cGameOptions::resetLanguage() {
#if BUILD_VERSION == BW2_JP
    mLanguage = 5;      // JP: always Japanese
#elif BUILD_VERSION >= BW2_EU
    // EU: the language follows the console's
    switch (SCGetLanguage()) {
        case 0:  // Japanese
            mLanguage = 5;
            break;
        case 1:  // English
        default:
            mLanguage = 0;
            break;
        case 2:  // German
            mLanguage = 2;
            break;
        case 3:  // French
            mLanguage = 1;
            break;
        case 4:  // Spanish
            mLanguage = 3;
            break;
        case 5:  // Italian
            mLanguage = 4;
            break;
        case 6:  // Dutch
            mLanguage = 0;
            break;
    }
#else
    mLanguage = 0;
#endif
}

void cGameOptions::applyAll() {
    applyVolume0();
    applyVolume1();
    applyVolume2();
    reserved0();
    reserved1();
    reserved2();
    refreshRumble();
    reserved4();
    reserved5();
    applyAspect();
    applyRumble();
    applySound();
}

void cSaveProfile::reset() {
    init(false);
}

void cSaveProfile::init(bool apply) {
    mMap = 0;
    mLevelsDone = 0;
    mTime = 0.0f;
    mMissionsAttempted = 0;
    mMissionsCompleted = 0;
    mFMVOutSeen = 0;
    mUnlockFlags = 0;
    mUnlockSeenFlags = 0;
    mOptions.init(apply);
    memset(mRecords, 0, sizeof(mRecords));
    memset(mName, 0, 9);
}

void cSaveProfile::setName(const wchar_t* name) {
    wideStrncpy(mName, name, 9);
    mName[8] = 0;
}

void cSaveFile::init(bool apply) {
    mVersion = 2.0f;
    for (int i = 0; i < 3; i++) {
        mProfiles[(u8)i].init(apply);
    }
}

cMissionResults::cMissionResults() {
    memset(this, 0, sizeof(*this));
}

cSaveData::cSaveData()
    : mStatus(0), mCurrentProfile(0), mTimeStep(0.0f), mpFile(0), mReasonForDefeat(0), mMPUnlockStatus(0), mLastRank(0), mbRankIncreased(0), mbRankDecreased(0),
      mbWANMode(0), mHighestMissionAttempted(0), mCardStatus(-1), mCheckpointNum(-1), mbGameSaveValid(0), mbCheckpointSaveValid(0), mGeneralPurposeFlags(0) {}

void cSaveData::initFile() {
    if (mpFile) {
        mpFile->init(mCardStatus != 0);
    }
}

bool cSaveData::prepare() {
    do {
        mCardStatus = SCCheckStatus();
    } while (mCardStatus == 1);
    if (mCardStatus == 2) {
        mCardStatus = -1;
    }
    if (!mpFile) {
        mpFile = (cSaveFile*)heapAlloc(0x544, 0, 4);
    }
    if (!mpFile) {
        return false;
    }
    initFile();
    return true;
}

int cSaveData::fileCmd2() {
    if (gNandQueue.postRead(gNandSaveFileName, mpFile, 0x544)) {
        return gNandQueue.postPath6(gNandRootPath);
    }
    return 0;
}

int cSaveData::fileCmd1() {
    if (gNandQueue.postCreateWithBanner(gNandSaveFileName, mpFile, 0x544)) {
        return gNandQueue.postPath6(gNandRootPath);
    }
    return 0;
}

int cSaveData::fileCmd3() {
    if (gNandQueue.postWrite(gNandSaveFileName, mpFile, 0x544)) {
        return gNandQueue.postPath6(gNandRootPath);
    }
    return 0;
}

int cSaveData::fileCmd4() {
    if (gNandQueue.postDeleteWithBanner(gNandSaveFileName)) {
        return gNandQueue.postPath6(gNandRootPath);
    }
    return 0;
}

void cSaveData::setRecord(u8 index) {
    cMissionStats* record = mpFile->mProfiles[mCurrentProfile].record(index);
    if (!record) {
        return;
    }
    record->mByte0 = mCursor.mByte0;
    record->mByte1 = mCursor.mByte1;
    record->mByte2 = mCursor.mByte2;
    record->mByte3 = mCursor.mByte3;
    record->mTime = mCursor.mTime;
    record->mCount = mCursor.mCount;
    record->mMask = mCursor.mMask;
    if (index != 0) {
        f32 step = mTimeStep;
        mpFile->mProfiles[mCurrentProfile].mTime += step;
    }
}

void cSaveData::getRecord(u8 index) {
    cMissionStats* record = mpFile->mProfiles[mCurrentProfile].record(index);
    if (!record) {
        return;
    }
    mCursor.mByte0 = record->mByte0;
    mCursor.mByte1 = record->mByte1;
    mCursor.mByte2 = record->mByte2;
    mCursor.mByte3 = record->mByte3;
    mCursor.mTime = record->mTime;
    mCursor.mCount = record->mCount;
    mCursor.mMask = record->mMask;
}

int cSaveData::totalCount() {
    int total = 0;
    cSaveProfile& profile = mpFile->mProfiles[mCurrentProfile];
    for (int i = 1; i < 24; i++) {
        cMissionStats* record = profile.record(i);
        if (record) {
            total += record->mCount;
        }
    }
    return total;
}

inline cSaveData::~cSaveData() {}

// (static initialiser)
cSaveData gSaveData;
