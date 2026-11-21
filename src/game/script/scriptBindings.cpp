// The script bindings: the Lua heap, the script threads, and the C functions the mission and frontend scripts call
#include "game/cObject.h"
#include "game/cLuaScriptThread.h"
#include "game/sControlSlot.h"
#include "game/script_functions.h"
#include "game/script_lua_api.h"
#include "game/msgQueue.h"
#include "game/pathTileGrid.h"
#pragma sym on
#include "game/script_calls.h"
#include "game/sUnitGroupData.h"
#pragma sym off
#include "game/scalar_ops.h"
#include "MSL/math.h"
#include "game/collision_box_calls.h"
#include "game/cAnimatedModel.h"
#include "game/cWorldRenderer.h"
#include "game/cCutsceneSkip.h"
#include "game/cFrontendPageStack.h"
#include "game/cLog.h"
#include "game/net/libc.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/sLuaHeap.h"
#include "game/net/sProbe.h"
#include "game/net/cNetObject.h"
#include "game/cObjectId.h"
#include "game/cObjectIdRef.h"
#include "game/kuju_ps.h"
#include "game/sLockedCache.h"
#include "game/cReflectionManager.h"
#include "game/cReflectedUnitGroup.h"

#include "game/cUnit.h"
#include "game/cHUD.h"
#include "game/cUnitCarrier.h"
#include "game/cCapturePoint.h"
#include "game/cMapZone.h"
#include "game/cDamageZone.h"
#include "game/cEffectManager.h"
#include "game/sVector4.h"
#include "game/cMatrix4x4.h"
#include "game/fastSqrt.h"
#include "game/vec_ops.h"
#include "game/cAmbientAreaPointSound.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cMissionData.h"
#include "game/cGUIListBoxWidget.h"
#include "game/cFxStringBuf.h"
#include "game/cScriptSprite.h"
#include "game/cScriptedSound.h"
#include "game/cScriptedEffect.h"
#include "game/cSprite.h"
#include "game/cFrontendRect.h"
#include "game/cFrontendSprite.h"
#include "game/cFrontendTexture.h"
#include "game/cFrontendTextBox.h"
#include "game/cLevelLoader.h"
#include "game/net/cMoviePlayer.h"
#include "game/cCamera.h"
#include "game/cCameraBase.h"
#include "game/net/event_ids.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cUnloadPassengersOrderMessage.h"
#include "game/net/cBraceOrderMessage.h"
#include "game/net/cCowerOrderMessage.h"
#include "game/net/sNetServerEntry.h"
#include "game/net/cKNETWiiSession.h"
#include "game/net/cIdleOrderMessage.h"
#include "game/net/cGuardPositionOrderMessage.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/gNoObject.h"
#include "game/cTroop.h"
#pragma sym on
#include "game/net/cSpawnMessage.h"
#include "game/net/cDespawnMessage.h"
#pragma sym off
#include "game/cDamagedMessage.h"
#include "game/cPickupReflected.h"
#include "game/cFixedPoolLists.h"
#include "game/cStreamPlayer.h"
#include "game/cStereoAdpcmStream.h"
#include "game/cMusicPlaylist.h"
#include "game/cDestroyableObject.h"
#include "game/cGlobalScriptEntity.h"
#pragma sym on
#include "game/net/cAIAttackStyleMessage.h"
#include "game/net/cAIMoveStyleMessage.h"
#pragma sym off
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cLandOrderMessage.h"
#include "game/cWaypoint.h"
#include "game/cAirVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cObjective.h"
#include "game/cObjectiveMarker.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/cUnitGroupFilter.h"
#include "game/net/cSubmarineDiveMessage.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/cBeachOrderMessage.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cObjectPoolList.h"
#include "game/cCharacter.h"
#include "game/cBuildingImp.h"
#include "game/cStrategicInstallation.h"
#include "game/cFontTable.h"
#include "game/net/sFont.h"
#include "game/cScriptedEffectBase.h"
#include "game/cGroundProbe.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/cControllerTable.h"

// `new (pool) T(...)` on the effect instances' pool (gScriptedEffectPoolList)
inline void* operator new(unsigned long size, cScriptedEffectPoolList& pool) {
    return pool.alloc(size);
}

inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

#define GAME_DEG_TO_RAD (3.14159265f / 180.0f)
#define GAME_RAD_TO_DEG 57.295776f

// Scales a row's xyz to length 1 (to 0 when shorter than 1e-6).
static inline void normalizeRow(f32* v) {
    f32 length = psSqrtNewton(psLengthSq3(v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v[0] *= scale;
        v[1] *= scale;
        v[2] *= scale;
    } else {
        v[0] = v[1] = v[2] = 0.0f;
    }
}

// Scales a row's xyz to length 1 (to 0 when shorter than 1e-6), the length through psLengthSq3Keep.
static inline void normalizeRowKeep(f32* v) {
    f32 length = psSqrtNewton(psLengthSq3(v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v[0] *= scale;
        v[1] *= scale;
        v[2] *= scale;
    } else {
        v[0] = v[1] = v[2] = 0.0f;
    }
}

static inline void normalizeRowKeepNewton(f32* v) {
    f32 length = vecLength(v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v[0] *= scale;
        v[1] *= scale;
        v[2] *= scale;
    } else {
        v[0] = v[1] = v[2] = 0.0f;
    }
}

static inline void normalizeRowKeepAssigned(f32* v) {
    f32 length = psSqrtNewton(psLengthSq3(v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v[0] *= scale;
        v[1] *= scale;
        v[2] *= scale;
    } else {
        v[0] = v[1] = v[2] = 0.0f;
    }
}

// The strings' characters as the bindings read them: straight from the rep
static inline const u16* bufChars(const cFxStringBuf& string) {
    return string.mpRep ? string.mpRep->mpChars : fxEmptyString16();
}

static inline const char* str8Chars(const cFxString8& string) {
    return string.mpRep ? (const char*)string.mpRep->mpChars : fxEmptyString8();
}

// copyTo with bufChars
static inline void copyBufTo(const cFxStringBuf& string, char* out, u32 capacity) {
    u32 i;
    bool done;
    done = false;
    i = 0;
    while (i <= string.length() && i < capacity && !done) {
        *out = bufChars(string)[i];
        if (*out == 0) {
            done = true;
        }
        ++out;
        ++i;
    }
}

// A table of constants: a name row, its {name, value} rows, an empty row; the list ends with a null name.
struct sScriptConstant {
    const char* mName;
    u32 mValue;
};

// Strings no code refers to any more, kept in these tables.
// The unit type names (cf. the GTYPE_ constants).
const char* sUnitTypeNames[] = {
    "STRATOFORTRESS", "TRANSPORT", "DREADNAUGHT", "BATTLESHIP", "SUBMARINE", "BATTLESTATION", "ANTI_AIR",
    "ARTILLARY", "HEAVY_TANK", "LIGHT_TANK", "HEAVY_TRANSPORT", "LIGHT_TRANSPORT", "VET_ANTI_AIR", "VET_ANTI_ARMOUR"
};

// Keys of the registry entries (light userdata) and names of the metamethod handlers (global functions).
u32 sOutOfBoundsSeconds = 2;
u16 sOutOfBoundsText2 = 0xFFFF;
const char* sRealTable = "realtable";
const char* sConstMt = "const_mt";
const char* sReadOnlyMt = "readonly_mt";
const char* sNetVarsMt = "netvars_mt";
const char* sNetVarsPlayer = "netvars_player";
const char* sUnitGroupMt = "unitgroup_mt";
const char* sUnitGroupGCHandler = "UnitGroupGarbageCollectionHandler";
const char* sGlobalIndexHandler = "GlobalIndexHandler";
const char* sGlobalNewIndexHandler = "GlobalNewIndexHandler";
const char* sConstantTableIndexHandler = "ConstantTableIndexHandler";
const char* sConstantTableNewIndexHandler = "ConstantTableNewIndexHandler";
const char* sReadOnlyTableIndexHandler = "ReadOnlyTableIndexHandler";
const char* sReadOnlyTableNewIndexHandler = "ReadOnlyTableNewIndexHandler";
const char* sNetVariableTableIndexHandler = "NetVariableTableIndexHandler";
const char* sNetVariableTableNewIndexHandler = "NetVariableTableNewIndexHandler";
const char* sIndex = "__index";
const char* sNewIndex = "__newindex";
const char* sGc = "__gc";
const char* sNetVariable = "netvariable";

// Unused space beside the Lua heap.
u8 gLuaHeapLeadSpace[0x258];
sLuaHeap gLuaHeap;
u8 gLuaHeapTailSpace[0x30];
static void* sReserveBlocks[128];
// The type ids of the order classes (event_ids.h): guard and id of each class's inline typeId.
s32 gAttackTargetOrderMessageTypeId;
s8 gAttackTargetOrderMessageTypeIdGuard;
s32 gFollowObjectOrderMessageTypeId;
s8 gFollowObjectOrderMessageTypeIdGuard;
s32 gEnterVehicleOrderMessageTypeId;
s8 gEnterVehicleOrderMessageTypeIdGuard;
s32 gGoToAreaOrderMessageTypeId;
s8 gGoToAreaOrderMessageTypeIdGuard;
s32 gBeachOrderMessageTypeId;
s8 gBeachOrderMessageTypeIdGuard;
s32 gEnterCapturePointOrderMessageTypeId;
s8 gEnterCapturePointOrderMessageTypeIdGuard;
s32 gUnloadPassengersOrderMessageTypeId;
s8 gUnloadPassengersOrderMessageTypeIdGuard;
s32 gGuardPositionOrderMessageTypeId;
s8 gGuardPositionOrderMessageTypeIdGuard;
s32 gStopAndGuardOrderMessageTypeId;
s8 gStopAndGuardOrderMessageTypeIdGuard;
s32 gBraceOrderMessageTypeId;
s8 gBraceOrderMessageTypeIdGuard;
s32 gCowerOrderMessageTypeId;
s8 gCowerOrderMessageTypeIdGuard;
s32 gIdleOrderMessageTypeId;
s8 gIdleOrderMessageTypeIdGuard;

#pragma sym on
#include "game/net/cAIDodgeMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/cItemCountVisitor.h"
#include "game/cPostMessageVisitor.h"
#include "game/cPlayerTroopCountVisitor.h"
#include "game/cArmyAllegiance.h"
bool sAbortScripts;                                         // (cLuaScriptThread.cpp sets it)
cLuaScriptThread* gCurrentThread;
s16 gRadioSuppressCount;                                           // (radioMessages reads it)
int sInitialising;
static u32 sLuaHeapFree;
s32 gTargetedObjectId = gNoObject[0];                            // GetTargetedObject's id
static f32 sTimerEnd;
u8 gShowTimer;                                            // ShowTimer's flag (cNetLobby, cNetPlayerUnits)
u32 sOutOfBoundsText;                                       // (cHUDMessagesPage)
static u32 sOutOfBoundsStyle;
static cObjectId sOutOfBoundsSpeaker = {gNoObject[0]};
static s32 sTmpStore;
static u32 sNumReserveBlocks;
static bool sInGarbageCollect;
bool sGlobeViewValid;                                          // gGlobeView holds a view

static void createMetatables(lua_State* L);
static int registerFunctions(lua_State* L, const luaL_reg* functions);
static void registerConstants(lua_State* L, const sScriptConstant* constant);
static void createNetVariables(lua_State* L);
static void pushPlayerName(lua_State* L, int player);
static sUnitGroup* getGroup(lua_State* L, int idx);
static sUnitGroup* newGroup(lua_State* L);
static int callHook(lua_State* L);
static void setTableNumber(lua_State* L, lua_Number value, int key, int table);
static void setFieldNumber(lua_State* L, const char* key, lua_Number value, int table);
static void commandCheck(lua_State* L);
static void checkArmyAuthority(lua_State* L, int army);
static void checkUnitAuthority(lua_State* L, cUnit* unit);
static void checkPlayerAuthority(lua_State* L, u32 player);
static bool storeNetVariable(lua_State* L, int player, const char* name);
void setTimer(f32 seconds);

// The bindings.
int CreateGroup(lua_State* L);
int CopyGroup(lua_State* L);
int EndFrame(lua_State* L);
int IsInRange(lua_State* L);
int GetRange(lua_State* L);
int GetKiller(lua_State* L);
int FindDeadUnit(lua_State* L);
int ReviveDeadUnit(lua_State* L);
int IsReadyToRevive(lua_State* L);
int WillReviveInGuard(lua_State* L);
int Vanish(lua_State* L);
int SetCamera(lua_State* L);
int CameraFade(lua_State* L);
int CameraSetTarget(lua_State* L);
int CameraSetFOV(lua_State* L);
int CameraShake(lua_State* L);
int CameraSetWaypoint(lua_State* L);
int CameraGetLastWaypointCount(lua_State* L);
int CameraSetPanTiltLimits(lua_State* L);
int SetHudState(lua_State* L);
int SetTutorialItemSolid(lua_State* L);
int ActivateTutorialWarning(lua_State* L);
int GetHudState(lua_State* L);
int ResetCommandBar(lua_State* L);
int SetHUDMultiplePlayerArmies(lua_State* L);
int RepositionSkirmishScoreBoxes(lua_State* L);
int FollowUnit(lua_State* L);
int GoToArea(lua_State* L);
int SetFogColour(lua_State* L);
int SetDistortionEffect(lua_State* L);
int SetUnitShadowDistance(lua_State* L);
int SetCharacterAnimUpdateLOD(lua_State* L);
int Spawn(lua_State* L);
int Teleport(lua_State* L);
int GetTime(lua_State* L);
int GetUnitInSeat(lua_State* L);
int FreezePlayer(lua_State* L);
int UnfreezePlayer(lua_State* L);
int GetRandom(lua_State* L);
int DebugOut(lua_State* L);
int DebugOutTTY(lua_State* L);
int DebugBreak(lua_State* L);
int PauseMenuHandler(lua_State* L);
int PlayVideo(lua_State* L);
int IsVideoFinished(lua_State* L);
int TriggerMessage(lua_State* L);
int PhoneMessage(lua_State* L);
int PhoneMessageWithObjective(lua_State* L);
int OutOfBoundsMessageInfo(lua_State* L);
int PauseMessage(lua_State* L);
int ClearMessageQueue(lua_State* L);
int SetMissionRatings(lua_State* L);
int SetMissionMinMaxTime(lua_State* L);
int SetMissionTime(lua_State* L);
int SetMissionPowerObjectives(lua_State* L);
int SetMissionTechObjectives(lua_State* L);
int SetObjectivesResult(lua_State* L);
int GetObjectivesResult(lua_State* L);
int SetArmyAllegianceForScoring(lua_State* L);
int GetMissionEnded(lua_State* L);
int GetMissionWon(lua_State* L);
int GetMissionLost(lua_State* L);
int SetNetworkMissionComplete(lua_State* L);
int NetworkGameOver(lua_State* L);
int SetSkirmishScoreLocked(lua_State* L);
int IsNetworkHost(lua_State* L);
int IsNetworkPlayer(lua_State* L);
int SetWANMode(lua_State* L);
int GetWANMode(lua_State* L);
int GetLevelGameType(lua_State* L);
int GetNumOfGameType(lua_State* L);
int GetTotalNumberLevels(lua_State* L);
int BlockHomebutton(lua_State* L);
int UnblockHomebutton(lua_State* L);
int GetTotalFrames(lua_State* L);
int GetFrameNum(lua_State* L);
int SaveCheckpoint(lua_State* L);
int RestoreCheckpoint(lua_State* L);
int GetCheckpointNum(lua_State* L);
int StopMusic(lua_State* L);
int CheckMusicFinished(lua_State* L);
int StopVO(lua_State* L);
int CheckVOFinished(lua_State* L);
int WaitFor(lua_State* L);
int WaitForNoPause(lua_State* L);
int IsOnFire(lua_State* L);
int CombineFlags(lua_State* L);
int ShakeCamera(lua_State* L);
int AddRadarEdgeObject(lua_State* L);
int RemoveRadarEdgeObject(lua_State* L);
int GetObjectZPosition(lua_State* L);
int GetObjectXPosition(lua_State* L);
int CopyCameraPos(lua_State* L);
int IsInRectangle(lua_State* L);
int GetActionState(lua_State* L);
int GetPrimaryActionTarget(lua_State* L);
int IsAttacking(lua_State* L);
int GetAttackTarget(lua_State* L);
int GetPrimaryActionState(lua_State* L);
int GetActivity(lua_State* L);
int GetContainerOf(lua_State* L);
int GetMovementState(lua_State* L);
int GetHealthPercent(lua_State* L);
int StopCapturePointSounds(lua_State* L);
int SetCapturePointHeight(lua_State* L);
int GetFriendlyArmy(lua_State* L);
int GetEnemyArmy(lua_State* L);
int ResetHealthAndScoreTotals(lua_State* L);
int StoreHealthAndScoreTotals(lua_State* L);
int AddStoredHealthAndScoreTotals(lua_State* L);
int Measure(lua_State* L);
int SetHealthPercent(lua_State* L);
int SetIgnoreScript(lua_State* L);
int EnterVehicle(lua_State* L);
int PutUnitInVehicle(lua_State* L);
int EnableControllerItem(lua_State* L);
int RegisterReflectionId(lua_State* L);
int SetRadarFlashBlip(lua_State* L);
int NumItemsInWorld(lua_State* L);
int ListScoringUnits(lua_State* L);
int NumPassengersInUnit(lua_State* L);
int IsPassengerInUnit(lua_State* L);
int GetTargetedObject(lua_State* L);
int SetAutoTransferable(lua_State* L);
int NumMessagesInQueue(lua_State* L);
int AllPlayerUnitsDead(lua_State* L);
int GetPlayerTransferred(lua_State* L);
int ClearPlayerTransferred(lua_State* L);
int SetDamageZoneDamage(lua_State* L);
int SetNogoZone(lua_State* L);
int UnitGroupGarbageCollectionHandler(lua_State* L);
int BuildType(lua_State* L);
int sin(lua_State* L);
int cos(lua_State* L);
int tan(lua_State* L);
int mod(lua_State* L);
int sqrt(lua_State* L);
int abs(lua_State* L);
int ceil(lua_State* L);
int floor(lua_State* L);
int rint(lua_State* L);
int IsFrontend(lua_State* L);
#if BUILD_VERSION >= BW2_EU
int SetAttractMode(lua_State* L);
#endif
int UpdatePage(lua_State* L);
int RenderPage(lua_State* L);
int ClosePage(lua_State* L);
int SetListBoxData(lua_State* L);
int OpenTexture(lua_State* L);
int RenderTexture(lua_State* L);
int CloseTexture(lua_State* L);
int GetSprite(lua_State* L);
int PlaySound(lua_State* L);
int ZDepthSprite(lua_State* L);
int MoveSprite(lua_State* L);
int ScaleSprite(lua_State* L);
int RotateSprite(lua_State* L);
int FadeSprite(lua_State* L);
int DrawSprite(lua_State* L);
int StartAnimatingSprite(lua_State* L);
int StopAnimatingSprite(lua_State* L);
int SetFrameSprite(lua_State* L);
int OpenSprite(lua_State* L);
int RenderSprite(lua_State* L);
int CloseSprite(lua_State* L);
int RenderRect(lua_State* L);
int RunLevel(lua_State* L);
int ReportMemUsage(lua_State* L);
int TriggerGarbageCollect(lua_State* L);
int GetPersistentData(lua_State* L);
int GetCoinCountForMission(lua_State* L);
int GetTotalCoinCount(lua_State* L);
int GetReasonForDefeatStringID(lua_State* L);
int SetSelectedSlot(lua_State* L);
int SetCurrentLevel(lua_State* L);
int GetCurrentLevel(lua_State* L);
int SetLevelsDone(lua_State* L);
int GetLevelsDone(lua_State* L);
int GetLevelsAttemptedOrDone(lua_State* L);
int RegisterMissionAttempt(lua_State* L);
int GetSelectedSlot(lua_State* L);
int GetMissionData(lua_State* L);
int GetStoredMissionData(lua_State* L);
int SetMissionStatus(lua_State* L);
int GetMissionStatus(lua_State* L);
int TestMissionStatus(lua_State* L);
int IsBonusDone(lua_State* L);
int SetBonusDone(lua_State* L);
int GetSlotTime(lua_State* L);
int GetSlotTimeString(lua_State* L);
int Rumble(lua_State* L);
int ControlMode(lua_State* L);
int GetCardError(lua_State* L);
int ClearCardError(lua_State* L);
int ResetToIPL(lua_State* L);
int CheckSaveFile(lua_State* L);
int CreateSaveFile(lua_State* L);
int WriteSaveFile(lua_State* L);
int DeleteSaveFile(lua_State* L);
int CheckNANDResources(lua_State* L);
int SetCurrentMissionStats(lua_State* L);
int ClearCurrentMissionStats(lua_State* L);
int LoadCurrentMissionStats(lua_State* L);
int StartNewSlot(lua_State* L);
int GetMissionPowerData(lua_State* L);
int GetMissionTechniqueData(lua_State* L);
int GetMissionSpeedData(lua_State* L);
int NewSaveFile(lua_State* L);
int InitSettings(lua_State* L);
int EndSettings(lua_State* L);
int SetGameSaveValid(lua_State* L);
int GetGameSaveValid(lua_State* L);
int ApplySettings(lua_State* L);
int GetMusicVolume(lua_State* L);
int SetMusicVolumeS(lua_State* L);
int GetSFXVolume(lua_State* L);
int SetSFXVolume(lua_State* L);
int GetCOVoiceVolume(lua_State* L);
int SetCOVoiceVolume(lua_State* L);
int GetCOSubtitles(lua_State* L);
int SetCOSubtitles(lua_State* L);
int GetMovieSubtitles(lua_State* L);
int SetMovieSubtitles(lua_State* L);
int GetFollowMode(lua_State* L);
int SetFollowMode(lua_State* L);
int GetFieldToggle(lua_State* L);
int SetFieldToggle(lua_State* L);
int GetTutorialMode(lua_State* L);
int SetTutorialMode(lua_State* L);
int GetScreenRatio(lua_State* L);
int ControllerErrorMessages(lua_State* L);
int EnableControllerErrorMessages(lua_State* L);
int GetControllerErrorMessagesEnabled(lua_State* L);
int GetCursorPosition(lua_State* L);
int GetCursorRoll(lua_State* L);
int SetCursorState(lua_State* L);
int GetRumble(lua_State* L);
int SetRumble(lua_State* L);
int GetUnlockFlags(lua_State* L);
int SetUnlockFlags(lua_State* L);
int GetUnlockSeenFlags(lua_State* L);
int SetUnlockSeenFlags(lua_State* L);
int TestUnlockFlag(lua_State* L);
int TestAnyUnlockFlag(lua_State* L);
int AddUnlockFlag(lua_State* L);
int RemoveUnlockFlag(lua_State* L);
int SetGeneralPurposeFlags(lua_State* L);
int GetGeneralPurposeFlags(lua_State* L);
int GetNumGlobalStrings(lua_State* L);
int GetString(lua_State* L);
int GetStringFromTable(lua_State* L);
int GetCharFromString(lua_State* L);
int FormatString(lua_State* L);
#if BUILD_VERSION >= BW2_EU
int UnAccentString(lua_State* L);
#endif
int SetFontKernFactor(lua_State* L);
int SetFontLeadFactor(lua_State* L);
int DrawText(lua_State* L);
int GetWidgetValue(lua_State* L);
int SetWidgetValue(lua_State* L);
int StartWidget(lua_State* L);
int StopWidget(lua_State* L);
int RenderTextBox(lua_State* L);
int DebugViewVar(lua_State* L);
int QuadraticBezier(lua_State* L);
int SetCurrentMissionAttempted(lua_State* L);
int GetCurrentMissionAttempted(lua_State* L);
int SetCurrentMissionCompleted(lua_State* L);
int GetCurrentMissionCompleted(lua_State* L);
int SetCurrentFMVOutSeen(lua_State* L);
int GetCurrentFMVOutSeen(lua_State* L);
int GetRegionStr(lua_State* L);
int GetLanguageStr(lua_State* L);
int GetFramesPerSecond(lua_State* L);
int SetTmpStore(lua_State* L);
int GetTmpStore(lua_State* L);
int GetVersionStr(lua_State* L);
int RequestNetworkOpen(lua_State* L);
int RequestNetworkClose(lua_State* L);
int GetNetworkStatus(lua_State* L);
int GetNetworkErrorCode(lua_State* L);
int RequestServerList(lua_State* L);
int GetServerList(lua_State* L);
int RequestJoinMPGame(lua_State* L);
int RequestCreateMPGame(lua_State* L);
int CloseMPGame(lua_State* L);
int LeaveMPGame(lua_State* L);
int OtherPlayerQuit(lua_State* L);
int IQuit(lua_State* L);
int GetLobbyStatus(lua_State* L);
int GetLobbyReadyFlag(lua_State* L);
int ToggleLobbyReadyFlag(lua_State* L);
int SetIsClientOrServer(lua_State* L);
int GetIsClientOrServer(lua_State* L);
int AcceptNetFailure(lua_State* L);
int PrepareSkipCutscene(lua_State* L);
int CheckSkipCutscene(lua_State* L);
int CleanupSkipCutscene(lua_State* L);
int CoopSetup(lua_State* L);
int StartMatchMaking(lua_State* L);
int StopMatchMaking(lua_State* L);
int CheckMatchMaking(lua_State* L);
int UpdateRematch(lua_State* L);
int ClearProfile(lua_State* L);
int GetProfileName(lua_State* L);
int GetProfileNameCheckResult(lua_State* L);
int SetProfileName(lua_State* L);
int GetFriendKey(lua_State* L);
int GetFriendName(lua_State* L);
int GetFriendRank(lua_State* L);
int SetFriendRank(lua_State* L);
int SetFriendName(lua_State* L);
int IsOkToChangeFriends(lua_State* L);
int AddFriend(lua_State* L);
int DeleteFriend(lua_State* L);
int SaveProfileToUndoBuffer(lua_State* L);
int RestoreProfileFromUndoBuffer(lua_State* L);
int MultiPlayerNeedsLoading(lua_State* L);
int MultiPlayerNeedsSaving(lua_State* L);
int RequestLoadMultiPlayer(lua_State* L);
int RequestCreateMultiPlayer(lua_State* L);
int RequestSaveMultiPlayer(lua_State* L);
int DontSaveMultiPlayer(lua_State* L);
int RequestDeleteMultiPlayer(lua_State* L);
int SetCurrentMPProfile(lua_State* L);
int GetCurrentMPProfile(lua_State* L);
int GetFriendStatusCode(lua_State* L);
int GetRankFromDiff(lua_State* L);
int GetOwnRank(lua_State* L);
int GetRankIncreased(lua_State* L);
int GetRankDecreased(lua_State* L);
int ResetRankChange(lua_State* L);
int GetFriendStatusStringTag(lua_State* L);
int SetOwnStatusStringTag(lua_State* L);
int RemoveOwnStatusStringTag(lua_State* L);
int GetMPStatistics(lua_State* L);
int UpdateMPStatistics(lua_State* L);
int UpdateMPUnlockStatus(lua_State* L);
int GetPlayerInformation(lua_State* L);
int GetPlayerInformationReady(lua_State* L);
int GetMatchesStarted(lua_State* L);
int GetMatchesFinished(lua_State* L);
int GetMatchesWon(lua_State* L);
int GetSkill(lua_State* L);
int GetSkillUncertainty(lua_State* L);
int GetDistanceBetweenPlayers(lua_State* L);
int SetCameraEffectIntensity(lua_State* L);
int SetCameraEffectFadeIn(lua_State* L);
int SetCameraEffectFadeOut(lua_State* L);
int DeclareVictory(lua_State* L);
int VictoryDance(lua_State* L);
int DefeatLament(lua_State* L);
int ResetPathBlocking(lua_State* L);
int SetPathReblocking(lua_State* L);
int DestroyableGetCurrentAnim(lua_State* L);
int DestroyablePlayAnim(lua_State* L);
int SetTimer(lua_State* L);
int GetTimeLeft(lua_State* L);
int CountRemainingPlayerTroops(lua_State* L);
int ShowTimer(lua_State* L);
int SetControllerIdleTimeout(lua_State* L);
int StoreSummaryMessage(lua_State* L);
int SetUnitAllegiance(lua_State* L);
int SetTickScriptWhenDead(lua_State* L);
int SetTickScriptWhenDespawned(lua_State* L);
int SetInstallationOwner(lua_State* L);
int GetInstallationOwner(lua_State* L);
int Brace(lua_State* L);
int Cower(lua_State* L);
int SetIdle(lua_State* L);
int ForceUnitTransfer(lua_State* L);
int SetUnitInvulnerable(lua_State* L);
int ActivateArmyEffect(lua_State* L);
int DectivateArmyEffect(lua_State* L);
int SetTutorialBButtonState(lua_State* L);
int SetFunctionIndicatorState(lua_State* L);
int SetFunctionIndicatorMode(lua_State* L);
int SetFunctionIndicatorAction(lua_State* L);
int SetFunctionIndicatorPosition(lua_State* L);
int SetupPauseTutorialStack(lua_State* L);
int RenderOptionalHUDComponent(lua_State* L);
int SetRenderHUDComponent(lua_State* L);
int SetEnableGuardMode(lua_State* L);
int SetViewDistanceAdjustment(lua_State* L);
int SetRenderParamTintBlendFactor(lua_State* L);
int SetReflectionRenderObjects(lua_State* L);
int SetWaterRenderEnable(lua_State* L);
int SetWRTerrainDistanceScaler(lua_State* L);
int SetWRObjectDistanceScaler(lua_State* L);
int SetWRUnitDistanceScaler(lua_State* L);
int SetWREffectDistanceScaler(lua_State* L);
int TriggerFrameSave(lua_State* L);
int GetSunAmbientColour(lua_State* L);
int SetSunAmbientColour(lua_State* L);
int GetSunDirectionalColour(lua_State* L);
int SetSunDirectionalColour(lua_State* L);
int GetAntiSunDirectionalColour(lua_State* L);
int SetAntiSunDirectionalColour(lua_State* L);
int GetSunDirection(lua_State* L);
int SetSunDirection(lua_State* L);
int GetAntiSunDirection(lua_State* L);
int SetAntiSunDirection(lua_State* L);
int MatrixMultiply(lua_State* L);
int ToggleBlankPauseScreen(lua_State* L);
int RotationToVector(lua_State* L);
int GlobeLatLonToOrientationMatrix(lua_State* L);
int CalcGlobeInterection(lua_State* L);
int GlobeSelectCalcTargetOrientation(lua_State* L);
int GlobePickRegionFromMap(lua_State* L);
int GlobeCalcClickedPos(lua_State* L);
int GlobeCalcLatLonFromLocationMtx(lua_State* L);
int GlobeCalcLatLonFromOrientationMtx(lua_State* L);
int GetNumItemsInMessageQueue(lua_State* L);
int AddToGroup(lua_State* L);
int ExtractFromGroup(lua_State* L);
int RemoveFromGroup(lua_State* L);
int IsActive(lua_State* L);
int IsDead(lua_State* L);
int IsInArea(lua_State* L);
int GetPlayerUnit(lua_State* L);
int GetNumMatchingInGroup(lua_State* L);
int GetNumSeatsFree(lua_State* L);
int SpawnUnit(lua_State* L);
int SpawnUnitInCarrier(lua_State* L);
int ReviveFullUnitCarrier(lua_State* L);
int GetState(lua_State* L);
int FollowWaypoint(lua_State* L);
int LandAirUnit(lua_State* L);
int RollAirUnit(lua_State* L);
int BeachWaterUnit(lua_State* L);
int MakeLibrary(lua_State* L);
int Kill(lua_State* L);
int Despawn(lua_State* L);
int StopAndGuard(lua_State* L);
int PlayEffect(lua_State* L);
int PlayerAngleToTarget(lua_State* L);
int SetMissionComplete(lua_State* L);
int StartMusic(lua_State* L);
int StartVO(lua_State* L);
int SetMusicVolume(lua_State* L);
int Colour(lua_State* L);
int AttackTarget(lua_State* L);
int GetGroupHealth(lua_State* L);
int GetGroupHealthPercent(lua_State* L);
int GetGroupMember(lua_State* L);
int CheckCapturePoint(lua_State* L);
int GetHealthTotals(lua_State* L);
int GetFriendlyHealthTotals(lua_State* L);
int GetEnemyHealthTotals(lua_State* L);
int GetScoreTotals(lua_State* L);
int GetFriendlyScoreTotals(lua_State* L);
int GetEnemyScoreTotals(lua_State* L);
int SetInvulnerable(lua_State* L);
int ExitVehicle(lua_State* L);
int EnableWeapon(lua_State* L);
int ReadControllerState(lua_State* L);
int TurnUnitLightsOn(lua_State* L);
int SetUnitAI(lua_State* L);
int NumItemsInArea(lua_State* L);
int IsSubmarineSubmerged(lua_State* L);
int GetSubmarineAirpercentage(lua_State* L);
int SubmarineDive(lua_State* L);
int SubmarineSurface(lua_State* L);
int IsUnderPlayerCommand(lua_State* L);
int TestFlags(lua_State* L);
int NumUnitsInCommandBar(lua_State* L);
int SetObjectiveData(lua_State* L);
int SetObjectivePlayers(lua_State* L);
int GlobalIndexHandler(lua_State* L);
int GlobalNewIndexHandler(lua_State* L);
int ConstantTableIndexHandler(lua_State* L);
int ConstantTableNewIndexHandler(lua_State* L);
int ReadOnlyTableIndexHandler(lua_State* L);
int ReadOnlyTableNewIndexHandler(lua_State* L);
int NetVariableTableIndexHandler(lua_State* L);
int NetVariableTableNewIndexHandler(lua_State* L);
int GetMPPageFromCode(lua_State* L);
int OpenPage(lua_State* L);

// the mission script functions (registered always).
luaL_reg sGameFunctions[] = {
    { "AddRadarEdgeObject", AddRadarEdgeObject },
    { "AddToGroup", AddToGroup },
    { "AttackTarget", AttackTarget },
    { "AllPlayerUnitsDead", AllPlayerUnitsDead },
    { "BeachWaterUnit", BeachWaterUnit },
    { "ClearMessageQueue", ClearMessageQueue },
    { "ClearPlayerTransferred", ClearPlayerTransferred },
    { "Colour", Colour },
    { "CombineFlags", CombineFlags },
    { "CopyCameraPos", CopyCameraPos },
    { "CopyGroup", CopyGroup },
    { "CreateGroup", CreateGroup },
    { "Despawn", Despawn },
    { "EnableControllerItem", EnableControllerItem },
    { "EnableWeapon", EnableWeapon },
    { "EndFrame", EndFrame },
    { "EnterVehicle", EnterVehicle },
    { "PutUnitInVehicle", PutUnitInVehicle },
    { "ExitVehicle", ExitVehicle },
    { "ExtractFromGroup", ExtractFromGroup },
    { "FollowUnit", FollowUnit },
    { "FollowWaypoint", FollowWaypoint },
    { "FreezePlayer", FreezePlayer },
    { "GetActionState", GetActionState },
    { "GetPrimaryActionState", GetPrimaryActionState },
    { "GetPrimaryActionTarget", GetPrimaryActionTarget },
    { "IsAttacking", IsAttacking },
    { "GetAttackTarget", GetAttackTarget },
    { "GetActivity", GetActivity },
    { "GetContainerOf", GetContainerOf },
    { "GetGroupHealth", GetGroupHealth },
    { "GetGroupHealthPercent", GetGroupHealthPercent },
    { "GetGroupMember", GetGroupMember },
    { "GetHealthPercent", GetHealthPercent },
    { "GetHealthTotals", GetHealthTotals },
    { "GetFriendlyHealthTotals", GetFriendlyHealthTotals },
    { "GetEnemyHealthTotals", GetEnemyHealthTotals },
    { "GetScoreTotals", GetScoreTotals },
    { "GetFriendlyScoreTotals", GetFriendlyScoreTotals },
    { "GetEnemyScoreTotals", GetEnemyScoreTotals },
    { "GetFriendlyArmy", GetFriendlyArmy },
    { "GetEnemyArmy", GetEnemyArmy },
    { "ResetHealthAndScoreTotals", ResetHealthAndScoreTotals },
    { "StoreHealthAndScoreTotals", StoreHealthAndScoreTotals },
    { "AddStoredHealthAndScoreTotals", AddStoredHealthAndScoreTotals },
    { "GetKiller", GetKiller },
    { "GetMovementState", GetMovementState },
    { "GetNumItemsInMessageQueue", GetNumItemsInMessageQueue },
    { "GetNumMatchingInGroup", GetNumMatchingInGroup },
    { "GetNumSeatsFree", GetNumSeatsFree },
    { "GetObjectXPosition", GetObjectXPosition },
    { "GetObjectZPosition", GetObjectZPosition },
    { "GetPlayerTransferred", GetPlayerTransferred },
    { "GetPlayerUnit", GetPlayerUnit },
    { "GetRandom", GetRandom },
    { "GetState", GetState },
    { "GetTime", GetTime },
    { "GetUnitInSeat", GetUnitInSeat },
    { "GoToArea", GoToArea },
    { "IsActive", IsActive },
    { "IsDead", IsDead },
    { "IsInArea", IsInArea },
    { "IsInRange", IsInRange },
    { "GetRange", GetRange },
    { "IsInRectangle", IsInRectangle },
    { "IsOnFire", IsOnFire },
    { "IsPassengerInUnit", IsPassengerInUnit },
    { "GetMissionEnded", GetMissionEnded },
    { "GetMissionWon", GetMissionWon },
    { "GetMissionLost", GetMissionLost },
    { "GetTargetedObject", GetTargetedObject },
    { "TestFlags", TestFlags },
    { "IsUnderPlayerCommand", IsUnderPlayerCommand },
    { "IsVideoFinished", IsVideoFinished },
    { "Kill", Kill },
    { "LandAirUnit", LandAirUnit },
    { "RollAirUnit", RollAirUnit },
    { "MakeLibrary", MakeLibrary },
    { "Measure", Measure },
    { "NumItemsInArea", NumItemsInArea },
    { "NumItemsInWorld", NumItemsInWorld },
    { "ListScoringUnits", ListScoringUnits },
    { "NumMessagesInQueue", NumMessagesInQueue },
    { "NumPassengersInUnit", NumPassengersInUnit },
    { "NumUnitsInCommandBar", NumUnitsInCommandBar },
    { "OutOfBoundsMessageInfo", OutOfBoundsMessageInfo },
    { "PauseMessage", PauseMessage },
    { "PhoneMessage", PhoneMessage },
    { "PhoneMessageWithObjective", PhoneMessageWithObjective },
    { "StoreSummaryMessage", StoreSummaryMessage },
    { "PlayEffect", PlayEffect },
    { "PlayerAngleToTarget", PlayerAngleToTarget },
    { "PlayVideo", PlayVideo },
    { "ReadControllerState", ReadControllerState },
    { "RegisterReflectionId", RegisterReflectionId },
    { "RemoveFromGroup", RemoveFromGroup },
    { "RemoveRadarEdgeObject", RemoveRadarEdgeObject },
    { "SetAutoTransferable", SetAutoTransferable },
    { "SetActive", SetAutoTransferable },
    { "SetFogColour", SetFogColour },
    { "SetDistortionEffect", SetDistortionEffect },
    { "SetUnitShadowDistance", SetUnitShadowDistance },
    { "SetCharacterAnimUpdateLOD", SetCharacterAnimUpdateLOD },
    { "SetHealthPercent", SetHealthPercent },
    { "SetIgnoreScript", SetIgnoreScript },
    { "SetInvulnerable", SetInvulnerable },
    { "SetMissionComplete", SetMissionComplete },
    { "SetMissionRatings", SetMissionRatings },
    { "SetMissionMinMaxTime", SetMissionMinMaxTime },
    { "SetMissionTime", SetMissionTime },
    { "SetMissionPowerObjectives", SetMissionPowerObjectives },
    { "SetMissionTechObjectives", SetMissionTechObjectives },
    { "SetObjectivesResult", SetObjectivesResult },
    { "GetObjectivesResult", GetObjectivesResult },
    { "SetArmyAllegianceForScoring", SetArmyAllegianceForScoring },
    { "StartMusic", StartMusic },
    { "StopMusic", StopMusic },
    { "CheckMusicFinished", CheckMusicFinished },
    { "StartVO", StartVO },
    { "StopVO", StopVO },
    { "CheckVOFinished", CheckVOFinished },
    { "SetMusicVolume", SetMusicVolume },
    { "SetObjectiveData", SetObjectiveData },
    { "SetObjectivePlayers", SetObjectivePlayers },
    { "SetRadarFlashBlip", SetRadarFlashBlip },
    { "SetUnitAI", SetUnitAI },
    { "ShakeCamera", ShakeCamera },
    { "Spawn", Spawn },
    { "StopAndGuard", StopAndGuard },
    { "Teleport", Teleport },
    { "TriggerMessage", TriggerMessage },
    { "TurnUnitLightsOn", TurnUnitLightsOn },
    { "UnfreezePlayer", UnfreezePlayer },
    { "WaitFor", WaitFor },
    { "WaitForNoPause", WaitForNoPause },
    { "FindDeadUnit", FindDeadUnit },
    { "ReviveDeadUnit", ReviveDeadUnit },
    { "SpawnUnit", SpawnUnit },
    { "SpawnUnitInCarrier", SpawnUnitInCarrier },
    { "ReviveFullUnitCarrier", ReviveFullUnitCarrier },
    { "SetCamera", SetCamera },
    { "CameraFade", CameraFade },
    { "CameraSetTarget", CameraSetTarget },
    { "CameraSetFOV", CameraSetFOV },
    { "CameraShake", CameraShake },
    { "CameraSetWaypoint", CameraSetWaypoint },
    { "CameraGetLastWaypointCount", CameraGetLastWaypointCount },
    { "CameraSetPanTiltLimits", CameraSetPanTiltLimits },
    { "SetHudState", SetHudState },
    { "SetTutorialItemSolid", SetTutorialItemSolid },
    { "ActivateTutorialWarning", ActivateTutorialWarning },
    { "GetHudState", GetHudState },
    { "ResetCommandBar", ResetCommandBar },
    { "SetHUDMultiplePlayerArmies", SetHUDMultiplePlayerArmies },
    { "RepositionSkirmishScoreBoxes", RepositionSkirmishScoreBoxes },
    { "SetCameraEffectIntensity", SetCameraEffectIntensity },
    { "SetCameraEffectFadeIn", SetCameraEffectFadeIn },
    { "SetCameraEffectFadeOut", SetCameraEffectFadeOut },
    { "IsReadyToRevive", IsReadyToRevive },
    { "WillReviveInGuard", WillReviveInGuard },
    { "Vanish", Vanish },
    { "CheckCapturePoint", CheckCapturePoint },
    { "SetCapturePointHeight", SetCapturePointHeight },
    { "StopCapturePointSounds", StopCapturePointSounds },
    { "PlaySound", PlaySound },
    { "DeclareVictory", DeclareVictory },
    { "VictoryDance", VictoryDance },
    { "DefeatLament", DefeatLament },
    { "DestroyablePlayAnim", DestroyablePlayAnim },
    { "DestroyableGetCurrentAnim", DestroyableGetCurrentAnim },
    { "ResetPathBlocking", ResetPathBlocking },
    { "SetPathReblocking", SetPathReblocking },
    { "SetUnitAllegiance", SetUnitAllegiance },
    { "SetTickScriptWhenDead", SetTickScriptWhenDead },
    { "SetTickScriptWhenDespawned", SetTickScriptWhenDespawned },
    { "SetIdle", SetIdle },
    { "ForceUnitTransfer", ForceUnitTransfer },
    { "SetUnitInvulnerable", SetUnitInvulnerable },
    { "ActivateArmyEffect", ActivateArmyEffect },
    { "DectivateArmyEffect", DectivateArmyEffect },
    { "SetTutorialBButtonState", SetTutorialBButtonState },
    { "SetFunctionIndicatorState", SetFunctionIndicatorState },
    { "SetFunctionIndicatorMode", SetFunctionIndicatorMode },
    { "SetFunctionIndicatorAction", SetFunctionIndicatorAction },
    { "SetFunctionIndicatorPosition", SetFunctionIndicatorPosition },
    { "SetupPauseTutorialStack", SetupPauseTutorialStack },
    { "RenderOptionalHUDComponent", RenderOptionalHUDComponent },
    { "SetRenderHUDComponent", SetRenderHUDComponent },
    { "SetEnableGuardMode", SetEnableGuardMode },
    { "SetInstallationOwner", SetInstallationOwner },
    { "GetInstallationOwner", GetInstallationOwner },
    { "SetViewDistanceAdjustment", SetViewDistanceAdjustment },
    { "SetRenderParamTintBlendFactor", SetRenderParamTintBlendFactor },
    { "SetReflectionRenderObjects", SetReflectionRenderObjects },
    { "SetWaterRenderEnable", SetWaterRenderEnable },
    { "SetWRTerrainDistanceScaler", SetWRTerrainDistanceScaler },
    { "SetWRObjectDistanceScaler", SetWRObjectDistanceScaler },
    { "SetWRUnitDistanceScaler", SetWRUnitDistanceScaler },
    { "SetWREffectDistanceScaler", SetWREffectDistanceScaler },
    { "GetSunAmbientColour", GetSunAmbientColour },
    { "SetSunAmbientColour", SetSunAmbientColour },
    { "GetSunDirectionalColour", GetSunDirectionalColour },
    { "SetSunDirectionalColour", SetSunDirectionalColour },
    { "GetAntiSunDirectionalColour", GetAntiSunDirectionalColour },
    { "SetAntiSunDirectionalColour", SetAntiSunDirectionalColour },
    { "GetSunDirection", GetSunDirection },
    { "SetSunDirection", SetSunDirection },
    { "GetAntiSunDirection", GetAntiSunDirection },
    { "SetAntiSunDirection", SetAntiSunDirection },
    { "MatrixMultiply", MatrixMultiply },
    { "RotationToVector", RotationToVector },
    { "CalcGlobeInterection", CalcGlobeInterection },
    { "GlobePickRegionFromMap", GlobePickRegionFromMap },
    { "GlobeSelectCalcTargetOrientation", GlobeSelectCalcTargetOrientation },
    { "GlobeCalcClickedPos", GlobeCalcClickedPos },
    { "GlobeCalcLatLonFromOrientationMtx", GlobeCalcLatLonFromOrientationMtx },
    { "GlobeCalcLatLonFromLocationMtx", GlobeCalcLatLonFromLocationMtx },
    { "GlobeLatLonToOrientationMatrix", GlobeLatLonToOrientationMatrix },
    { "TriggerFrameSave", TriggerFrameSave },
    { "SetTimer", SetTimer },
    { "GetTimeLeft", GetTimeLeft },
    { "ShowTimer", ShowTimer },
    { "CountRemainingPlayerTroops", CountRemainingPlayerTroops },
    { "ToggleBlankPauseScreen", ToggleBlankPauseScreen },
    { "SetCurrentMissionAttempted", SetCurrentMissionAttempted },
    { "GetCurrentMissionAttempted", GetCurrentMissionAttempted },
    { "SetCurrentMissionCompleted", SetCurrentMissionCompleted },
    { "GetCurrentMissionCompleted", GetCurrentMissionCompleted },
    { "SetCurrentFMVOutSeen", SetCurrentFMVOutSeen },
    { "GetCurrentFMVOutSeen", GetCurrentFMVOutSeen },
    { "IsSubmarineSubmerged", IsSubmarineSubmerged },
    { "GetSubmarineAirpercentage", GetSubmarineAirpercentage },
    { "SubmarineDive", SubmarineDive },
    { "SubmarineSurface", SubmarineSurface },
    { "SetDamageZoneDamage", SetDamageZoneDamage },
    { "SetNogoZone", SetNogoZone },
    { "SaveCheckpoint", SaveCheckpoint },
    { "RestoreCheckpoint", RestoreCheckpoint },
    { "GetCheckpointNum", GetCheckpointNum },
    { "rint", rint },
    { "mod", mod },
    { "Brace", Brace },
    { "Cower", Cower },
    { "SetNetworkMissionComplete", SetNetworkMissionComplete },
    { "NetworkGameOver", NetworkGameOver },
    { "SetSkirmishScoreLocked", SetSkirmishScoreLocked },
    { "IsNetworkHost", IsNetworkHost },
    { "IsNetworkPlayer", IsNetworkPlayer },
    { "PrepareSkipCutscene", PrepareSkipCutscene },
    { "CheckSkipCutscene", CheckSkipCutscene },
    { "CleanupSkipCutscene", CleanupSkipCutscene },
    { "CoopSetup", CoopSetup },
    { "GetDistanceBetweenPlayers", GetDistanceBetweenPlayers },
    { "DebugOut", DebugOut },
    { "DebugOutTTY", DebugOutTTY },
    { "DebugBreak", DebugBreak },
#if BUILD_VERSION >= BW2_EU
    { "SetAttractMode", SetAttractMode },
#endif
    { "IsFrontend", IsFrontend },
    { "GetMPPageFromCode", GetMPPageFromCode },
    { "OpenPage", OpenPage },
    { "UpdatePage", UpdatePage },
    { "RenderPage", RenderPage },
    { "ClosePage", ClosePage },
    { "GetFollowMode", GetFollowMode },
    { "GetSpawnMode", GetFollowMode },
    { "GetAttackMode", GetFollowMode },
    { "GetFieldToggle", GetFieldToggle },
    { "GetTutorialMode", GetTutorialMode },
    { "PauseMenuHandler", PauseMenuHandler },
    { sGlobalIndexHandler, GlobalIndexHandler },
    { sGlobalNewIndexHandler, GlobalNewIndexHandler },
    { sConstantTableIndexHandler, ConstantTableIndexHandler },
    { sConstantTableNewIndexHandler, ConstantTableNewIndexHandler },
    { sReadOnlyTableIndexHandler, ReadOnlyTableIndexHandler },
    { sReadOnlyTableNewIndexHandler, ReadOnlyTableNewIndexHandler },
    { sNetVariableTableIndexHandler, NetVariableTableIndexHandler },
    { sNetVariableTableNewIndexHandler, NetVariableTableNewIndexHandler },
    { sUnitGroupGCHandler, UnitGroupGarbageCollectionHandler },
    { "SetControllerIdleTimeout", SetControllerIdleTimeout },
    { 0, 0 },
};

// the frontend functions.
const luaL_reg sFrontendFunctions[] = {
    { "BuildType", BuildType },
    { "sin", sin },
    { "cos", cos },
    { "tan", tan },
    { "sqrt", sqrt },
    { "abs", abs },
    { "ceil", ceil },
    { "floor", floor },
    { "OpenTexture", OpenTexture },
    { "RenderTexture", RenderTexture },
    { "CloseTexture", CloseTexture },
    { "GetSprite", GetSprite },
    { "ZDepthSprite", ZDepthSprite },
    { "MoveSprite", MoveSprite },
    { "ScaleSprite", ScaleSprite },
    { "RotateSprite", RotateSprite },
    { "FadeSprite", FadeSprite },
    { "DrawSprite", DrawSprite },
    { "StartAnimatingSprite", StartAnimatingSprite },
    { "StopAnimatingSprite", StopAnimatingSprite },
    { "SetFrameSprite", SetFrameSprite },
    { "OpenSprite", OpenSprite },
    { "RenderSprite", RenderSprite },
    { "CloseSprite", CloseSprite },
    { "RenderRect", RenderRect },
    { "GetNumGlobalStrings", GetNumGlobalStrings },
    { "GetString", GetString },
    { "GetStringFromTable", GetStringFromTable },
    { "GetCharFromString", GetCharFromString },
    { "FormatString", FormatString },
#if BUILD_VERSION >= BW2_EU
    { "UnAccentString", UnAccentString },
#endif
    { "RenderTextBox", RenderTextBox },
    { "SetFontKernFactor", SetFontKernFactor },
    { "SetFontLeadFactor", SetFontLeadFactor },
    { "DrawText", DrawText },
    { "GetWidgetValue", GetWidgetValue },
    { "SetWidgetValue", SetWidgetValue },
    { "StartWidget", StartWidget },
    { "StopWidget", StopWidget },
    { "QuadraticBezier", QuadraticBezier },
    { "DebugViewVar", DebugViewVar },
    { "RunLevel", RunLevel },
    { "ReportMemUsage", ReportMemUsage },
    { "TriggerGarbageCollect", TriggerGarbageCollect },
    { "GetPersistentData", GetPersistentData },
    { "SetSelectedSlot", SetSelectedSlot },
    { "SetCurrentLevel", SetCurrentLevel },
    { "GetCurrentLevel", GetCurrentLevel },
    { "SetLevelsDone", SetLevelsDone },
    { "GetLevelsDone", GetLevelsDone },
    { "GetLevelsAttemptedOrDone", GetLevelsAttemptedOrDone },
    { "RegisterMissionAttempt", RegisterMissionAttempt },
    { "GetSelectedSlot", GetSelectedSlot },
    { "GetMissionData", GetMissionData },
    { "GetStoredMissionData", GetStoredMissionData },
    { "SetMissionStatus", SetMissionStatus },
    { "GetMissionStatus", GetMissionStatus },
    { "TestMissionStatus", TestMissionStatus },
    { "IsBonusDone", IsBonusDone },
    { "SetBonusDone", SetBonusDone },
    { "GetSlotTime", GetSlotTime },
    { "GetSlotTimeString", GetSlotTimeString },
    { "Rumble", Rumble },
    { "ControlMode", ControlMode },
    { "GetCoinCountForMission", GetCoinCountForMission },
    { "GetTotalCoinCount", GetTotalCoinCount },
    { "GetReasonForDefeatStringID", GetReasonForDefeatStringID },
    { "GetCardError", GetCardError },
    { "ClearCardError", ClearCardError },
    { "ResetToIPL", ResetToIPL },
    { "NewSaveFile", NewSaveFile },
    { "CheckSaveFile", CheckSaveFile },
    { "CreateSaveFile", CreateSaveFile },
    { "WriteSaveFile", WriteSaveFile },
    { "DeleteSaveFile", DeleteSaveFile },
    { "CheckNANDResources", CheckNANDResources },
    { "SetCurrentMissionStats", SetCurrentMissionStats },
    { "ClearCurrentMissionStats", ClearCurrentMissionStats },
    { "LoadCurrentMissionStats", LoadCurrentMissionStats },
    { "StartNewSlot", StartNewSlot },
    { "GetMissionPowerData", GetMissionPowerData },
    { "GetMissionTechniqueData", GetMissionTechniqueData },
    { "GetMissionSpeedData", GetMissionSpeedData },
    { "InitSettings", InitSettings },
    { "EndSettings", EndSettings },
    { "ApplySettings", ApplySettings },
    { "GetGameSaveValid", GetGameSaveValid },
    { "SetGameSaveValid", SetGameSaveValid },
    { "GetMusicVolume", GetMusicVolume },
    { "SetMusicVolumeS", SetMusicVolumeS },
    { "GetSFXVolume", GetSFXVolume },
    { "SetSFXVolume", SetSFXVolume },
    { "GetCOVoiceVolume", GetCOVoiceVolume },
    { "SetCOVoiceVolume", SetCOVoiceVolume },
    { "GetCOSubtitles", GetCOSubtitles },
    { "SetCOSubtitles", SetCOSubtitles },
    { "GetMovieSubtitles", GetMovieSubtitles },
    { "SetMovieSubtitles", SetMovieSubtitles },
    { "SetFollowMode", SetFollowMode },
    { "SetFieldToggle", SetFieldToggle },
    { "SetTutorialMode", SetTutorialMode },
    { "GetRumble", GetRumble },
    { "SetRumble", SetRumble },
    { "GetUnlockFlags", GetUnlockFlags },
    { "SetUnlockFlags", SetUnlockFlags },
    { "GetUnlockSeenFlags", GetUnlockSeenFlags },
    { "SetUnlockSeenFlags", SetUnlockSeenFlags },
    { "TestUnlockFlag", TestUnlockFlag },
    { "TestAnyUnlockFlag", TestAnyUnlockFlag },
    { "AddUnlockFlag", AddUnlockFlag },
    { "RemoveUnlockFlag", RemoveUnlockFlag },
    { "GetGeneralPurposeFlags", GetGeneralPurposeFlags },
    { "SetGeneralPurposeFlags", SetGeneralPurposeFlags },
    { "GetScreenRatio", GetScreenRatio },
    { "ControllerErrorMessages", ControllerErrorMessages },
    { "EnableControllerErrorMessages", EnableControllerErrorMessages },
    { "GetControllerErrorMessagesEnabled", GetControllerErrorMessagesEnabled },
    { "GetCursorPosition", GetCursorPosition },
    { "GetCursorRoll", GetCursorRoll },
    { "SetCursorState", SetCursorState },
    { "GetRegionStr", GetRegionStr },
    { "GetLanguageStr", GetLanguageStr },
    { "GetFramesPerSecond", GetFramesPerSecond },
    { "SetTmpStore", SetTmpStore },
    { "GetTmpStore", GetTmpStore },
    { "GetVersionStr", GetVersionStr },
    { "SetListBoxData", SetListBoxData },
    { "RequestNetworkOpen", RequestNetworkOpen },
    { "RequestNetworkClose", RequestNetworkClose },
    { "GetNetworkStatus", GetNetworkStatus },
    { "GetNetworkErrorCode", GetNetworkErrorCode },
    { "MultiPlayerNeedsLoading", MultiPlayerNeedsLoading },
    { "MultiPlayerNeedsSaving", MultiPlayerNeedsSaving },
    { "RequestLoadMultiPlayer", RequestLoadMultiPlayer },
    { "RequestCreateMultiPlayer", RequestCreateMultiPlayer },
    { "RequestSaveMultiPlayer", RequestSaveMultiPlayer },
    { "DontSaveMultiPlayer", DontSaveMultiPlayer },
    { "RequestDeleteMultiPlayer", RequestDeleteMultiPlayer },
    { "SetCurrentMPProfile", SetCurrentMPProfile },
    { "GetCurrentMPProfile", GetCurrentMPProfile },
    { "StartMatchMaking", StartMatchMaking },
    { "StopMatchMaking", StopMatchMaking },
    { "CheckMatchMaking", CheckMatchMaking },
    { "UpdateRematch", UpdateRematch },
    { "ClearProfile", ClearProfile },
    { "GetProfileName", GetProfileName },
    { "GetProfileNameCheckResult", GetProfileNameCheckResult },
    { "SetProfileName", SetProfileName },
    { "GetFriendKey", GetFriendKey },
    { "GetFriendName", GetFriendName },
    { "SetFriendName", SetFriendName },
    { "GetFriendRank", GetFriendRank },
    { "SetFriendRank", SetFriendRank },
    { "IsOkToChangeFriends", IsOkToChangeFriends },
    { "AddFriend", AddFriend },
    { "DeleteFriend", DeleteFriend },
    { "SaveProfileToUndoBuffer", SaveProfileToUndoBuffer },
    { "RestoreProfileFromUndoBuffer", RestoreProfileFromUndoBuffer },
    { "GetFriendStatusCode", GetFriendStatusCode },
    { "GetRankFromDiff", GetRankFromDiff },
    { "GetOwnRank", GetOwnRank },
    { "GetRankIncreased", GetRankIncreased },
    { "GetRankDecreased", GetRankDecreased },
    { "ResetRankChange", ResetRankChange },
    { "GetFriendStatusStringTag", GetFriendStatusStringTag },
    { "SetOwnStatusStringTag", SetOwnStatusStringTag },
    { "RemoveOwnStatusStringTag", RemoveOwnStatusStringTag },
    { "GetMPStatistics", GetMPStatistics },
    { "UpdateMPStatistics", UpdateMPStatistics },
    { "UpdateMPUnlockStatus", UpdateMPUnlockStatus },
    { "GetPlayerInformation", GetPlayerInformation },
    { "GetPlayerInformationReady", GetPlayerInformationReady },
    { "GetMatchesStarted", GetMatchesStarted },
    { "GetMatchesFinished", GetMatchesFinished },
    { "GetMatchesWon", GetMatchesWon },
    { "GetSkill", GetSkill },
    { "GetSkillUncertainty", GetSkillUncertainty },
    { "GetServerList", GetServerList },
    { "RequestServerList", RequestServerList },
    { "RequestJoinMPGame", RequestJoinMPGame },
    { "RequestCreateMPGame", RequestCreateMPGame },
    { "CloseMPGame", CloseMPGame },
    { "LeaveMPGame", LeaveMPGame },
    { "OtherPlayerQuit", OtherPlayerQuit },
    { "IQuit", IQuit },
    { "GetLobbyStatus", GetLobbyStatus },
    { "GetLobbyReadyFlag", GetLobbyReadyFlag },
    { "ToggleLobbyReadyFlag", ToggleLobbyReadyFlag },
    { "SetIsClientOrServer", SetIsClientOrServer },
    { "GetIsClientOrServer", GetIsClientOrServer },
    { "SetWANMode", SetWANMode },
    { "GetWANMode", GetWANMode },
    { "AcceptNetFailure", AcceptNetFailure },
    { "GetLevelGameType", GetLevelGameType },
    { "GetNumOfGameType", GetNumOfGameType },
    { "GetTotalNumberLevels", GetTotalNumberLevels },
    { "GetTotalFrames", GetTotalFrames },
    { "GetFrameNum", GetFrameNum },
    { "BlockHomebutton", BlockHomebutton },
    { "UnblockHomebutton", UnblockHomebutton },
    { 0, 0 },
};

// constant tables of the missions.
sScriptConstant sGameConstants[] = {
    { "constant", 0 },
    { "ID_NONE", gNoObject[0] },
    { "PAUSESCR_LTRIGGER", 0x1 },
    { "PAUSESCR_RTRIGGER", 0x2 },
    { "PAUSESCR_ZBUTTON", 0x3 },
    { "PAUSESCR_LSTICK", 0x4 },
    { "PAUSESCR_DPAD", 0x5 },
    { "PAUSESCR_CSTICK", 0x6 },
    { "PAUSESCR_XBUTTON", 0x7 },
    { "PAUSESCR_YBUTTON", 0x8 },
    { "PAUSESCR_ABUTTON", 0x9 },
    { "PAUSESCR_BBUTTON", 0xa },
    { "TRANSFER_BYZFROMTARGET", 0x1 },
    { "TRANSFER_BYZFROMCMDBAR", 0x2 },
    { "TRANSFER_BYDEATH", 0x3 },
    { "TRANSFER_BYMAP", 0x4 },
    { "TRANSFER_BYVEHICLE", 0x5 },
    { "TRANSFER_NO", 0x6 },
    { "MSGSTYLE_FRIENDLY", 0x1 },
    { "MSGSTYLE_UNFRIENDLY", 0 },
    { "MISSIONOVER_LOSE", 0 },
    { "MISSIONOVER_PLAYER1_WINS", 0x1 },
    { "MISSIONOVER_PLAYER2_WINS", 0x2 },
    { "MISSIONOVER_BOTH_WIN", 0x3 },
    { "AI_ATTACK_STYLE", 0 },
    { "ATTACKSTYLE_DEFENSIVE", 0 },
    { "ATTACKSTYLE_AGGRESSIVE", 0x1 },
    { "AI_MOVE_STYLE", 0x1 },
    { "MOVESTYLE_RESPOND_TO_ATTACK", 0 },
    { "MOVESTYLE_ATTACK_ON_SIGHT", 0x1 },
    { "AI_DODGE", 0x2 },
    { "DODGE_ALLOWED", 0x1 },
    { "DODGE_NOT_ALLOWED", 0 },
    { "ORDER_NORMAL", 0 },
    { "ORDER_FORCED", 0x1 },
    { "FORMATION_DISALLOWED", 0 },
    { "FORMATION_ALLOWED", 0x1 },
    { "ACTIVE", 0x1 },
    { "INACTIVE", 0 },
    { "DONT_ADJUST_WEAPON", 0 },
    { "ADJUST_WEAPON", 0x1 },
    { "ACTION_STATE_ATTACK", 0x4 },
    { "ACTION_STATE_ATTACK_MELEE", 0x5 },
    { "ACTION_STATE_DYING", 0x6 },
    { "ACTION_STATE_EMPTY_VEHICLE", 0x7 },
    { "ACTION_STATE_ENTERING_VEHICLE", 0x8 },
    { "ACTION_STATE_FOLLOWING", 0x9 },
    { "ACTION_STATE_FOLLOWING_PLAYER", 0xa },
    { "ERROR! - ACTION_STATE_IN_FORMATION", 0xb },
    { "ACTION_STATE_GOTO_COVERPOINT", 0xd },
    { "ACTION_STATE_IN_COVERPOINT", 0xc },
    { "ACTION_STATE_GUARD", 0x2 },
    { "ACTION_STATE_WAIT", 0x1 },
    { "ACTION_STATE_IN_CAPTUREPOINT", 0x10 },
    { "ACTION_STATE_GOING_TO_CAPTUREPOINT", 0x11 },
    { "ACTION_STATE_IN_UNIT_CARRIER", 0x12 },
    { "ACTION_STATE_JUMPING", 0x13 },
    { "ACTION_STATE_MOVING_TO_AREA", 0x14 },
    { "ACTION_STATE_SLIDE", 0x15 },
    { "ACTION_STATE_STUNNED", 0x16 },
    { "ACTION_STATE_PLAYER_IN_UNIT_CARRIER", 0x17 },
    { "ACTION_STATE_PLAYER_IS_TROOP", 0x18 },
    { "ACTION_STATE_RESOLVE_AVOID", 0x1b },
    { "ACTION_STATE_CELEBRATING", 0x1c },
    { "ACTION_STATE_LAMENTING", 0x1d },
    { "ACTION_STATE_ZOMBIE", 0x1e },
    { "ACTION_STATE_MELEE_HIT", 0x21 },
    { "ACTION_STATE_MELEE_RECOIL", 0x22 },
    { "ACTION_STATE_MELEE_ROLL", 0x23 },
    { "ACTION_STATE_MELEE_STRIKE", 0x24 },
    { "ACTION_STATE_PLAYER_MELEE", 0x25 },
    { "ACTION_STATE_PLAYER_MELEE_BLOCK", 0x26 },
    { "ACTION_STATE_PLAYER_MELEE_STRIKE", 0x27 },
    { "ACTION_STATE_BRACED", 0x28 },
    { "ACTION_STATE_COWERING", 0x29 },
    { "MOVEMENT_STATE_AIRBORNE", 0x1 },
    { "MOVEMENT_STATE_FLAILING", 0x2 },
    { "MOVEMENT_STATE_SWIMMING", 0x3 },
    { "MOVEMENT_STATE_ON_GROUND", 0x4 },
    { "MOVEMENT_STATE_SAILING", 0x5 },
    { "MOVEMENT_STATE_BEACHED", 0x6 },
    { "OBJECTIVE_MARKER_DATA_VISIBLE", 0 },
    { "OBJECTIVE_MARKER_DATA_ATTACHED_TO", 0x1 },
    { "OBJECTIVE_MARKER_DATA_POSITION", 0x2 },
    { "OBJECTIVE_DATA_TEXT", 0 },
    { "OBJECTIVE_DATA_VISIBLE", 0x1 },
    { "OBJECTIVE_DATA_STATE", 0x2 },
    { "OBJECTIVE_DATA_COLOUR", 0x3 },
    { "TYPE", 0 },
    { "GTYPE", 0x1 },
    { "CONTROL_PRESSED_THIS_LEVEL", 0 },
    { "CONTROL_JUST_PRESSED", 0x1 },
    { "CONTROL_HELD", 0x2 },
    { "CONTROL_JUST_RELEASED", 0x3 },
    { "CONTROL_ACCELERATE", 0 },
    { "CONTROL_BRAKE", 0x1 },
    { "CONTROL_STEER_LEFT", 0x2 },
    { "CONTROL_STEER_RIGHT", 0x3 },
    { "CONTROL_TURRET_UP", 0x4 },
    { "CONTROL_TURRET_DOWN", 0x5 },
    { "CONTROL_TURRET_LEFT", 0x6 },
    { "CONTROL_TURRET_RIGHT", 0x7 },
    { "CONTROL_FLY_UP", 0x9 },
    { "CONTROL_FLY_DOWN", 0xa },
    { "CONTROL_FLYUP_MODIFIER", 0xb },
    { "CONTROL_WALK_FORWARD", 0x12 },
    { "CONTROL_WALK_BACK", 0x13 },
    { "CONTROL_TURN_LEFT", 0x14 },
    { "CONTROL_TURN_RIGHT", 0x15 },
    { "CONTROL_STRAFE_LEFT", 0x16 },
    { "CONTROL_STRAFE_RIGHT", 0x17 },
    { "CONTROL_LOOK_UP", 0x18 },
    { "CONTROL_LOOK_DOWN", 0x19 },
    { "CONTROL_NEXT_UNIT_TYPE", 0x1f },
    { "CONTROL_NEXT_UNIT_TYPE_ALT", 0x20 },
    { "CONTROL_PREV_UNIT_TYPE", 0x21 },
    { "CONTROL_NEXT_UNIT", 0x26 },
    { "CONTROL_PREV_UNIT", 0x27 },
    { "CONTROL_TRANSFER", 0x2b },
    { "CONTROL_HUD_TRANSFER", 0x2c },
    { "CONTROL_MAP_TRANSFER", 0x6c },
    { "CONTROL_CALL", 0x2d },
    { "CONTROL_SEND", 0x2e },
    { "CONTROL_DISMISS", 0x2f },
    { "CONTROL_LOCAL_CALL", 0x31 },
    { "CONTROL_FIRE", 0x32 },
    { "CONTROL_STRIKE", 0x33 },
    { "CONTROL_BLOCK", 0x34 },
    { "CONTROL_JUMP", 0x35 },
    { "CONTROL_ROLL", 0x37 },
    { "CONTROL_180", 0x1a },
    { "CONTROL_LOOK_MODIFIER", 0x3b },
    { "CONTROL_STRAFE_MODIFIIER", 0x3c },
    { "CONTROL_STRAFELOCK_MODIFIER", 0x3d },
    { "CONTROL_LOAD_VEHICLE", 0x3e },
    { "CONTROL_UNLOAD_VEHICLE", 0x3f },
    { "CONTROL_GLOBAL_TOGGLE", 0x40 },
    { "CONTROL_GLOBAL_LOOK_MODIFIER", 0x41 },
    { "CONTROL_GLOBAL_LOCK_MODIFIER", 0x42 },
    { "CONTROL_GLOBAL_LOOK_UP", 0x43 },
    { "CONTROL_GLOBAL_LOOK_DOWN", 0x44 },
    { "CONTROL_GLOBAL_LOOK_LEFT", 0x45 },
    { "CONTROL_GLOBAL_LOOK_RIGHT", 0x46 },
    { "CONTROL_TOGGLE_MAP", 0x60 },
    { "CONTROL_PAUSE", 0x76 },
    { "CONTROL_SKIP_CUTSCENE", 0x8b },
    { "CONTROL_SKIP_CUTSCENE_ALT", 0x8c },
    { "GCONTROL_GLOBAL_SLIDEUP", 0x85 },
    { "GCONTROL_GLOBAL_SLIDEDOWN", 0x86 },
    { "GCONTROL_PAUSE_SELECT", 0x63 },
    { "NORMAL_CONTROL_MODE", 0 },
    { "ADVANCED_CONTROL_MODE", 0x1 },
    { "TOTAL_DEAD_HEALTH", 0 },
    { "TOTAL_ALIVE_HEALTH", 0x1 },
    { "WAIT", 0x1 },
    { "NO_WAIT", 0 },
    { "FADE_IN", 0 },
    { "FADE_OUT", 0x1 },
    { "CAMERA_WAYPOINT", 0 },
    { "TARGET_WAYPOINT", 0x1 },
    { "IMMEDIATE", 0 },
    { "SMOOTH", 0x1 },
    { "ARMY_WF", 0 },
    { "ARMY_XYLVANIAN", 0x1 },
    { "ARMY_TUNDRAN", 0x2 },
    { "ARMY_SOLAR", 0x3 },
    { "ARMY_UNDERWORLD", 0x4 },
    { "ARMY_NEUTRAL", 0x5 },
    { "ARMY_ANGLO", 0x6 },
    { "CAPTUREPOINTFLAG_RAISING", 0 },
    { "CAPTUREPOINTFLAG_LOWERING", 0x1 },
    { "HUD_PAUSESYSTEM", 0 },
    { "HUD_COBOX", 0x1 },
    { "HUD_TIMER", 0x2 },
    { "HUD_COMPASS", 0x3 },
    { "HUD_RADAR", 0x4 },
    { "HUD_COMMANDBAR", 0x5 },
    { "HUD_MESSAGE", 0x6 },
    { "HUD_INSTALLATIONS", 0x7 },
    { "HUD_INFORMATIONMENU", 0x8 },
    { "HUD_PAUSEDIALOG", 0x9 },
    { "HUD_NOTIFICATIONS", 0xa },
    { "HUD_FUNCTIONINDICATOR", 0xb },
    { "HUD_RETICULE", 0xc },
    { "HUD_COMMANDSTACK", 0xd },
    { "HUD_STATUSBAR", 0xe },
    { "HUD_STATUSICONS", 0xf },
    { "HUD_PLAYERICON", 0x10 },
    { "HUD_CONTROLIMAGE_ALL", 0x11 },
    { "HUD_CONTROLIMAGE_DPAD", 0x12 },
    { "HUD_CONTROLIMAGE_A", 0x13 },
    { "HUD_CONTROLIMAGE_TRIGGER", 0x14 },
    { "HUD_CONTROLIMAGE_RETURN", 0x15 },
    { "HUD_CONTROLIMAGE_HOME", 0x16 },
    { "HUD_CONTROLIMAGE_PAUSE", 0x17 },
    { "HUD_CONTROLIMAGE_1", 0x18 },
    { "HUD_CONTROLIMAGE_2", 0x19 },
    { "HUD_CONTROLIMAGE_ANALOGUE", 0x1a },
    { "HUD_CONTROLIMAGE_C", 0x1b },
    { "HUD_CONTROLIMAGE_Z", 0x1c },
    { "HUD_CONTROLIMAGE_TWIST", 0x1d },
    { "HUD_CONTROLIMAGE_FLICK", 0x1e },
    { "HUD_CONTROLIMAGE_NUNCHUK_ABOVE", 0x1f },
    { "HUD_CONTROLIMAGE_NUNCHUK_FLICK_ABOVE", 0x20 },
    { "HUD_CONTROLIMAGE_CONTROL_STICK_ABOVE", 0x21 },
    { "HUD_ITEM_ON", 0 },
    { "HUD_ITEM_OFF", 0x1 },
    { "HUD_ITEM_FLASH", 0x2 },
    { "HUD_FUNC_INDICATOR_ON", 0 },
    { "HUD_FUNC_INDICATOR_OFF", 0x1 },
    { "HUD_FUNC_INDICATOR_AUTO", 0x2 },
    { "HUD_FUNC_INDICATOR_ATTACK", 0 },
    { "HUD_FUNC_INDICATOR_FOLLOW", 0x1 },
    { "HUD_FUNC_INDICATOR_WAIT", 0x2 },
    { "HUD_FUNC_INDICATOR_GUARD", 0x3 },
    { "HUD_FUNC_INDICATOR_LOAD", 0x4 },
    { "HUD_FUNC_INDICATOR_UNLOAD", 0x5 },
    { "HUD_FUNC_INDICATOR_CAPTURE", 0x6 },
    { "HUD_FUNC_INDICATOR_TRANSFER", 0x7 },
    { "HUD_FUNC_INDICATOR_TRANSFER_LOCK_ON", 0x8 },
    { "HUD_FUNC_INDICATOR_PAUSE_CONTINUE", 0x9 },
    { "HUD_FUNC_INDICATOR_STACK", 0xa },
    { "HUD_FUNC_INDICATOR_NONE", 0xffffffff },
    { "NEW_PRIMARY_OBJECTIVE", 0x1 },
    { "NEW_SECONDARY_OBJECTIVE", 0x2 },
    { "PRIMARY_OBJECTIVE_COMPLETE", 0x3 },
    { "SECONDARY_OBJECTIVE_COMPLETE", 0x4 },
    { "INTRO", 0 },
    { "MAIN_MUSIC", 0x1 },
    { "OUTRO", 0x2 },
    { "FILENAME", 0x3 },
    { "ONCE", 0x1 },
    { "LOOPED", 0 },
    { "PLAYER_ONE", 0 },
    { "PLAYER_TWO", 0x1 },
    { "PLAYER_THREE", 0x2 },
    { "PLAYER_FOUR", 0x3 },
    { 0, 0 },
    { "flag", 0 },
    { "TYPE_WFRONTIER", 0x1 },
    { "TYPE_XYLVANIAN", 0x2 },
    { "TYPE_TUNDRAN", 0x20 },
    { "TYPE_SOLAR", 0x400 },
    { "TYPE_UNDERWORLD", 0x800 },
    { "TYPE_ANGLO", 0x20000 },
    { "TYPE_NEUTRAL", 0x1000 },
    { "TYPE_GVEHICLE", 0x40 },
    { "TYPE_AIRCRAFT", 0x80 },
    { "TYPE_INFANTRY", 0x100 },
    { "TYPE_HORSE", 0x2000 },
    { "TYPE_PICKUP", 0x100000 },
    { "TYPE_ALL", 0xffff },
    { "GTYPE_STRATOFORTRESS", 0x1 },
    { "GTYPE_BOMBER", 0x2 },
    { "GTYPE_TRANSPORT", 0x4 },
    { "GTYPE_GUNSHIP", 0x8 },
    { "GTYPE_FIGHTER", 0x10 },
    { "GTYPE_BATTLESTATION", 0x400 },
    { "GTYPE_ANTI_AIR", 0x800 },
    { "GTYPE_ARTILLARY", 0x1000 },
    { "GTYPE_HEAVY_TANK", 0x2000 },
    { "GTYPE_LIGHT_TANK", 0x4000 },
    { "GTYPE_HEAVY_TRANSPORT", 0x8000 },
    { "GTYPE_LIGHT_TRANSPORT", 0x10000 },
    { "GTYPE_RECON", 0x20000 },
    { "GTYPE_SHOTGUN", 0x40000 },
    { "GTYPE_VET_ANTI_AIR", 0x80000 },
    { "GTYPE_GRENADE", 0x100000 },
    { "GTYPE_FLAMER", 0x200000 },
    { "GTYPE_VET_ANTI_ARMOUR", 0x400000 },
    { "GTYPE_VET_HMG", 0x800000 },
    { "GTYPE_GRUNT", 0x1000000 },
    { "GTYPE_BATTLESHIP", 0x40 },
    { "GTYPE_FRIGATE", 0x80 },
    { "GTYPE_SUBMARINE", 0x100 },
    { "GTYPE_GUNBOAT", 0x200 },
    { "GTYPE_DREADNAUGHT", 0x20 },
    { "GTYPE_ALL", 0xffffffff },
    { "LAND", 0x1 },
    { "SOUND", 0x1 },
    { "VISUAL", 0x2 },
    { 0, 0 },
    { "GRADE", 0 },
    { "NONE", 0 },
    { "C", 0x1 },
    { "B", 0x2 },
    { "A", 0x3 },
    { "S", 0x4 },
    { 0, 0 },
    { "eWiiMatchingStatus", 0 },
    { "Busy", 0 },
    { "Success", 0x1 },
    { "Failure", 0x2 },
    { "Connecting", 0x3 },
    { "BusyThread", 0x4 },
    { "ConnectionProblem", 0x5 },
    { 0, 0 },
    { "eAddFriendResults", 0 },
    { "OK", 0 },
    { "InvalidKey", 0xffffffff },
    { "AlreadyInList", 0xfffffffe },
    { "NoRoom", 0xfffffffd },
    { "Self", 0xfffffffc },
    { 0, 0 },
    { "eNameCheckResults", 0 },
    { "Pending", 0 },
    { "Allowed", 0x1 },
    { "Denied", 0x2 },
    { 0, 0 },
    { "eRematchStatus", 0 },
    { "Yes", 0 },
    { "Pending", 0x1 },
    { "No", 0x2 },
    { 0, 0 },
    { "eModeAction", 0 },
    { "Wait", 0x1 },
    { "Follow", 0 },
    { 0, 0 },
    { "eFieldToggle", 0 },
    { "Off", 0 },
    { "On", 0x1 },
    { 0, 0 },
    { 0, 0 },
};

// constant tables of the frontend.
const sScriptConstant sFrontendConstants[] = {
    { "Build", 0 },
    { "Debug", 0 },
    { "Release", 0x1 },
    { "Final", 0x2 },
    { "JUSTIFY", 0 },
    { "LEFT", 0 },
    { "CENTRE", 0x1 },
    { "RIGHT", 0x2 },
    { "FULL1", 0x3 },
    { "FULL2", 0x4 },
    { 0, 0 },
    { "LEVELSTATUS", 0 },
    { "NEW", 0 },
    { "NEXT", 0x1 },
    { "DONE", 0x2 },
    { "LOCKED", 0x3 },
    { 0, 0 },
    { "GAMESTATUS", 0 },
    { "NONE", 0 },
    { "FRONTEND", 0x1 },
    { "UNITS", 0x2 },
    { "CONCEPT", 0x4 },
    { "CREDITS", 0x8 },
    { "ENDCREDITS", 0x10 },
    { "TRAINING", 0x20 },
    { "PROLOGUE", 0x40 },
    { "PLAY", 0x100 },
    { "QUIT", 0x200 },
    { "LOSE", 0x400 },
    { "WIN", 0x800 },
    { "MPPLAY", 0x1000 },
    { "MPLOBBY", 0x2000 },
    { "MPLOSE", 0x4000 },
    { "MPWIN", 0x8000 },
    { "CLIENT", 0x10000000 },
    { "SERVER", 0x20000000 },
    { 0, 0 },
    { "VIDEO", 0 },
    { "OFF", 0 },
    { "ONCE", 0x1 },
    { "LOOPED", 0x2 },
    { 0, 0 },
    { "CARD", 0 },
    { "NONE", 0 },
    { "Access", 0x1 },
    { "AllocFailed", 0x2 },
    { "Busy", 0x3 },
    { "Corrupt", 0x4 },
    { "ECCCritical", 0x5 },
    { "Exists", 0x6 },
    { "Invalid", 0x7 },
    { "MaxBlocks", 0x8 },
    { "MaxFD", 0x9 },
    { "MaxFiles", 0xa },
    { "NoExists", 0xb },
    { "NotEmpty", 0xc },
    { "OpenFD", 0xd },
    { "Authentication", 0xe },
    { "Unknown", 0xf },
    { "FatalError", 0x10 },
    { "NotReady", 0x11 },
    { "InitFailes", 0x12 },
    { "NoMemory", 0x13 },
    { "NoInodes", 0x14 },
    { "NoBlocks", 0x15 },
    { "WriteError", 0x16 },
    { "ReadError", 0x17 },
    { "CRCFailure", 0x18 },
    { "UnknownOp", 0x19 },
    { "UnknownOpState", 0x1a },
    { "UnknownError", 0x1b },
    { 0, 0 },
    { "MPGame", 0 },
    { "Waiting", 0x1 },
    { "Playing", 0x2 },
    { "Finished", 0x3 },
    { "Locked", 0x4 },
    { "Error", 0x5 },
    { 0, 0 },
    { "LOBBY", 0 },
    { "OK", 0x1 },
    { "Waiting", 0x2 },
    { "ServerLost", 0x3 },
    { "Joining", 0x4 },
    { "Error", 0x5 },
    { 0, 0 },
    { "NETWORK", 0 },
    { "OK", 0x1 },
    { "Initialising", 0x2 },
    { "GetServers", 0x3 },
    { "InterfaceFailed", 0x4 },
    { "DHCPFailed", 0x5 },
    { "LoginFailed", 0x6 },
    { "LostConnection", 0x7 },
    { "Creating", 0x8 },
    { "CreateFailed", 0x9 },
    { "Joining", 0xa },
    { "JoinFailed", 0xb },
    { "SO_E2BIG", 0xc },
    { "SO_EACCES", 0xd },
    { "SO_EADDRINUSE", 0xe },
    { "SO_EADDRNOTAVAIL", 0xf },
    { "SO_EAFNOSUPPORT", 0x10 },
    { "SO_EAGAIN", 0x11 },
    { "SO_EALREADY", 0x12 },
    { "SO_EBADF", 0x13 },
    { "SO_EBADMSG", 0x14 },
    { "SO_EBUSY", 0x15 },
    { "SO_ECANCELED", 0x16 },
    { "SO_ECHILD", 0x17 },
    { "SO_ECONNABORTED", 0x18 },
    { "SO_ECONNREFUSED", 0x19 },
    { "SO_ECONNRESET", 0x1a },
    { "SO_EDEADLK", 0x1b },
    { "SO_EDESTADDRREQ", 0x1c },
    { "SO_EDOM", 0x1d },
    { "SO_EDQUOT", 0x1e },
    { "SO_EEXIST", 0x1f },
    { "SO_EFAULT", 0x20 },
    { "SO_EFBIG", 0x21 },
    { "SO_EHOSTUNREACH", 0x22 },
    { "SO_EIDRM", 0x23 },
    { "SO_EILSEQ", 0x24 },
    { "SO_EINPROGRESS", 0x25 },
    { "SO_EINTR", 0x26 },
    { "SO_EINVAL", 0x27 },
    { "SO_EIO", 0x28 },
    { "SO_EISCONN", 0x29 },
    { "SO_EISDIR", 0x2a },
    { "SO_ELOOP", 0x2b },
    { "SO_EMFILE", 0x2c },
    { "SO_EMLINK", 0x2d },
    { "SO_EMSGSIZE", 0x2e },
    { "SO_EMULTIHOP", 0x2f },
    { "SO_ENAMETOOLONG", 0x30 },
    { "SO_ENETDOWN", 0x31 },
    { "SO_ENETRESET", 0x32 },
    { "SO_ENETUNREACH", 0x33 },
    { "SO_ENFILE", 0x34 },
    { "SO_ENOBUFS", 0x35 },
    { "SO_ENODATA", 0x36 },
    { "SO_ENODEV", 0x37 },
    { "SO_ENOENT", 0x38 },
    { "SO_ENOEXEC", 0x39 },
    { "SO_ENOLCK", 0x3a },
    { "SO_ENOLINK", 0x3b },
    { "SO_ENOMEM", 0x3d },
    { "SO_ENOPROTOOPT", 0x3e },
    { "SO_ENOSPC", 0x3f },
    { "SO_ENOSR", 0x40 },
    { "SO_ENOSTR", 0x41 },
    { "SO_ENOSYS", 0x42 },
    { "SO_ENOTCONN", 0x43 },
    { "SO_ENOTDIR", 0x44 },
    { "SO_ENOTEMPTY", 0x45 },
    { "SO_ENOTSOCK", 0x46 },
    { "SO_ENOTSUP", 0x47 },
    { "SO_ENOTTY", 0x48 },
    { "SO_ENXIO", 0x49 },
    { "SO_EOPNOTSUPP", 0x4a },
    { "SO_EOVERFLOW", 0x4b },
    { "SO_EPERM", 0x4c },
    { "SO_EPIPE", 0x4d },
    { "SO_EPROTO", 0x4e },
    { "SO_EPROTONOSUPPORT", 0x4f },
    { "SO_EPROTOTYPE", 0x50 },
    { "SO_ERANGE", 0x51 },
    { "SO_EROFS", 0x52 },
    { "SO_ESPIPE", 0x53 },
    { "SO_ESRCH", 0x54 },
    { "SO_ESTALE", 0x55 },
    { "SO_ETIME", 0x56 },
    { "SO_ETIMEDOUT", 0x57 },
    { "SO_ETXTBSY", 0x58 },
    { "SO_EWOULDBLOCK", 0x59 },
    { "SO_EXDEV", 0x5a },
    { "UNKNOWN", 0x5b },
    { 0, 0 },
    { "GAMETYPE", 0 },
    { "Frontend", 0 },
    { "Frontend2", 0x1 },
    { "SinglePlayer", 0x2 },
    { "Skirmish", 0x3 },
    { "Assault", 0x4 },
    { "Coop", 0x5 },
    { "MiniGame", 0x6 },
    { "Unknown", 0x7 },
    { 0, 0 },
    { "MATCHRESULT", 0 },
    { "Started", 0 },
    { "Lost", 0x1 },
    { "C", 0x2 },
    { "B", 0x3 },
    { "A", 0x4 },
    { "S", 0x5 },
    { 0, 0 },
    { "PLAYER_INDEX", 0 },
    { "Any", 0xffffffff },
    { "One", 0 },
    { "Two", 0x1 },
    { 0, 0 },
    { "NAMECHECKRESULT", 0 },
    { "Pending", 0 },
    { "Allowed", 0x1 },
    { "Denied", 0x2 },
    { 0, 0 },
    { "MissionData", 0 },
    { "MinTime", 0x1 },
    { "MaxTime", 0x2 },
    { "CurrentTime", 0x3 },
    { "BestTime", 0x4 },
    { "TroopBirths", 0x1 },
    { "TroopDeaths", 0x2 },
    { "GroundBirths", 0x3 },
    { "GroundDeaths", 0x4 },
    { "AirBirths", 0x5 },
    { "AirDeaths", 0x6 },
    { "WaterBirths", 0x7 },
    { "WaterDeaths", 0x8 },
    { "ObjTotal", 0x9 },
    { "ObjCompleted", 0xa },
    { 0, 0 },
    { "CursorState", 0 },
    { "None", 0 },
    { "Normal", 0x1 },
    { "Selected", 0x2 },
    { "Held", 0x3 },
    { 0, 0 },
    { 0, 0 },
};

#pragma sym off

// fills the emergency reserve with blocks of the heap, halving the size where a block does not fit.
static void allocReserve(u32 depth, u32 size) {
    if (sNumReserveBlocks >= 128 || depth > 7) {
        return;
    }
    void* block = gLuaHeap.mHeap.alloc(size);
    if (block) {
        sReserveBlocks[sNumReserveBlocks++] = block;
    } else {
        size >>= 1;
        allocReserve(depth + 1, size);
        allocReserve(depth + 1, size);
    }
}

static void freeReserve() {
    for (u32 i = 0; i < sNumReserveBlocks; i++) {
        gLuaHeap.mHeap.free(sReserveBlocks[i], 0);
        sReserveBlocks[i] = 0;
    }
    sNumReserveBlocks = 0;
}

// Lua's l_realloc. When the heap is full: the reserve is freed and a full collection
// runs, then the allocation is tried again.
void* kRealloc(void* block, unsigned long oldSize, unsigned long newSize) {
    if (!sInGarbageCollect && sNumReserveBlocks == 0) {
        allocReserve(0, 0x1000);
    }
    long growth = newSize - oldSize;
    sLuaHeapFree -= growth;
    void* result = gLuaHeap.mHeap.realloc(block, 0, newSize);
    if (!result) {
        freeReserve();
        sInGarbageCollect = true;
        lua_setgcthreshold(gScriptManager.mManager.mL, 0);
        sInGarbageCollect = false;
        result = gLuaHeap.mHeap.realloc(block, 0, newSize);
    }
    if (!result) {
        gActiveLog->print("Lua: Out of memory");
    } else if (growth > 0) {
        memset((char*)result + oldSize, 0, growth);
    }
    return result;
}

// Lua's l_free
void kFree(void* block, unsigned long oldSize) {
    sLuaHeapFree += oldSize;
    gLuaHeap.mHeap.free(block, 0);
}

// Lua's lua_assert (compiled out)
void kassert(bool c) {
}

void initScripts() {
    u32 size = (gLevelSettings->mLuaScriptMemory + 100) << 10;
    sLuaHeapFree = size;
    gLuaHeap.init("Lua Heap", size);
    reportMemUsage(0);
    sInitialising = 0;
    sAbortScripts = false;
    gRadioSuppressCount = 0;
    gTargetedObjectId = gNoObject[0];
    gCurrentThread = 0;
    gShowTimer = 0;
    luaSetCFunctionCallHook(callHook);
}

// Lua's type names, in LUA_T* order (dead, see sUnitTypeNames)
extern const char sLuaTypeNames[9][10] = {
    "Nil", "Boolean", "LightData", "Number", "String", "Table", "Function", "UserData", "Thread"
};

void shutdownScripts() {
    freeReserve();
    reportMemUsage(0);
    gLuaHeap.shutdown();
    sInitialising = 0;
}

// whether argument idx is a number (the warning naming the caller is compiled out).
static bool checkNumber(lua_State* L, int idx) {
    if (lua_isnumber(L, idx)) {
        return true;
    }
    lua_type(L, idx);
    lua_Debug ar;
    lua_getstack(L, 0, &ar);
    lua_getinfo(L, "n", &ar);
    return false;
}

// Argument idx as an integer (and as an object id).
// The selected save profile.
inline cSaveProfile& currentProfile() {
    return gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile];
}

// The profile's 24 level records (the u8 index is compared signed).
inline bool isLevel(int level) {
    return level < 24;
}

// the count taken whole: only the level test sees the byte
inline void setLevelsDone(cSaveProfile& profile, u32 levels) {
    if (isLevel((u8)levels)) {
        profile.mLevelsDone = levels;
    }
}

// The highest level attempted or done (bit 0 is not a level).
inline u8 highestAttempted(const cSaveProfile& profile) {
    for (int i = 31; i > 0; i--) {
        if (profile.mMissionsAttempted & (1 << i)) {
            return i;
        }
    }
    return 0;
}

inline int toInt(lua_State* L, int idx) {
    checkNumber(L, idx);
    return (int)lua_tonumber(L, idx);
}

inline cObjectId toObjectId(lua_State* L, int idx) {
    cObjectId id;
    id.mValue = toInt(L, idx);
    return id;
}

// The object registered under an id kept as a plain number.
inline cReflect* findObject(s32 value) {
    cObjectId id;
    id.mValue = value;
    return findObject(id);
}

inline bool toBool(lua_State* L, int idx) {
    return lua_toboolean(L, idx) != 0;
}

inline u32 toUnsigned(lua_State* L, int idx) {
    checkNumber(L, idx);
    return (u32)lua_tonumber(L, idx);
}

// A number argument as a flag.
inline bool toNonzero(lua_State* L, int idx) {
    checkNumber(L, idx);
    return (u32)lua_tonumber(L, idx) != 0;
}

// A boolean argument, or a number (nonzero is true).
inline bool toFlag(lua_State* L, int idx) {
    return (lua_type(L, idx) == LUA_TBOOLEAN ? lua_toboolean(L, idx) : toUnsigned(L, idx)) != 0;
}

inline f32 toFloat(lua_State* L, int idx) {
    checkNumber(L, idx);
    return lua_tonumber(L, idx);
}

// The argument as Lua's double.
inline double toNumber(lua_State* L, int idx) {
    checkNumber(L, idx);
    return lua_tonumber(L, idx);
}

// raises a Lua error, prefixed with the calling script's position and the function's name.
void scriptError(lua_State* L, const char* fmt, ...) {
    va_list args;
    lua_Debug ar;
    int count = 2;
    if (lua_getstack(L, 1, &ar) && lua_getinfo(L, "Snl", &ar) && ar.currentline > 0) {
        lua_pushfstring(L, "%s (%d): ", ar.short_src, ar.currentline);
    } else {
        lua_pushstring(L, "<No caller info>: ");
    }
    if (lua_getstack(L, 0, &ar) && lua_getinfo(L, "Sn", &ar)) {
        lua_pushfstring(L, "%s: ", ar.name);
        count = 3;
    }
    va_start(args, fmt);
    lua_pushvfstring(L, fmt, args);
    va_end(args);
    lua_concat(L, count);
    lua_error(L);
}

static void invalidObjectError(lua_State* L, cObjectId id) {
    scriptError(L, "invalid object ID of %d", id.mValue);
}

// NumItemsInArea's sphere query callback: characters, surface and air vehicles count 1, buildings their
// passengers; only living units
static bool countInArea(sVector4* sphere, void* user) {
    sAreaCount* count = static_cast<sAreaCount*>(user);
    if (count) {
        sCollisionShape* shape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50);   // the query passes &shape->mSphere
        cReflect* object = shape->mpOwner;
        if (count->mFiltered && (count->mFlags & shape->mFlags) != count->mFlags) {
            return true;
        }
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->getHealth() > 0.0f) {
                if (unit->isKindOf(&cCharacter::sClass) || unit->isKindOf(&cSurfaceVehicle::sClass) ||
                    unit->isKindOf(&cAirVehicle::sClass)) {
                    count->mCount++;
                }
                if (unit->isKindOf(&cBuildingImp::sClass)) {
                    count->mCount += static_cast<cBuildingImp*>(unit)->getPassengerCount();
                }
            }
        }
        return true;
    }
    return false;
}

// empty (ReportMemUsage's label; 0 after init, shutdown and registration)
void reportMemUsage(const char* label) {
}

void registerScriptFunctions(lua_State* L) {
    registerFunctions(L, sGameFunctions);
    if (gGame.mbFrontend) {
        registerFunctions(L, sFrontendFunctions);
    }
    reportMemUsage(0);
}

void registerScriptTables(lua_State* L) {
    createMetatables(L);
    registerConstants(L, sGameConstants);
    registerConstants(L, sFrontendConstants);
    createNetVariables(L);
}

// a metatable with the given global functions as __index, __newindex and __gc, stored in the globals
// under the light userdata key (or left on the stack without one).
static void createMetatable(lua_State* L, const char* index, const char* newIndex, const char* gc, const char* key) {
    lua_newtable(L);
    if (index) {
        lua_pushstring(L, sIndex);
        lua_pushstring(L, index);
        lua_gettable(L, LUA_GLOBALSINDEX);
        lua_settable(L, -3);
    }
    if (newIndex) {
        lua_pushstring(L, sNewIndex);
        lua_pushstring(L, newIndex);
        lua_gettable(L, LUA_GLOBALSINDEX);
        lua_settable(L, -3);
    }
    if (gc) {
        lua_pushstring(L, sGc);
        lua_pushstring(L, gc);
        lua_gettable(L, LUA_GLOBALSINDEX);
        lua_settable(L, -3);
    }
    if (key) {
        lua_pushlightuserdata(L, (void*)key);
        lua_pushvalue(L, -2);
        lua_settable(L, LUA_GLOBALSINDEX);
        lua_pop(L, 1);
    }
}

// registers each {name, function} row as a global; returns the count.
static int registerFunctions(lua_State* L, const luaL_reg* functions) {
    int count = 0;
    while (functions->func) {
        lua_pushstring(L, functions->name);
        lua_pushcclosure(L, functions->func, 0);
        lua_settable(L, LUA_GLOBALSINDEX);
        functions++;
        count++;
    }
    return count;
}

// each table of constants becomes a global table of numbers.
static void registerConstants(lua_State* L, const sScriptConstant* constant) {
    while (constant->mName) {
        lua_pushstring(L, constant->mName);
        lua_newtable(L);
        while ((++constant)->mName) {
            lua_pushstring(L, constant->mName);
            lua_pushnumber(L, constant->mValue);
            lua_settable(L, -3);
        }
        lua_settable(L, LUA_GLOBALSINDEX);
        constant++;
    }
}

static void createMetatables(lua_State* L) {
    createMetatable(L, sConstantTableIndexHandler, sConstantTableNewIndexHandler, 0, sConstMt);
    createMetatable(L, sReadOnlyTableIndexHandler, sReadOnlyTableNewIndexHandler, 0, sReadOnlyMt);
    createMetatable(L, sNetVariableTableIndexHandler, sNetVariableTableNewIndexHandler, 0, sNetVarsMt);
    createMetatable(L, 0, 0, sUnitGroupGCHandler, sUnitGroupMt);
    lua_pushlightuserdata(L, (void*)sRealTable);
    lua_newtable(L);
    lua_settable(L, LUA_GLOBALSINDEX);
    createMetatable(L, sGlobalIndexHandler, sGlobalNewIndexHandler, 0, 0);
    lua_setmetatable(L, LUA_GLOBALSINDEX);
}

// netvariable.host and netvariable.player1-4, each a table whose values live in its "realtable".
static void createNetVariables(lua_State* L) {
    int players[] = { -1, 1, 2, 3, 4, 0 };
    lua_pushstring(L, sNetVariable);
    lua_newtable(L);
    lua_settable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, sNetVariable);
    lua_gettable(L, LUA_GLOBALSINDEX);
    for (int* player = players; *player != 0; player++) {
        const int& index = *player;
        pushPlayerName(L, index);
        lua_newtable(L);
        lua_pushlightuserdata(L, (void*)sRealTable);
        lua_newtable(L);
        lua_settable(L, -3);
        lua_pushlightuserdata(L, (void*)sNetVarsPlayer);
        lua_pushnumber(L, *player);
        lua_settable(L, -3);
        lua_pushlightuserdata(L, (void*)sNetVarsMt);
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_setmetatable(L, -2);
        lua_settable(L, -3);
    }
    lua_pushlightuserdata(L, (void*)sReadOnlyMt);
    lua_rawget(L, LUA_GLOBALSINDEX);
    lua_setmetatable(L, -2);
    lua_pop(L, 1);
}

static void pushPlayerName(lua_State* L, int player) {
    if (player == -1) {
        lua_pushstring(L, "host");
    } else {
        lua_pushfstring(L, "player%d", player);
    }
}

#pragma sym on
#include "game/scriptBindingsImpl.h"
#include "game/cCubicCurve.h"
#include "game/fxString.h"
#include "game/cInteractionState.h"

// pushes table[key] of the "realtable" stored in the table at tableIdx.
static void getRealValue(lua_State* L, int tableIdx, int keyIdx) {
    lua_pushlightuserdata(L, (void*)sRealTable);
    lua_rawget(L, tableIdx);
    lua_pushvalue(L, keyIdx);
    lua_gettable(L, -2);
}

// index of the lowest set bit of the first 25, or -1.
static int lowestBit(u32 flags) {
    int result = -1;
    int i;
    u32 bit;
    for (bit = 1, i = 0; i < 25; i++) {
        if (flags & bit) {
            result = i;
            break;
        }
        bit <<= 1;
    }
    return result;
}

// clampByOd with the upper bound by reference: a global bound is read again inside the clamp
static inline f32 clampByOdRef(f32 x, f32 lo, const f32& hi) {
    f32 d = hi - x;
    x = d >= 0.0f ? x : hi;
    d = x - lo;
    return d >= 0.0f ? x : lo;
}

// time left on the mission timer, in [0, its length]; on the network clock in a network game.
f32 timerRemaining(int localClock) {
    f32 now;
    if (gGame.mIsNetworkGame && localClock == 0) {
        int ms;
        getTimeMs(&ms);
        now = 0.001f * ms;
    } else {
        now = gGameTime;
    }
    f32 remaining = sTimerEnd - now;
    return clampByOdRef(remaining, 0.0f, sTimerEnd);
}

int CreateGroup(lua_State* L) {
    newGroup(L);
    return 1;
}

int CopyGroup(lua_State* L) {
    scriptTrace(L, 1);
    sUnitGroup* source = getGroup(L, 1);
    sUnitGroup* copy = newGroup(L);
    if (source) {
        for (cUnit* unit = source->getFirst(); unit; unit = source->getNext()) {
            copy->addUnit(unit);
        }
    }
    return 1;
}

static u32 hasGroupType(cUnit* unit, u32 flags);

// AddToGroup's area query callback: living characters, surface and air vehicles in the health range and of
// the type go into the group
static bool addInArea(sVector4* sphere, void* user) {
    sGroupArea* area = static_cast<sGroupArea*>(user);
    sCollisionShape* shape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50);   // the query passes &shape->mSphere
    cReflect* object = shape->mpOwner;
    if (object->isKindOf(&cCharacter::sClass) || object->isKindOf(&cSurfaceVehicle::sClass) ||
        object->isKindOf(&cAirVehicle::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (objectIsLive(unit)) {
            bool add = true;
            u8 health = unit->getHealthPercent();
            if (health < area->mMinHealth || health > area->mMaxHealth) {
                add = false;
            }
            if (add && area->mType != 0xFFFFFFFF) {
                add = hasGroupType(unit, area->mType) != 0;
            }
            if (add) {
                area->mpGroup->addUnit(unit);
            }
        }
    }
    return true;
}

// whether the unit's group type (constant.GTYPE) is in the flags; type 0 is in none
static u32 hasGroupType(cUnit* unit, u32 flags) {
    int type = unit->getGroupType();
    return type ? flags & (1 << type) : 0;
}

int EndFrame(lua_State* L) {
    return gCurrentThread->yield();
}

// whether two objects are less than range apart on the ground
static bool isInRange(cWorldObject* object, cWorldObject* other, f32 range) {
    sVector4 offset = psSub3(object->mPosition, other->mPosition);
    return offset.x * offset.x + offset.z * offset.z < range * range;
}

// whether a unit of the group is in range of the object
static bool isInRange(cWorldObject* object, sUnitGroup* group, f32 range) {
    for (cWorldObject* unit = group->getFirst(); unit; unit = group->getNext()) {
        if (isInRange(unit, object, range)) {
            return true;
        }
    }
    return false;
}

// whether a unit of the first group is in range of a unit of the second
static bool isInRange(sUnitGroup* group, sUnitGroup* other, f32 range) {
    for (cWorldObject* unit = group->getFirst(); unit; unit = group->getNext()) {
        if (isInRange(unit, other, range)) {
            return true;
        }
    }
    return false;
}

// IsInRange(object or group, object or group, range): on the ground
int IsInRange(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 3);
    cObjectId id = toObjectId(L, 1);
    cObjectId otherId = toObjectId(L, 2);
    cWorldObject* object = 0;
    cWorldObject* other = 0;
    sUnitGroup* group = getGroup(L, 1);
    sUnitGroup* otherGroup = getGroup(L, 2);
    f32 range = toFloat(L, 3);
    cReflect* found = findObject(id);
    if (found && found->isKindOf(&cWorldObject::sClass)) {
        object = static_cast<cWorldObject*>(found);
    }
    found = findObject(otherId);
    if (found && found->isKindOf(&cWorldObject::sClass)) {
        other = static_cast<cWorldObject*>(found);
    }
    if (group) {
        if (otherGroup) {
            lua_pushboolean(L, isInRange(group, otherGroup, range));
        } else if (other) {
            lua_pushboolean(L, isInRange(other, group, range));
        } else {
            invalidObjectError(L, otherId);
        }
    } else if (object) {
        if (otherGroup) {
            lua_pushboolean(L, isInRange(object, otherGroup, range));
        } else if (other) {
            lua_pushboolean(L, isInRange(object, other, range));
        } else {
            invalidObjectError(L, otherId);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetRange(object, object): the distance between them
int GetRange(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cObjectId otherId = toObjectId(L, 2);
    cWorldObject* object;
    cWorldObject* other;
    cReflect* found = findObject(id);
    if (found && found->isKindOf(&cWorldObject::sClass)) {
        object = static_cast<cWorldObject*>(found);
    } else {
        invalidObjectError(L, id);
        return 0;
    }
    found = findObject(otherId);
    if (found && found->isKindOf(&cWorldObject::sClass)) {
        other = static_cast<cWorldObject*>(found);
    } else {
        invalidObjectError(L, otherId);
        return 0;
    }
    f32 range;
    if (object != other) {
        sVector4 offset = psSub3(object->mPosition, other->mPosition);
        range = vecLength(&offset);
    } else {
        range = 0.0f;
    }
    lua_pushnumber(L, range);
    return 1;
}

// GetKiller(unit): the id of what killed the unit
int GetKiller(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushnumber(L, gNoObject[0]);
        return 1;
    }
    if (unit) {
        lua_pushnumber(L, unit->mKillerId);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// FindDeadUnit(army, flags[, range]): a dead unit of the army whose type is the lowest flag set
int FindDeadUnit(lua_State* L) {
    scriptTrace(L, 2, 3);
    int args = lua_gettop(L);
    u32 armyIndex = toUnsigned(L, 1);
    u32 flags = toUnsigned(L, 2);
    if (args == 3) {
        toFloat(L, 3);
    }
    int army = armyFromMask(armyIndex);
    checkArmyAuthority(L, army);
    int type = lowestBit(flags);
    cObjectHeader* unit = unitFindDeadOfArmy(army, type, 0, 0);
    if (unit) {
        lua_pushnumber(L, unit->mId);
    } else {
        lua_pushnumber(L, gNoObject[0]);
    }
    return 1;
}

// ReviveDeadUnit(unit[, x, z, heading[, height]]): heading in degrees
int ReviveDeadUnit(lua_State* L) {
    int args = lua_gettop(L);
    if (args >= 2) {
        scriptTrace(L, 4, 5);
    } else {
        scriptTrace(L, 1);
    }
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    if (unit && (!gGame.mIsNetworkGame || !unit->mRemote)) {
        if (unitCanRevive(unit)) {
            sReviveSpot spot;
            sReviveSpot* where = 0;
            if (args >= 2) {
                spot.mPosition.x = toFloat(L, 2);
                spot.mPosition.y = 0.0f;
                spot.mPosition.z = toFloat(L, 3);
                if (args == 5) {
                    unit->findFreePlace(&spot.mPosition, toFloat(L, 5), 0, 0);
                }
                spot.mHeading = GAME_DEG_TO_RAD * toFloat(L, 4);
                where = &spot;
            }
            unitReviveAtSpot(unit, where);
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    }
    return 1;
}

// IsReadyToRevive(unit)
int IsReadyToRevive(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    if (unit) {
        if (unitCanRevive(unit)) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    }
    return 1;
}

// WillReviveInGuard(unit)
int WillReviveInGuard(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    if (unit) {
        if (unitWillReviveInGuard(unit)) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    }
    return 1;
}

// Vanish(unit)
int Vanish(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(toObjectId(L, 1)));
    if (unit) {
        unit->vanish();
    }
    return 0;
}

// SetCamera(camera[, player]): in a network game only for the local player
int SetCamera(lua_State* L) {
    cObjectId camera;
    scriptTrace(L, 1, 2);
    camera = toObjectId(L, 1);
    if (gGame.mIsNetworkGame && lua_gettop(L) > 1) {
        u32 player = toInt(L, 2);
        if (player != gGame.mpSession->getLocalPlayer()) {
            lua_pushboolean(L, false);
            return 1;
        }
    }
    lua_pushboolean(L, gCameraManager.setCamera(camera, 0).mPrevious.mValue);
    return 1;
}

// CameraFade(direction[, wait[, seconds]]): 0 fades in (gCameraFade.fadeIn), 1 fades out; with wait 1 the script sleeps
// until the fade ends
int CameraFade(lua_State* L) {
    scriptTrace(L, 1, 3);
    f32 duration = 0.2f;
    int direction = toInt(L, 1);
    if (lua_gettop(L) > 2) {
        duration = toFloat(L, 3);
    }
    if (direction == 0) {
        gCameraManager.fadeIn(duration);
    } else if (direction == 1) {
        gCameraManager.fadeOut(duration);
    }
    if (lua_gettop(L) > 1 && toInt(L, 2) == 1) {
        gCurrentThread->sleepUntil(duration + gGameTime, false);
        return gCurrentThread->yield();
    }
    lua_pushboolean(L, false);
    return 1;
}

// CameraSetTarget(camera, target)
int CameraSetTarget(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId cameraId = toObjectId(L, 1);
    cObjectId targetId = toObjectId(L, 2);
    cCamera* camera = static_cast<cCamera*>(findObject(cameraId));
    cReflect* target = findObject(targetId);
    if (camera && target) {
        cameraSetTarget(camera, target, 1, 1);
        if (camera->mCamType == 0) {
            cameraSetTypeIfAllowed(camera, 2);
        }
    }
    lua_pushboolean(L, false);
    return 1;
}

// CameraSetFOV(camera[, fov[, blend[, rate[, wait]]]]): degrees; blend 0 sets it at once, else it moves
// rate degrees per second; with wait 1 the script sleeps until it gets there
static inline f32 gameSeconds() { return gGameTime; }

int CameraSetFOV(lua_State* L) {
    scriptTrace(L, 1, 5);
    f32 fov;
    f32 from = 0.7853982f;
    f32 rate = 0.08726646f;
    int blend = 0;
    cCamera* camera = static_cast<cCamera*>(findObject(toObjectId(L, 1)));
    if (camera && camera->mpView) {
        if (lua_gettop(L) > 1) {
            fov = GAME_DEG_TO_RAD * toFloat(L, 2);
        } else {
            fov = camera->mBase->mFov;
        }
        if (lua_gettop(L) > 2) {
            blend = toInt(L, 3);
        }
        if (blend == 0) {
            cameraSetViewFov(camera, fov);
            cameraSetFov(camera, fov);
        } else {
            if (lua_gettop(L) > 3) {
                rate = GAME_DEG_TO_RAD * toFloat(L, 4);
            } else {
                rate = camera->mBase->mFovAccel;
            }
            from = camera->mpView->mFov;
            cameraSetFovAccel(camera, rate);
            cameraSetFov(camera, fov);
        }
        if (lua_gettop(L) > 4 && toInt(L, 5) == 1) {
            f32 duration = absf(fov - from) / absf(rate);
            gCurrentThread->sleepUntil(duration + gameSeconds(), false);
            return gCurrentThread->yield();
        }
    }
    lua_pushboolean(L, false);
    return 1;
}

// CameraShake(camera, intensity): intensity in [0, 1]
int CameraShake(lua_State* L) {
    scriptTrace(L, 2);
    cCamera* camera = static_cast<cCamera*>(findObject(toObjectId(L, 1)));
    if (camera) {
        f32 intensity = toFloat(L, 2);
        cameraAddShake(camera, clampByOd(intensity, 0.0f, 1.0f));
    }
    return 0;
}

// CameraSetWaypoint(camera, waypoint)
int CameraSetWaypoint(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId cameraId = toObjectId(L, 1);
    cObjectId waypointId = toObjectId(L, 2);
    cReflect* camera = findObject(cameraId);
    cReflect* waypoint = findObject(waypointId);
    if (camera && waypoint) {
        cameraSetTypeIfAllowed(static_cast<cCamera*>(camera), 5);
        cameraSetWaypoint(static_cast<cCamera*>(camera), waypoint);
    }
    return 0;
}

// CameraGetLastWaypointCount(camera, which)
int CameraGetLastWaypointCount(lua_State* L) {
    scriptTrace(L, 2);
    int count = 0;
    cCamera* camera = static_cast<cCamera*>(findObject(toObjectId(L, 1)));
    if (camera) {
        if (toInt(L, 2) == 0) {
            count = cameraGetWaypointCount(camera, 1);
        } else {
            count = cameraGetWaypointCount(camera, 0);
        }
    }
    lua_pushnumber(L, count);
    return 1;
}

// reads its argument and does nothing in this build
int CameraSetPanTiltLimits(lua_State* L) {
    toFloat(L, 1);
    return 0;
}

// SetHudState(player, item, state[, value][, x, y, scale]): value only for state 2
int SetHudState(lua_State* L) {
    commandCheck(L);
    int player = toInt(L, 1);
    if (player < 0 || player > 1) {
        return 0;
    }
    cHUD* hud = hudGetByPlayerIndex(player);
    if (hud) {
        u32 item = toInt(L, 2);
        s32 state = toInt(L, 3);
        f32 value = 0.0f;
        f32 x = 320.0f;
        f32 y = 240.0f;
        f32 scale = 1.0f;
        int arg = 4;
        if (state == 2) {
            value = toFloat(L, 4);
            arg = 5;
        }
        if (lua_gettop(L) > 4) {
            // the argument macro evaluates arg++ twice: x and y come from every other argument
            checkNumber(L, arg++);
            x = lua_tonumber(L, arg++);
            checkNumber(L, arg++);
            y = lua_tonumber(L, arg++);
            scale = toFloat(L, arg);
        }
        hudSetItemState(hud, item, state, value, x, y, scale);
    }
    return 0;
}

// SetTutorialItemSolid(player, item, solid)
int SetTutorialItemSolid(lua_State* L) {
    int player = toInt(L, 1);
    if (player < 0 || player > 1) {
        return 0;
    }
    cHUD* hud = hudGetByPlayerIndex(player);
    if (hud) {
        checkNumber(L, 2);
        int item = lua_tonumber(L, 2);
        hudSetTutorialItemSolid(hud, item, toBool(L, 3));
    }
    return 0;
}

// ActivateTutorialWarning(player, on)
int ActivateTutorialWarning(lua_State* L) {
    int player = toInt(L, 1);
    int on = toInt(L, 2);
    if (player < 0 || player > 1) {
        return 0;
    }
    cHUD* hud = hudGetByPlayerIndex(player);
    if (hud) {
        hudActivateTutorialWarning(hud, on != 0);
    }
    return 0;
}

// GetHudState(player, item)
int GetHudState(lua_State* L) {
    scriptTrace(L, 2);
    int player = toInt(L, 1);
    if (player < 0 || player > 1) {
        lua_pushnumber(L, 0.0);
        return 1;
    }
    cHUD* hud = hudGetByPlayerIndex(player);
    int state = 1;
    if (hud) {
        state = hudGetItemState(hud, toInt(L, 2));
    }
    lua_pushnumber(L, state);
    return 1;
}

int ResetCommandBar(lua_State* L) {
    scriptTrace(L, 0);
    hudSelectItemByCursor(hudGetByPlayerIndex(0)->getUnitSelector());
    return 1;
}

// SetHUDMultiplePlayerArmies(player, on): returns 1 without pushing a value
int SetHUDMultiplePlayerArmies(lua_State* L) {
    scriptTrace(L, 2);
    cHUD* hud = hudGetByPlayerIndex(toInt(L, 1));
    if (hud) {
        hud->mMultiplePlayerArmies = toBool(L, 2);
    }
    return 1;
}

// RepositionSkirmishScoreBoxes(player, on)
int RepositionSkirmishScoreBoxes(lua_State* L) {
    scriptTrace(L, 2);
    cHUD* hud = hudGetByPlayerIndex(toInt(L, 1));
    if (hud) {
        hudRepositionSkirmishScoreBoxes(hud, toBool(L, 2));
    }
    return 0;
}

// whether the optional argument idx is given and is 1
static bool isOptionSet(lua_State* L, u32 idx) {
    if (lua_gettop(L) < idx) {
        return false;
    }
    return toUnsigned(L, idx) == 1;
}

// the same test, for the second option of the orders (GoToArea, FollowWaypoint)
static bool isOptionSet2(lua_State* L, u32 idx) {
    if (lua_gettop(L) < idx) {
        return false;
    }
    return toUnsigned(L, idx) == 1;
}

// FollowUnit(unit or group, target, distance[, ?, option]): orders the unit (or each unit of the group) to
// follow the target
int FollowUnit(lua_State* L) {
    scriptTrace(L, 4, 5);
    cObjectId targetId = toObjectId(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* target = findObject(targetId);
    cReflect* object = findObject(id);
    if (target && target->isKindOf(&cUnit::sClass)) {
        cFollowObjectOrderMessage order(orderTarget(target));
        order.mTime = toFloat(L, 3);
        order.mFlag12 = 1;
        order.mFlag11 = isOptionSet(L, 5);
        sUnitGroup* group = getGroup(L, 1);
        if (group) {
            cUnit* first = group->getFirst();
            if (first->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            postOrder(group->mpGroup, &order, gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else if (object && object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            postOrder(unit, &order, gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            invalidObjectError(L, id);
        }
    } else {
        invalidObjectError(L, targetId);
    }
    return 1;
}

// GoToArea(unit or group, x, z, radius[, ?][, option, option2]): orders the unit (or group) to the area
int GoToArea(lua_State* L) {
    scriptTrace(L, 4, 7);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    cGoToAreaOrderMessage order;
    order.mPos.x = toFloat(L, 2);
    order.mPos.z = toFloat(L, 3);
    order.mRadius = toFloat(L, 4);
    order.mFlag12 = 1;
    if (lua_gettop(L) == 5) {
        order.mScriptOption = toUnsigned(L, 5);
    }
    order.mFlag11 = isOptionSet(L, 6);
    order.mbLinkable = isOptionSet2(L, 7);
    sUnitGroup* group = getGroup(L, 1);
    if (group) {
        if (group->getFirst() && group->getFirst()->mRemote) {
            lua_pushboolean(L, false);
            return 1;
        }
        postOrder(group->mpGroup, &order, gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId);
        lua_pushboolean(L, true);
    } else if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            postOrder(unit, &order, gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            scriptError(L, "only supports Units and Groups");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// SetFogColour(rgba)
int SetFogColour(lua_State* L) {
    scriptTrace(L, 1);
    u32 rgba = toUnsigned(L, 1);
    if (gRenderParams) {
        gRenderParams->fogColor = *(sU8Color*)&rgba;
    }
    return 1;
}

// SetDistortionEffect(on)
int SetDistortionEffect(lua_State* L) {
    scriptTrace(L, 1);
    bool on = toBool(L, 1);
    cWorldRenderer* render = gGame.mpWorldRenderer;
    u32 flags = render->mFlags & ~0x100;
    if (on) {
        flags = render->mFlags | 0x100;
    }
    frameCopySetFlags(render, flags);
    return 1;
}

// SetUnitShadowDistance(distance)
int SetUnitShadowDistance(lua_State* L) {
    scriptTrace(L, 1);
    unitSetShadowDistance(toFloat(L, 1));
    return 1;
}

// SetCharacterAnimUpdateLOD(on)
int SetCharacterAnimUpdateLOD(lua_State* L) {
    scriptTrace(L, 1);
    characterSetAnimUpdateLod(toBool(L, 1));
    return 1;
}

// Spawn(unit or pickup): only while no army has won
int Spawn(lua_State* L) {
    scriptTrace(L, 1);
    if (gGame.mVictoryArmy == -1) {
        cObjectId id = toObjectId(L, 1);
        cReflect* object = findObject(id);
        if (object) {
            if (object->isKindOf(&cUnit::sClass)) {
                cUnit* unit = static_cast<cUnit*>(object);
                if (unit->mRemote) {
                    return 0;
                }
                if (!unit->State) {
                    cSpawnMessage message;
                    // the queue call itself, not message.dispatch()
                    msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &message, cSpawnMessage::typeId());     // the cMsgQueue base
                }
            } else if (object->isKindOf(&cPickupReflected::sClass)) {
                commandCheck(L);
                pickupReflectedSpawn(static_cast<cPickupReflected*>(object));
            } else {
                scriptError(L, "only supports units and pickups");
            }
        } else {
            invalidObjectError(L, id);
        }
    }
    return 0;
}

// The unit to the spot, the player's camera transition started with flag 4 when the player commands it (Teleport).
inline void teleportUnit(cUnit* unit, sReviveSpot& spot) {
    unit->teleport(unit, &spot.mPosition, spot.mHeading, 0);
    if (unit->mpPlayer) {
        cameraStartTransition(unit->mpPlayer->mpCamera, 4);
    }
}

// Teleport(unit, x, z, heading[, radius]): heading in degrees; with a radius, only when a free place is found within it
int Teleport(lua_State* L) {
    scriptTrace(L, 4, 5);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    bool done = false;
    if (unit) {
        sReviveSpot spot;
        spot.mPosition.x = toFloat(L, 2);
        spot.mPosition.y = 0.0f;
        spot.mPosition.z = toFloat(L, 3);
        spot.mHeading = GAME_DEG_TO_RAD * toFloat(L, 4);
        if (lua_gettop(L) == 5) {
            if (unit->findFreePlace(&spot.mPosition, toFloat(L, 5), 0, 0)) {
                spot.mHeading = GAME_DEG_TO_RAD * toFloat(L, 4);
                teleportUnit(unit, spot);
                done = true;
            }
        } else {
            teleportUnit(unit, spot);
            done = true;
        }
    }
    lua_pushboolean(L, done);
    return 1;
}

// the game time in seconds
int GetTime(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gGameTime);
    return 1;
}

// GetUnitInSeat(carrier, seat): the id of the unit in the seat, or the no-object id
int GetUnitInSeat(lua_State* L) {
    scriptTrace(L, 2);
    s32 result = gNoObject[0];
    cObjectId id = toObjectId(L, 1);
    u32 seat = toInt(L, 2);
    const cObjectId& tested = id;
    cObjectId error = id;
    if ((s32)tested.mValue != gNoObject[0]) {
        cReflect* object = findObject(id);
        if (object->isKindOf(&cUnitCarrier::sClass)) {
            cUnitCarrier* carrier = static_cast<cUnitCarrier*>(object);
            if (seat < carrier->getSeats()->getCount()) {
                cObjectHeader* unit = carrier->getSeats()->getSeat(seat)->mpUnit;
                if (unit) {
                    result = unit->mId;
                }
            }
        }
    } else {
        invalidObjectError(L, error);
    }
    lua_pushnumber(L, result);
    return 1;
}

// FreezePlayer([player])
int FreezePlayer(lua_State* L) {
    scriptTrace(L, 0, 1);
    int player = 0;
    if (lua_gettop(L) > 0) {
        player = toInt(L, 1);
    }
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        view->mFlags |= 1;
        aimSetFrozen(&view->mControls, 1);
        cHUD* hud = view->mpHUD;
        if (hud) {
            if (hud->mpMenu->mOpen) {
                hudMenuClose(hud->mpMenu, 0, 1);
            }
            cHUDUnitMarkerGroup* target = hud->getUnitSelector()->mpHandle->mpTarget;
            if (target) {
                target->hide();
            }
        }
    }
    return 0;
}

// UnfreezePlayer([player])
int UnfreezePlayer(lua_State* L) {
    scriptTrace(L, 0, 1);
    int player = 0;
    if (lua_gettop(L) > 0) {
        player = toInt(L, 1);
    }
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        view->mFlags &= ~1;
        aimSetFrozen(&view->mControls, 0);
    }
    return 0;
}

// GetRandom([range] | [low, high[, step]]): 0 to 1 without arguments, 0 for more than three
int GetRandom(lua_State* L) {
    scriptTrace(L, 0, 3);
    int args = lua_gettop(L);
    f32 result = 0.0f;
    switch (args) {
    case 0:
        result = randomFloatBelow(1.0f);
        break;
    case 1:
        result = randomFloatBelow(toFloat(L, 1));
        break;
    case 2: {
        f32 low = toFloat(L, 1);
        f32 high = toFloat(L, 2);
        result = low + randomFloatBelow(high - low);
        break;
    }
    case 3: {
        f32 low = toFloat(L, 1);
        checkNumber(L, 2);
        f32 high = lua_tonumber(L, 2);
        f32 step = toFloat(L, 3);
        low += randomFloatBelow(high - low);
        result = low - (f32)fmod(low, step);
        break;
    }
    }
    lua_pushnumber(L, result);
    return 1;
}

// does nothing in this build
int DebugOut(lua_State* L) {
    return 0;
}

// does nothing in this build
int DebugOutTTY(lua_State* L) {
    return 0;
}

// does nothing in this build
int DebugBreak(lua_State* L) {
    scriptTrace(L, 0);
    return 0;
}

// PauseMenuHandler(page): the script's page numbers to the pause menu's
int PauseMenuHandler(lua_State* L) {
    scriptTrace(L, 1);
    int index = toInt(L, 1);
    int page = 0;
    switch (index) {
    case 0:
        page = 0;
        break;
    case 1:
        page = 2;
        break;
    case 2:
        page = 1;
        break;
    case 3:
        page = 4;
        break;
    case 4:
        page = 3;
        break;
    }
    hudMenuSwitchToPage((cHUDPauseMenu*)gLevelSettings->mpFrontend->mpPauseMenu, page);
    return 0;
}

static bool startEffect(cScriptedEffectBase* effect, int flags, const sVector4* position, cWorldObject* object);

// PlayEffect(effect, flags, object, x, y, z): at an offset from the object
static bool playEffectOnObject(lua_State* L, cScriptedEffectBase* effect, int flags) {
    cObjectId id = toObjectId(L, 3);
    cReflect* object = findObject(id);
    bool started = false;
    if (object) {
        if (object->isKindOf(&cWorldObject::sClass)) {
            sVector4 offset;
            offset.x = toFloat(L, 4);
            offset.y = toFloat(L, 5);
            offset.z = toFloat(L, 6);
            started = startEffect(effect, flags, &offset, static_cast<cWorldObject*>(object));
        } else {
            scriptError(L, "can only attach scripted effects to world objects");
        }
    } else {
        invalidObjectError(L, id);
    }
    return started;
}

// PlayEffect(effect, flags, x, z): on the ground
static bool playEffectOnGround(lua_State* L, cScriptedEffectBase* effect, int flags) {
    sVector4 position;
    position.x = toFloat(L, 3);
    checkNumber(L, 4);
    position.z = lua_tonumber(L, 4);
    cGroundProbe probe;   // x and z are not passed to the probe in this build
    position.y = probe.trace(0);
    return startEffect(effect, flags, &position, 0);
}

// PlayEffect(effect, flags, x, y, z)
static bool playEffectAt(lua_State* L, cScriptedEffectBase* effect, int flags) {
    sVector4 position;
    position.x = toFloat(L, 3);
    position.y = toFloat(L, 4);
    position.z = toFloat(L, 5);
    return startEffect(effect, flags, &position, 0);
}

// a new instance of the effect from the pool
static bool startEffect(cScriptedEffectBase* effect, int flags, const sVector4* position, cWorldObject* object) {
    cScriptedEffect* instance = new (gScriptedEffectPoolList) cScriptedEffect(effect, position, flags, object);
    return instance != 0;
}

// PlayVideo(mode[, name]): mode 1 or 2, else 0
int PlayVideo(lua_State* L) {
    scriptTrace(L, 1, 3);
    int mode = toInt(L, 1);
    if (mode == 1) {
        gVideoPlayer.setMode(1);
    } else if (mode == 2) {
        gVideoPlayer.setMode(2);
    } else {
        gVideoPlayer.setMode(0);
    }
    if (lua_gettop(L) > 1 && mode != 0) {
        const char* name = lua_tostring(L, 2);
        if (name) {
            gVideoPlayer.load(name);
        }
    }
    return 0;
}

// IsVideoFinished()
int IsVideoFinished(lua_State* L) {
    lua_pushboolean(L, gVideoPlayer.mMode == 0);
    return 1;
}

// TriggerMessage(text, subject, style, seconds[, speaker[, player]]): text counts from the end of the
// game's text table
int TriggerMessage(lua_State* L) {
    cObjectId subject;
    commandCheck(L);
    scriptTrace(L, 4, 6);
    u32 text = toUnsigned(L, 1);
    u32 count = gMissionData->getTextCount();
    u32 message = count + text;
    subject = toObjectId(L, 2);
    int style = toUnsigned(L, 3);
    u32 seconds = toUnsigned(L, 4);
    toInt(L, 5);
    void* emitter = 0;
    if (lua_gettop(L) >= 5) {
        cScriptedSound* speaker = static_cast<cScriptedSound*>(findObject(toObjectId(L, 5)));
        emitter = speaker->mSound;
    }
    int player = 0;
    if (lua_gettop(L) >= 6) {
        player = toInt(L, 6);
    }
    if (hudGetByPlayerIndex(player)) {
        hudPostTriggerMessage(hudGetByPlayerIndex(player), message, 0xFFFF, subject, style, 0, (10.0f * seconds), emitter);
    }
    return 0;
}

// PhoneMessage(text, subject, style, seconds[, speaker[, player[, flag[, a]]]]): on every local HUD of a
// network game unless a player is given
int PhoneMessage(lua_State* L) {
    cObjectId subject;
    u32 message;
    u32 style;
    void* emitter;
    int a;
    scriptTrace(L, 4, 8);
    u32 text = toUnsigned(L, 1);
    u32 count = gMissionData->getTextCount();
    message = count + text;
    subject = toObjectId(L, 2);
    checkNumber(L, 3);
    style = lua_tonumber(L, 3);
    u32 seconds = toUnsigned(L, 4);
    emitter = 0;
    u32 player = 0;
    bool anyPlayer = true;
    bool flag = false;
    a = 0;
    if (lua_gettop(L) >= 5) {
        emitter = static_cast<cScriptedSound*>(findObject(toObjectId(L, 5)))->mSound;
    }
    if (lua_gettop(L) >= 6) {
        player = toInt(L, 6);
        anyPlayer = false;
    }
    if (lua_gettop(L) >= 7) {
        flag = toBool(L, 7);
    }
    if (lua_gettop(L) >= 8) {
        a = toInt(L, 8);
    }
    if (gGame.mIsNetworkGame) {
        if (anyPlayer || player == gGame.mpSession->getLocalPlayer()) {
            hudPostPhoneMessage(hudGetByPlayerIndex(0), message, 0xFFFF, subject, style, 0, (10.0f * seconds), emitter, flag, a);
        }
    } else if (hudGetByPlayerIndex(player)) {
        hudPostPhoneMessage(hudGetByPlayerIndex(player), message, 0xFFFF, subject, style, 0, (10.0f * seconds), emitter, flag, a);
    }
    return 0;
}

// PhoneMessageWithObjective(...): PhoneMessage with eight arguments
int PhoneMessageWithObjective(lua_State* L) {
    scriptTrace(L, 8);
    return PhoneMessage(L);
}

// OutOfBoundsMessageInfo(text, style, seconds, speaker[, text2]): what showOutOfBoundsMessage shows
int OutOfBoundsMessageInfo(lua_State* L) {
    scriptTrace(L, 4, 5);
    sOutOfBoundsText = toUnsigned(L, 1);
    sOutOfBoundsStyle = toUnsigned(L, 2);
    sOutOfBoundsSeconds = toUnsigned(L, 3);
    sOutOfBoundsSpeaker.mValue = toInt(L, 4);
    if (lua_gettop(L) >= 5) {
        sOutOfBoundsText2 = toInt(L, 5);
    }
    return 0;
}

// the out-of-bounds warning on a player's HUD
void showOutOfBoundsMessage(int player) {
    if (hudGetByPlayerIndex(player)) {
        void* emitter = 0;
        if ((s32)sOutOfBoundsSpeaker.mValue != gNoObject[0]) {
            cScriptedSound* speaker = static_cast<cScriptedSound*>(findObject(sOutOfBoundsSpeaker));
            if (speaker) {
                emitter = speaker->mSound;
            }
        }
        cObjectId subject;
        subject.mValue = gNoObject[0];
        hudPostPhoneMessage(hudGetByPlayerIndex(player), sOutOfBoundsText, sOutOfBoundsText2, subject, sOutOfBoundsStyle, 0, 10.0f * sOutOfBoundsSeconds,
                    emitter, 0, 0);
    }
}

// PauseMessage(text, subject, style, seconds, a[, player])
int PauseMessage(lua_State* L) {
    cObjectId subject;
    scriptTrace(L, 6, 7);
    u32 text = toUnsigned(L, 1);
    u32 count = gMissionData->getTextCount();
    u32 message = count + text;
    subject = toObjectId(L, 2);
    int style = toUnsigned(L, 3);
    u32 seconds = toUnsigned(L, 4);
    u32 a = toInt(L, 5);
    int player = 0;
    if (lua_gettop(L) >= 6) {
        player = toInt(L, 6);
    }
    if (hudGetByPlayerIndex(player)) {
        hudPostPauseMessage(hudGetByPlayerIndex(player), message, 0xFFFF, subject, style, 0, (10.0f * seconds), a);
    }
    return 0;
}

// ClearMessageQueue([player]): in a network game only the local player's
int ClearMessageQueue(lua_State* L) {
    scriptTrace(L, 0, 1);
    u32 player = 0;
    if (lua_gettop(L) >= 1) {
        player = toInt(L, 1);
    }
    if (gGame.mIsNetworkGame) {
        if (player == gGame.mpSession->getLocalPlayer()) {
            hudClearMessageQueue(hudGetByPlayerIndex(0));
        }
    } else if (hudGetByPlayerIndex(player)) {
        hudClearMessageQueue(hudGetByPlayerIndex(player));
    }
    return 0;
}

// SetMissionRatings(a, b, c, d)
int SetMissionRatings(lua_State* L) {
    scriptTrace(L, 4);
    int a = toInt(L, 1);
    int b = toInt(L, 2);
    int c = toInt(L, 3);
    int d = toInt(L, 4);
    gSaveData.mCursor.mByte0 = a;
    gSaveData.mCursor.mByte1 = b;
    gSaveData.mCursor.mByte2 = c;
    gSaveData.mCursor.mByte3 = d;
    gMissionData->summarize();
    return 0;
}

// SetMissionMinMaxTime(min, max)
int SetMissionMinMaxTime(lua_State* L) {
    scriptTrace(L, 2);
    u32 min = toUnsigned(L, 1);
    u32 max = toUnsigned(L, 2);
    gSaveData.mMissionResults.mSpeedData[0] = min;
    gSaveData.mMissionResults.mSpeedData[1] = max;
    return 0;
}

// SetMissionTime(seconds): the best time is kept
int SetMissionTime(lua_State* L) {
    scriptTrace(L, 1);
    u32 time = toUnsigned(L, 1);
    gSaveData.mTimeStep = time;
    if (gSaveData.mCursor.mTime == 0.0f || time < gSaveData.mCursor.mTime) {
        gSaveData.mCursor.mTime = time;
    }
    return 0;
}

// SetMissionPowerObjectives(a, b)
int SetMissionPowerObjectives(lua_State* L) {
    scriptTrace(L, 2);
    int a = toInt(L, 1);
    int b = toInt(L, 2);
    gSaveData.mMissionResults.mPowerFlags[0] = a;
    gSaveData.mMissionResults.mPowerFlags[1] = b;
    return 0;
}

// SetMissionTechObjectives(a, b)
int SetMissionTechObjectives(lua_State* L) {
    scriptTrace(L, 2);
    int a = toInt(L, 1);
    int b = toInt(L, 2);
    gSaveData.mMissionResults.mTechniqueFlags[0] = a;
    gSaveData.mMissionResults.mTechniqueFlags[1] = b;
    return 0;
}

// SetObjectivesResult(a, b, c)
int SetObjectivesResult(lua_State* L) {
    scriptTrace(L, 3);
    bool results[3];
    for (int i = 0; i < 3; i++) {
        results[i] = toBool(L, i + 1);
    }
    memcpy(gSaveData.mMissionResults.mObjectivesResult, results, 3);
    gMissionData->summarize();
    return 0;
}

// GetObjectivesResult(): three booleans
int GetObjectivesResult(lua_State* L) {
    scriptTrace(L, 0);
    const bool* results = gSaveData.mMissionResults.mObjectivesResult;
    for (int i = 0; i < 3; i++) {
        lua_pushboolean(L, results[i]);
    }
    return 3;
}

// SetArmyAllegianceForScoring(army, allegiance)
int SetArmyAllegianceForScoring(lua_State* L) {
    scriptTrace(L, 2);
    u8 army = toInt(L, 1);
    u8 allegiance = toInt(L, 2);
    gMissionData->setEnabled(army, allegiance);
    return 0;
}

// GetMissionEnded()
int GetMissionEnded(lua_State* L) {
    lua_pushboolean(L, gMissionComplete);
    return 1;
}

// GetMissionWon()
int GetMissionWon(lua_State* L) {
    if (gMissionComplete) {
        if (gGame.mIsNetworkGame) {
            if (gSaveData.mStatus & 0x8000) {
                lua_pushboolean(L, true);
            } else {
                lua_pushboolean(L, false);
            }
        } else if (gSaveData.mStatus & 0x800) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

// GetMissionLost()
int GetMissionLost(lua_State* L) {
    if (gMissionComplete) {
        if (gGame.mIsNetworkGame) {
            if (gSaveData.mStatus & 0x4000) {
                lua_pushboolean(L, true);
            } else {
                lua_pushboolean(L, false);
            }
        } else if (gSaveData.mStatus & 0x400) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

// SetNetworkMissionComplete(army, won[, extra])
int SetNetworkMissionComplete(lua_State* L) {
    scriptTrace(L, 2, 3);
    int army = toInt(L, 1);
    bool won = toBool(L, 2);
    if (gGame.isLocalPlayerFirst()) {
        int extra = 0xFFFF;
        if (lua_gettop(L) == 3) {
            extra = toInt(L, 3);
        }
        gGame.mpSession->mpMessages->sendMissionComplete(army - 1, won, extra);
        if (gLevelSettings->mLevelType == 3) {
            gGame.mpSession->mpMessages->sendSkirmishScore(1);
            gMissionData->mbScoreLocked = 1;
        }
    }
    return 0;
}

// NetworkGameOver()
int NetworkGameOver(lua_State* L) {
    if (gGame.isLocalPlayerFirst()) {
        gMissionComplete = true;
        gGame.mpSession->mpLobby->handleGameOver();
    }
    return 0;
}

// SetSkirmishScoreLocked(locked): a boolean or a number
int SetSkirmishScoreLocked(lua_State* L) {
    scriptTrace(L, 1);
    bool locked = toFlag(L, 1);
    if (gGame.isLocalPlayerFirst()) {
        gGame.mpSession->mpMessages->sendSkirmishScore(locked);
        gMissionData->mbScoreLocked = locked;
    }
    return 0;
}

// IsNetworkHost(): true outside a network game
int IsNetworkHost(lua_State* L) {
    if (!gGame.mIsNetworkGame || gGame.isLocalPlayerFirst()) {
        lua_pushboolean(L, true);
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

// IsNetworkPlayer(player): whether the player is this machine's; true outside a network game
int IsNetworkPlayer(lua_State* L) {
    scriptTrace(L, 1);
    u32 player = toInt(L, 1);
    if (!gGame.mIsNetworkGame || player == gGame.mpSession->getLocalPlayer()) {
        lua_pushboolean(L, true);
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

int SetWANMode(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.mbWANMode = lua_toboolean(L, 1) != 0;
    return 0;
}

int GetWANMode(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gSaveData.mbWANMode);
    return 1;
}

int GetLevelGameType(lua_State* L) {
    scriptTrace(L, 1);
    int level = toInt(L, 1);
    lua_pushnumber(L, circularListGetAt(levelsGetMissions(gGame.mpLevelLoader), level, 0)->mKind);
    return 1;
}

int GetNumOfGameType(lua_State* L) {
    scriptTrace(L, 1);
    int type = toInt(L, 1);
    int count = gGame.mpLevelLoader->mGameTypes[type].mCount;
    lua_pushnumber(L, count);
    return 1;
}

int GetTotalNumberLevels(lua_State* L) {
    int count = circularListCount(&gGame.mpLevelLoader->mMissions, 0);
    lua_pushnumber(L, count);
    return 1;
}

int BlockHomebutton(lua_State* L) {
    blockHomeButton();
    return 0;
}

int UnblockHomebutton(lua_State* L) {
    unblockHomeButton();
    return 0;
}

int GetTotalFrames(lua_State* L) {
    lua_pushnumber(L, gMoviePlayer->mTotalFrames);
    return 1;
}

int GetFrameNum(lua_State* L) {
    lua_pushnumber(L, gMoviePlayer->mFrame);
    return 1;
}

// SaveCheckpoint(number)
int SaveCheckpoint(lua_State* L) {
    scriptTrace(L, 1);
    int checkpoint = toInt(L, 1);
    if (checkpointSave(checkpoint)) {
        gSaveData.mCheckpointNum = checkpoint;
    }
    return 0;
}

// RestoreCheckpoint(number)
int RestoreCheckpoint(lua_State* L) {
    scriptTrace(L, 1);
    checkpointRestore(toInt(L, 1));
    return 0;
}

// GetCheckpointNum()
int GetCheckpointNum(lua_State* L) {
    lua_pushnumber(L, gSaveData.mCheckpointNum);
    return 1;
}

// StopMusic()
int StopMusic(lua_State* L) {
    streamPlayerStopStereoB(gStreamPlayer);
    return 0;
}

// CheckMusicFinished()
int CheckMusicFinished(lua_State* L) {
    lua_pushboolean(L, streamPlayerIsStereoBFinished(gStreamPlayer));
    return 1;
}

// StopVO()
int StopVO(lua_State* L) {
    streamPlayerStopMono(gStreamPlayer);
    return 0;
}

// CheckVOFinished()
int CheckVOFinished(lua_State* L) {
    lua_pushboolean(L, streamPlayerIsMonoFinished(gStreamPlayer));
    return 1;
}

// WaitFor(seconds): the script sleeps for game time
int WaitFor(lua_State* L) {
    scriptTrace(L, 1);
    f32 seconds = toFloat(L, 1);
    gCurrentThread->sleepUntil(seconds + gGameTime, false);
    return gCurrentThread->yield();
}

// WaitForNoPause(seconds): the script sleeps for unpaused time
int WaitForNoPause(lua_State* L) {
    scriptTrace(L, 1);
    f32 seconds = toFloat(L, 1);
    gCurrentThread->sleepUntil(seconds + gNoPauseTime, true);
    return gCurrentThread->yield();
}

// IsOnFire(object)
int IsOnFire(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        sProbeMaterial* material = object->getMaterial();
        bool onFire = false;
        if (material && material->isOnFire()) {
            onFire = true;
        }
        lua_pushboolean(L, onFire);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// CombineFlags(...): the bitwise or of its arguments
int CombineFlags(lua_State* L) {
    int args = lua_gettop(L);
    u32 flags = 0;
    for (int i = 1; i <= args; i++) {
        flags |= toUnsigned(L, i);
    }
    lua_pushnumber(L, flags);
    return 1;
}

// ShakeCamera(): does nothing in this build
int ShakeCamera(lua_State* L) {
    return 0;
}

// AddRadarEdgeObject(object[, rgb[, player]]): the colour is opaque
int AddRadarEdgeObject(lua_State* L) {
    scriptTrace(L, 1, 3);
    commandCheck(L);
    int args = lua_gettop(L);
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    if (args >= 2) {
        *(u32*)&colour = toUnsigned(L, 2);
    }
    colour.a = 0xFF;
    int player = 0;
    if (args >= 3) {
        player = toInt(L, 3);
    }
    if (hudGetByPlayerIndex(player)) {
        hudAddRadarEdgeObject(hudGetByPlayerIndex(player), toObjectId(L, 1), colour, 0);
    }
    return 0;
}

// RemoveRadarEdgeObject(object[, player])
int RemoveRadarEdgeObject(lua_State* L) {
    scriptTrace(L, 1, 2);
    commandCheck(L);
    int player = 0;
    if (lua_gettop(L) >= 2) {
        player = toInt(L, 2);
    }
    if (hudGetByPlayerIndex(player)) {
        hudRemoveRadarEdgeObject(hudGetByPlayerIndex(player), toObjectId(L, 1));
    }
    return 0;
}

// GetObjectZPosition(object): whole units
int GetObjectZPosition(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        lua_pushnumber(L, (int)object->getBody()->mTransform[3][2]);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetObjectXPosition(object): whole units
int GetObjectXPosition(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        lua_pushnumber(L, (int)object->getBody()->mTransform[3][0]);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// CopyCameraPos(to, from): the whole transform
int CopyCameraPos(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* to = static_cast<cWorldObject*>(findObject(id));
    id = toObjectId(L, 2);
    cWorldObject* from = static_cast<cWorldObject*>(findObject(id));
    f32 (*src)[4] = from->getBody()->mTransform;
    f32 (*dst)[4] = to->getBody()->mTransform;
    psCopyMtx44(dst, src);
    return 0;
}

// IsInRectangle(object, x1, z1, x2, z2)
int IsInRectangle(lua_State* L) {
    scriptTrace(L, 5);
    bool inside = false;
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        sProbeBody* body = object->getBody();
        if (body) {
            f32 x1 = toFloat(L, 2);
            f32 z1 = toFloat(L, 3);
            f32 x2 = toFloat(L, 4);
            f32 z2 = toFloat(L, 5);
            inside = body->mTransform[3][0] >= x1 && body->mTransform[3][0] <= x2 &&
                     body->mTransform[3][2] >= z1 && body->mTransform[3][2] <= z2;
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, inside);
    return 1;
}

// GetActionState(unit)
int GetActionState(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        lua_pushnumber(L, unit->getActionState());
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetPrimaryActionTarget(unit)
int GetPrimaryActionTarget(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        cObjectId target;
        actionStackGetBottomActionTarget(&target, unitGetActions(unit));
        lua_pushnumber(L, (s32)target.mValue);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// IsAttacking(unit)
int IsAttacking(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushboolean(L, false);
            return 1;
        }
        lua_pushboolean(L, actionStackIsAttacking(unitGetActions(unit)));
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetAttackTarget(unit)
int GetAttackTarget(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        int index = 0;
        cObjectId target;
        actionStackGetAttackTarget(&target, unitGetActions(unit), &index);
        lua_pushnumber(L, (s32)target.mValue);
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetPrimaryActionState(unit)
int GetPrimaryActionState(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        lua_pushnumber(L, unit->getPrimaryActionState());
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetActivity()
int GetActivity(lua_State* L) {
    lua_pushnumber(L, gActivity);
    return 1;
}

// GetContainerOf(unit): the id of what carries the unit, or the no-object id
int GetContainerOf(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        s32 container = unit->mContainerId;
        if (container != gNoObject[0]) {
            lua_pushnumber(L, container);
        } else {
            lua_pushnumber(L, gNoObject[0]);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetMovementState(unit)
int GetMovementState(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushnumber(L, 0.0);
            return 1;
        }
        lua_pushnumber(L, unit->getMovementState(0));
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetHealthPercent(object): a capture point's, or the object's health component's
int GetHealthPercent(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        if (object->isKindOf(&cCapturePoint::sClass)) {
            lua_pushnumber(L, capturePointGetFlagHeightPercent(static_cast<cCapturePoint*>(object)));
        } else {
            sProbeMaterial* health = object->getMaterial();
            if (health) {
                lua_pushnumber(L, health->getHealthPercent());
            } else {
                scriptError(L, "object doesn't have health");
            }
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// StopCapturePointSounds(point)
int StopCapturePointSounds(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cCapturePoint::sClass)) {
            capturePointReleaseVoices(static_cast<cCapturePoint*>(object));
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetCapturePointHeight(point, side, percent): side 0 to 6, percent to 100
int SetCapturePointHeight(lua_State* L) {
    scriptTrace(L, 3);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cCapturePoint::sClass)) {
        int side = toInt(L, 2);
        if (side >= 0 && side < 7) {
            u32 percent = toInt(L, 3);
            capturePointSetFlagHeight(static_cast<cCapturePoint*>(object), side, Max(Min(percent, 100u), 0u), 1);
        }
    }
    return 0;
}

// GetFriendlyArmy()
int GetFriendlyArmy(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gSaveData.mMissionResults.mOwnSide);
    return 1;
}

// GetEnemyArmy()
int GetEnemyArmy(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gSaveData.mMissionResults.mOpponentSide);
    return 1;
}

// ResetHealthAndScoreTotals([all]): a boolean or a number; true without an argument
int ResetHealthAndScoreTotals(lua_State* L) {
    scriptTrace(L, 0, 1);
    int count = lua_gettop(L);
    bool all = true;
    if (count > 0) {
        all = toFlag(L, 1);
    }
    gMissionData->revert(all);
    return 0;
}

// StoreHealthAndScoreTotals()
int StoreHealthAndScoreTotals(lua_State* L) {
    scriptTrace(L, 0);
    gMissionData->snapshot();
    return 0;
}

// AddStoredHealthAndScoreTotals()
int AddStoredHealthAndScoreTotals(lua_State* L) {
    scriptTrace(L, 0);
    gMissionData->accumulate();
    return 0;
}

// Measure(value, low, high): where value lies between low and high, in [0, 1]
int Measure(lua_State* L) {
    scriptTrace(L, 3);
    f32 value = toFloat(L, 1);
    f32 low = toFloat(L, 2);
    f32 high = toFloat(L, 3);
    f32 fraction = (value - low) / (high - low);
    lua_pushnumber(L, clampByOd(fraction, 0.0f, 1.0f));
    return 1;
}

// SetHealthPercent(object, percent)
int SetHealthPercent(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    u32 percent = toUnsigned(L, 2);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        sProbeMaterial* health = object->getMaterial();
        if (health) {
            health->setHealthPercent(percent);
            if (object->isKindOf(&cUnit::sClass)) {
                static_cast<cUnit*>(object)->mpLastAttacker = 0;
            }
        } else {
            scriptError(L, "object doesn't have health");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetIgnoreScript(player, ignore)
int SetIgnoreScript(lua_State* L) {
    scriptTrace(L, 2);
    u32 player = toInt(L, 1);
    checkPlayerAuthority(L, player);
    bool ignore = toBool(L, 2);
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        view->mIgnoreScript = ignore;
    }
    return 0;
}

// EnterVehicle(unit, vehicle[, option]): a capture point is captured, anything else is boarded
int EnterVehicle(lua_State* L) {
    scriptTrace(L, 2, 3);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        return 0;
    }
    cObjectId vehicleId = toObjectId(L, 2);
    cReflect* vehicle = findObject(vehicleId);
    if (!unit) {
        invalidObjectError(L, id);
    }
    if (!vehicle) {
        invalidObjectError(L, vehicleId);
    }
    if (vehicle->isKindOf(&cCapturePoint::sClass)) {
        cEnterCapturePointOrderMessage order(orderTarget(vehicle));
        order.mFlag11 = isOptionSet(L, 3);
        order.mFlag12 = 1;
        postOrder(unit, &order, gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId);
    } else {
        cEnterVehicleOrderMessage order(orderTarget(vehicle));
        order.mFlag11 = isOptionSet(L, 3);
        order.mFlag12 = 1;
        postOrder(unit, &order, gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId);
    }
    return 0;
}

// PutUnitInVehicle(unit, vehicle, seat): a vehicle goes in a vehicle seat, a character in another seat
int PutUnitInVehicle(lua_State* L) {
    cUnit* unit;
    cUnitCarrier* vehicle;
    int index;
    scriptTrace(L, 3);
    lua_gettop(L);
    cObjectId unitId = toObjectId(L, 1);
    unit = static_cast<cUnit*>(findObject(unitId));
    cObjectId vehicleId = toObjectId(L, 2);
    vehicle = static_cast<cUnitCarrier*>(findObject(vehicleId));
    if (unit->mRemote) {
        return 0;
    }
    if (vehicle->mRemote) {
        return 0;
    }
    checkNumber(L, 3);
    index = lua_tonumber(L, 3);
    if (unit->mSeatIndex == -1) {
        sSeat* seat = vehicle->getSeat((u8)index);
        if (seat && seatIsActive(seat) && !seatIsAutomatic(seat) && !seatIsPhantom(seat) && !seat->mpUnit) {
            if ((unit->isKindOf(&cSurfaceVehicle::sClass) && seatIsForVehicle(seat)) ||
                (unit->isKindOf(&cCharacter::sClass) && !seatIsForVehicle(seat))) {
                vehicle->putInSeat(index, unit, vehicle->getSeatData());
            }
        }
    }
    return 0;
}

// makes the unit leave the vehicle carrying it, facing its own way; a capture point
// with no passengers left changes hands
static bool exitVehicle(cUnit* unit, cUnitCarrier* vehicle) {
    if (!unit || !vehicle) {
        return false;
    }
    if (vehicle == findObject(unit->mContainerId)) {
        sVector4 facing = unit->mForward;
        facing.y = 0.0f;
        normalizeRowKeepNewton(&facing.x);
        cExitCarrierMessage order(&facing.x, 1.0f, false, 15.0f, 1);
        order.mFlag12 = 1;
        postMessage(unit, &order);
        if (vehicle->isKindOf(&cCapturePoint::sClass) == true && vehicle->mpPlayer && !vehicle->getPassengerCount()) {
            unitTransferPlayer(vehicle, unit, 1, 5, 1);
        }
        return true;
    }
    return false;
}

// makes the unit leave whatever carries it
static bool exitContainer(cUnit* unit) {
    cReflect* container = findObject(unit->mContainerId);
    if (container) {
        return exitVehicle(unit, static_cast<cUnitCarrier*>(container));
    }
    return false;
}

// the number of occupied, unlocked seats (from seat 1, or 0 on a capture point); the unit is sent an
// unload order first
static bool hasPassengers(cUnit* unit) {
    int count = 0;
    {
        cUnloadPassengersOrderMessage order(orderTarget(unit));
        u32 seat;
        if (unit->isKindOf(&cCapturePoint::sClass)) {
            order.mbAll = 1;
            seat = 0;
        } else {
            order.mbAll = 0;
            seat = 1;
        }
        for (; seat < 10; seat++) {
            sSeat* place = unit->getSeats()->getSeat(seat);
            if (place && place->mpUnit && !seatIsLocked(place)) {
                count++;
            }
        }
        postOrder(unit, &order, gUnloadPassengersOrderMessageTypeIdGuard, gUnloadPassengersOrderMessageTypeId);
    }
    return count != 0;
}

// EnableControllerItem(item, enable[, player])
int EnableControllerItem(lua_State* L) {
    scriptTrace(L, 2, 3);
    u32 item = toUnsigned(L, 1);
    u32 enable = toUnsigned(L, 2);
    int player = 0;
    if (lua_gettop(L) > 2) {
        player = toInt(L, 3);
    }
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        if (enable) {
            view->mItemDisabled[item] = false;
        } else {
            view->mItemDisabled[item] = true;
        }
    }
    return 0;
}

// RegisterReflectionId(name)
int RegisterReflectionId(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushnumber(L, strtod(lua_tostring(L, 1), 0));
    return 1;
}

// SetRadarFlashBlip(object, on)
int SetRadarFlashBlip(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        if (toUnsigned(L, 2)) {
            object->mFlags |= 0x40;
        } else {
            object->mFlags &= ~0x40;
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetUnitAI style 0: message to the group, or else to the unit
static void setUnitAI0(u32 value, sUnitGroup* group, cUnit* unit) {
    cAIAttackStyleMessage message(value);
    if (group) {
        postMessage(group->mpGroup, &message);
    } else if (unit) {
        postMessage(unit, &message);
    }
}

// SetUnitAI style 1: message
static void setUnitAI1(u32 value, sUnitGroup* group, cUnit* unit) {
    cAIMoveStyleMessage message(value);
    if (group) {
        postMessage(group->mpGroup, &message);
    } else if (unit) {
        postMessage(unit, &message);
    }
}

// SetUnitAI style 2: message (a flag)
static void setUnitAI2(u32 value, sUnitGroup* group, cUnit* unit) {
    cAIDodgeMessage message(value);
    if (group) {
        postMessage(group->mpGroup, &message);
    } else if (unit) {
        postMessage(unit, &message);
    }
}

// NumItemsInWorld(kinds): counts the listed objects of the kinds in the mask
int NumItemsInWorld(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1);
    cItemCountVisitor visitor(toUnsigned(L, 1));
    visitListedObjects(&visitor);
    lua_pushnumber(L, visitor.mCount);
    return 1;
}

// ListScoringUnits(): does nothing in this build
int ListScoringUnits(lua_State* L) {
    return 0;
}

// NumPassengersInUnit(unit)
int NumPassengersInUnit(lua_State* L) {
    u8 count = 0;
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        count = static_cast<cUnit*>(object)->getSeats()->getPassengerCount();
    } else {
        invalidObjectError(L, id);
    }
    lua_pushnumber(L, count);
    return 1;
}

// IsPassengerInUnit(unit[, carrier]): whether the unit is carried (by the carrier)
int IsPassengerInUnit(lua_State* L) {
    scriptTrace(L, 1, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (lua_gettop(L) == 1) {
            lua_pushboolean(L, unit->mContainerId != gNoObject[0]);
        } else {
            lua_pushboolean(L, toInt(L, 2) == unit->mContainerId);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// An object id compared and read through const references / a const pointer.
inline bool idsDiffer(const s32& a, const s32& b) {
    return a != b;
}

inline s32 idValue(const s32* id) {
    return *id;
}

// GetTargetedObject()
int GetTargetedObject(lua_State* L) {
    commandCheck(L);
    s32 id = gTargetedObjectId;
    if (idsDiffer(gTargetedObjectId, gNoObject[0])) {
        lua_pushnumber(L, id);
    } else {
        lua_pushnumber(L, idValue(gNoObject));
    }
    return 1;
}

// TestFlags with constant.TYPE: whether the unit and its army together have every flag
static int testTypeFlags(lua_State* L) {
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        u32 flags = toUnsigned(L, 2);
        int army = unit->mOwnerArmy;
        u32 typeFlags = unit->getTypeFlags();
        u32 mask = armyGetMask(army);
        mask |= typeFlags;
        if ((flags & mask) == flags) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// TestFlags with constant.GTYPE: whether the unit's group type is one of the flags
static int testGroupTypeFlags(lua_State* L) {
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        if (hasGroupType(static_cast<cUnit*>(object), toUnsigned(L, 2))) {
            lua_pushboolean(L, true);
        } else {
            lua_pushboolean(L, false);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// SetAutoTransferable(unit, on[, b]) (also SetActive): a unit, or an ambient area sound
int SetAutoTransferable(lua_State* L) {
    scriptTrace(L, 2, 3);
    cObjectId id = toObjectId(L, 1);
    u32 on = toUnsigned(L, 2);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            return 0;
        }
        if (unit->State && objectIsLive(unit)) {
            u32 b = 0;
            if (lua_gettop(L) == 3) {
                b = toUnsigned(L, 3);
            }
            unitSetActive(unit, on != 0, b != 0, 1);
        }
    } else if (object && object->isKindOf(&cAmbientAreaPointSound::sClass)) {
        ambientSoundSetActive(static_cast<cAmbientAreaPointSound*>(object), on != 0);
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// NumMessagesInQueue([player])
int NumMessagesInQueue(lua_State* L) {
    scriptTrace(L, 0, 1);
    commandCheck(L);
    int player = 0;
    if (lua_gettop(L) >= 1) {
        player = toInt(L, 1);
    }
    if (hudGetByPlayerIndex(player)) {
        lua_pushnumber(L, hudGetMessageBoxEntryCount(hudGetByPlayerIndex(player)));
    } else {
        lua_pushnumber(L, 0.0);
    }
    return 1;
}

// AllPlayerUnitsDead(player): the other machine's player from the session, in a network game
int AllPlayerUnitsDead(lua_State* L) {
    scriptTrace(L, 1);
    u32 player = toInt(L, 1);
    int dead = 0;
    if (gGame.mIsNetworkGame && gGame.isLocalPlayerFirst() && player != gGame.mpSession->getLocalPlayer()) {
        dead = gGame.mpSession->mpPlayerUnits->mSlots[player].mFlag;
    } else {
        checkPlayerAuthority(L, player);
        sScriptPlayerController* local = gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player];
        if (local) {
            dead = local->mAllUnitsDead;
        }
    }
    lua_pushboolean(L, dead);
    return 1;
}

// GetPlayerTransferred(army[, player]): army 0 is any; player 1 or 2
int GetPlayerTransferred(lua_State* L) {
    scriptTrace(L, 1, 2);
    commandCheck(L);
    int player = 1;
    checkNumber(L, 1);
    int army = (int)lua_tonumber(L, 1);
    if (lua_gettop(L) >= 2) {
        player = toInt(L, 2);
    }
    if (army < 0 || army >= 8 || player < 1 || player > 2) {
        lua_pushboolean(L, false);
        return 1;
    }
    int transferred;
    int unused;
    if (playerGetTransferred(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player - 1], &transferred, &unused) &&
        transferred) {
        if (army == 0 || army == transferred) {
            lua_pushboolean(L, true);
        }
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

// ClearPlayerTransferred([player]): player 1 or 2
int ClearPlayerTransferred(lua_State* L) {
    scriptTrace(L, 0, 1);
    commandCheck(L);
    int player = 1;
    if (lua_gettop(L) >= 1) {
        player = toInt(L, 1);
    }
    u32 index = player - 1;
    if (index <= 1) {
        gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : index]->mTransferredArmy = -1;
    }
    return 0;
}

// SetDamageZoneDamage(zone, damage): the zone switches on or off when the damage crosses 0
int SetDamageZoneDamage(lua_State* L) {
    scriptTrace(L, 2);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cDamageZone::sClass)) {
        cDamageZone* zone = static_cast<cDamageZone*>(object);
        f32 damage = toFloat(L, 2);
        f32 was = zone->mDamagePerSecond;
        zone->mDamagePerSecond = damage;
        bool wasOn = was > 0.0f;
        bool on = damage > 0.0f;
        if (wasOn != on) {
            zoneSetTileFlag(&gGame.mpPathWorld->mZones, zone, on);
        }
    }
    return 0;
}

// SetNogoZone(zone, on): a boolean, or 1
int SetNogoZone(lua_State* L) {
    scriptTrace(L, 2);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cMapZone::sClass)) {
        bool on = lua_type(L, 2) == LUA_TBOOLEAN ? lua_toboolean(L, 2) : toInt(L, 2) == 1;
        zoneSetTileFlag(&gGame.mpPathWorld->mZones, static_cast<cMapZone*>(object), on);
    }
    return 0;
}

// sends a player's net variable assignment (the name and value at nameIdx / valueIdx) over the network
static void sendNetVariable(lua_State* L, int player, int nameIdx, int valueIdx) {
    if (lua_type(L, valueIdx) == LUA_TBOOLEAN) {
        bool value = lua_toboolean(L, valueIdx) != 0;
        sendNetVariableBool(player, lua_tostring(L, nameIdx), value);
    } else {
        lua_Number value = lua_tonumber(L, valueIdx);
        sendNetVariableNumber(player, lua_tostring(L, nameIdx), value);
    }
}

// sets a player's net variable to a boolean
bool setNetVariable(lua_State* L, int player, const char* name, bool value) {
    lua_pushboolean(L, value);
    return storeNetVariable(L, player, name);
}

// sets a player's net variable to a number
bool setNetVariable(lua_State* L, int player, const char* name, lua_Number value) {
    lua_pushnumber(L, value);
    return storeNetVariable(L, player, name);
}

// pops the value on the stack top into the player's table of the net variables (global "netvariable");
// false when either table is missing
static bool storeNetVariable(lua_State* L, int player, const char* name) {
    lua_pushstring(L, sNetVariable);
    lua_gettable(L, LUA_GLOBALSINDEX);
    if (lua_type(L, -1) != LUA_TTABLE) {
        lua_settop(L, -3);
        return false;
    }
    pushPlayerName(L, player);
    lua_gettable(L, -2);
    if (lua_type(L, -1) != LUA_TTABLE) {
        lua_settop(L, -4);
        return false;
    }
    int initialising = sInitialising;
    sInitialising = 0;
    lua_pushstring(L, name);
    lua_pushvalue(L, -4);
    lua_settable(L, -3);
    sInitialising = initialising;
    lua_settop(L, -4);
    return true;
}

int UnitGroupGarbageCollectionHandler(lua_State* L) {
    lua_touserdata(L, 1);
    return 0;
}

static sUnitGroup* toGroup(lua_State* L, int idx) {
    return (sUnitGroup*)lua_touserdata(L, idx);
}

// the group at idx: a group userdata, or the id of a reflected unit group.
static sUnitGroup* getGroup(lua_State* L, int idx) {
    sUnitGroup* group = toGroup(L, idx);
    checkNumber(L, idx);
    cObjectId id;
    id.mValue = (int)lua_tonumber(L, idx);
    cReflect* object = findObject(id);
    if (!group && object && object->isKindOf(&cReflectedUnitGroup::sClass)) {
        group = &static_cast<cReflectedUnitGroup*>(object)->mGroup;
    }
    return group;
}

// a new, empty group userdata on the stack.
static sUnitGroup* newGroup(lua_State* L) {
    sUnitGroup* group = (sUnitGroup*)lua_newuserdata(L, sizeof(sUnitGroup));
    group->mpGroup = 0;
    lua_pushlightuserdata(L, (void*)sUnitGroupMt);
    lua_rawget(L, LUA_GLOBALSINDEX);
    lua_setmetatable(L, -1);                                // sets the metatable's own metatable: the group gets none
    sUnitGroup empty = unitGroupCreate(&gUnitGroupManager, 0);
    *group = empty;
    return group;
}

// The C function call hook: aborts the running script when its thread was
// asked to restart.
static int callHook(lua_State* L) {
    if (gCurrentThread && gCurrentThread->mThread.mL == L && gCurrentThread->mbRestart) {
        lua_pushnumber(L, 0.0);
        lua_error(L);
    }
    return 0;
}

#include "game/scriptBindingsImpl2.h"

int BuildType(lua_State* L) {
    scriptTrace(L, 0);
    int type = 2;
    lua_pushnumber(L, type);
    return 1;
}

int sin(lua_State* L) {
    lua_pushnumber(L, sinf(GAME_DEG_TO_RAD * luaL_checknumber(L, 1)));
    return 1;
}

int cos(lua_State* L) {
    lua_pushnumber(L, cosf(GAME_DEG_TO_RAD * luaL_checknumber(L, 1)));
    return 1;
}

int tan(lua_State* L) {
    lua_pushnumber(L, tanf(GAME_DEG_TO_RAD * luaL_checknumber(L, 1)));
    return 1;
}

int mod(lua_State* L) {
    lua_pushnumber(L, fmod(luaL_checknumber(L, 1), luaL_checknumber(L, 2)));
    return 1;
}

int sqrt(lua_State* L) {
    lua_pushnumber(L, sqrt(luaL_checknumber(L, 1)));
    return 1;
}

int abs(lua_State* L) {
    lua_pushnumber(L, fabs(luaL_checknumber(L, 1)));
    return 1;
}

int ceil(lua_State* L) {
    lua_pushnumber(L, ceil(luaL_checknumber(L, 1)));
    return 1;
}

int floor(lua_State* L) {
    lua_pushnumber(L, floor(luaL_checknumber(L, 1)));
    return 1;
}

int rint(lua_State* L) {
    lua_pushnumber(L, toInt(L, 1));
    return 1;
}

int IsFrontend(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gGame.mbFrontend);
    return 1;
}

#include "game/scriptBindingsImpl3.h"
#include "game/scriptBindingsTail.h"
#include "game/cFont.h"
#include "game/cRenderParams.h"
#include "game/cRenderTarget.h"
#include "game/cShoreGrids.h"
#include "game/cViewControls.h"
#include "game/fxMath.h"
#include "game/guiScriptValues.h"
#include "game/mpScript.h"
#include "game/textureLayer.h"
#include "game/video.h"

#if BUILD_VERSION >= BW2_EU
// EU: SetAttractMode(on): the front end's attract movie keeps the pointer on (cGame::updateEngine)
int SetAttractMode(lua_State* L) {
    scriptTrace(L, 1);
    bool on = lua_toboolean(L, 1) != 0;
    if (on) {
        gGame.mbAttractMode = 1;
    } else {
        gGame.mbAttractMode = 0;
    }
    return 0;
}
#endif

int UpdatePage(lua_State* L) {
    scriptTrace(L, 1);
    bool ok = false;
    if (gGame.mbMenuLevel) {
        if (lua_type(L, 1) == LUA_TTABLE) {
            ok = true;
        } else {
            scriptError(L, "parameter is not a table");
        }
    }
    lua_pushboolean(L, ok);
    return 1;
}

int RenderPage(lua_State* L) {
    scriptTrace(L, 1);
    bool ok = false;
    if (gGame.mbMenuLevel) {
        if (lua_type(L, 1) == LUA_TTABLE) {
            ok = true;
        } else {
            scriptError(L, "parameter is not a table");
        }
    }
    lua_pushboolean(L, ok);
    return 1;
}

int ClosePage(lua_State* L) {
    scriptTrace(L, 1);
    bool ok = false;
    if (lua_type(L, 1) == LUA_TTABLE) {
        gFrontendPageStack.close(L);
        ok = true;
    } else {
        scriptError(L, "parameter is not a table");
    }
    lua_pushboolean(L, ok);
    return 1;
}

#if BUILD_VERSION < BW2_EU   // EU: rewritten after OpenPage (scriptBindingsImpl3.h)
// SetListBoxData(id, row, selected) or SetListBoxData(id, row, value, text)
int SetListBoxData(lua_State* L) {
    scriptTrace(L, 3, 4);
    cObjectId id = toObjectId(L, 1);
    int row = toInt(L, 2);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cGUIListBoxWidget::sClass)) {
        cGUIListBoxWidget* listBox = static_cast<cGUIListBoxWidget*>(object);
        if (lua_gettop(L) == 3) {
            listBox->setItemPassive(row, lua_toboolean(L, 3) != 0);
        } else {
            int value = toInt(L, 3);
            cFxStringBuf text(lua_tostring(L, 4));
            listBox->setItemText(row, value, &text);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}
#endif

int OpenTexture(lua_State* L) {
    cFrontendTexture texture;
    texture.open(L);
    return 0;
}

int RenderTexture(lua_State* L) {
    scriptTrace(L, 1);
    cFrontendTexture texture;
    lua_pushvalue(L, 1);
    texture.render(L);
    return 0;
}

int CloseTexture(lua_State* L) {
    cFrontendTexture texture;
    texture.close(L);
    return 0;
}

// The sprite's rotation and order setters and its colour getter, used only here.
inline void setSpriteRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

inline void setSpriteAngle(cSprite* sprite, f32 angle) {
    sVec2 rotation;
    rotation.x = (f32)sin(angle);
    rotation.y = (f32)cos(angle);
    setSpriteRotation(sprite, rotation);
}

inline void setSpriteOrder(cSprite* sprite, u16 order) {
    sprite->mOrder = order;
}

// the sprite of a cScriptSprite, reset to scale 1, no rotation, in front
int GetSprite(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id;
    id.mValue = toUnsigned(L, 1);
    cSprite* sprite = static_cast<cScriptSprite*>(findObject(id))->mSprite;
    if (sprite) {
        f32 scale = 1.0f;
        f32 angle = 0.0f;
        u16 order = (u16)gDrawLayerCount - 800;
        sprite->setScale(scale);
        setSpriteAngle(sprite, angle);
        setSpriteOrder(sprite, order);
    }
    lua_pushlightuserdata(L, sprite);
    return 1;
}

// PlaySound(object): plays the 'LUA0' sound on the object's emitter
int PlaySound(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id;
    id.mValue = toUnsigned(L, 1);
    cScriptedSound* object = static_cast<cScriptedSound*>(findObject(id));
    void* emitter = object->mSound;
    if (emitter) {
        sVector4 offset(0.0f, 0.0f, 0.0f, 0.0f);
        soundPlay((cSoundBase*)emitter, 'LUA0', 0, &offset, 0, 0, 0, 0);
    }
    return 0;
}

int ZDepthSprite(lua_State* L) {
    scriptTrace(L, 2);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    int order = toInt(L, 2);
    if (sprite) {
        sprite->mOrder = order;
    }
    return 0;
}

int MoveSprite(lua_State* L) {
    scriptTrace(L, 3);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    f32 x = toFloat(L, 2);
    f32 y = toFloat(L, 3);
    if (sprite) {
        sVec2 pos;
        pos.x = x;
        pos.y = y;
        sprite->setPos(pos);
    }
    return 0;
}

int ScaleSprite(lua_State* L) {
    scriptTrace(L, 2);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    f32 scale = toFloat(L, 2);
    if (sprite) {
        sprite->setScale(scale);
    }
    return 0;
}

int RotateSprite(lua_State* L) {
    scriptTrace(L, 2);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    checkNumber(L, 2);
    f32 angle = lua_tonumber(L, 2);
    if (sprite) {
        setSpriteAngle(sprite, angle);
    }
    return 0;
}

// the sprite's colour copied as a word, then a second colour built from its rgb and the alpha
int FadeSprite(lua_State* L) {
    scriptTrace(L, 2);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    int alpha = toInt(L, 2);
    if (sprite) {
        sU8Color colour;
        sU8Color current;
        *reinterpret_cast<u32*>(&current) = *reinterpret_cast<const u32*>(&sprite->mColour);
        colour.r = current.r;
        colour.g = current.g;
        colour.b = current.b;
        colour.a = alpha;
        sprite->setColour(colour);
    }
    return 0;
}

int DrawSprite(lua_State* L) {
    scriptTrace(L, 1);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    if (sprite) {
        sprite->draw(1, 1, 0);
    }
    return 0;
}

int StartAnimatingSprite(lua_State* L) {
    scriptTrace(L, 1);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    if (sprite && (sprite->mFlags & SPRPROP_TILEDFORANIM)) {
        sprite->mFlags |= SPRPROP_ANIMATE;
    }
    return 0;
}

int StopAnimatingSprite(lua_State* L) {
    scriptTrace(L, 1);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    if (sprite) {
        sprite->mFlags &= ~SPRPROP_ANIMATE;
    }
    return 0;
}

int SetFrameSprite(lua_State* L) {
    scriptTrace(L, 2);
    cSprite* sprite = (cSprite*)lua_touserdata(L, 1);
    int frame = toInt(L, 2);
    if (sprite && (u8)frame < sprite->mTotalFrames) {
        sprite->mFrame = frame;
    }
    return 0;
}

int OpenSprite(lua_State* L) {
    cFrontendSprite sprite;
    sprite.open(L);
    return 0;
}

int RenderSprite(lua_State* L) {
    scriptTrace(L, 2);
    cFrontendSprite sprite;
    lua_pushvalue(L, 1);
    sprite.render(L);
    return 0;
}

int CloseSprite(lua_State* L) {
    cFrontendSprite sprite;
    sprite.close(L);
    return 0;
}

int RenderRect(lua_State* L) {
    scriptTrace(L, 2);
    cFrontendRect rect;
    lua_pushvalue(L, 1);
    rect.render(L);
    return 0;
}

int RunLevel(lua_State* L) {
    scriptTrace(L, 1);
    gGame.beginLoad(toInt(L, 1));
    return 0;
}

int ReportMemUsage(lua_State* L) {
    scriptTrace(L, 1);
    reportMemUsage(lua_tostring(L, 1));
    return 0;
}

int TriggerGarbageCollect(lua_State* L) {
    lua_setgcthreshold(L, 0);
    return 0;
}

// levels done, current level and slot (from 1)
int GetPersistentData(lua_State* L) {
    u32 currentLevel;
    u8 slot = gSaveData.mCurrentProfile;
    cSaveProfile& progress = gSaveData.mpFile->mProfiles[slot];
    u32 levelsDone = progress.mLevelsDone;
    currentLevel = progress.mMap;
    lua_pushnumber(L, levelsDone);
    lua_pushnumber(L, currentLevel);
    u32 slotNumber = (u8)(slot + 1);
    lua_pushnumber(L, slotNumber);
    return 3;
}

// no coins in this build
int GetCoinCountForMission(lua_State* L) {
    scriptTrace(L, 1);
    toInt(L, 1);
    u32 coins = 0;
    lua_pushnumber(L, coins);
    return 1;
}

int GetTotalCoinCount(lua_State* L) {
    scriptTrace(L, 0);
    u32 total = gSaveData.totalCount();
    lua_pushnumber(L, total);
    return 1;
}

int GetReasonForDefeatStringID(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gSaveData.mReasonForDefeat);
    return 1;
}

// slots count from 1 in the scripts
int SetSelectedSlot(lua_State* L) {
    scriptTrace(L, 1);
    u8 slot = toUnsigned(L, 1);
    gSaveData.mCurrentProfile = slot - 1;
    gSaveData.mHighestMissionAttempted = 0;
    return 0;
}

int SetCurrentLevel(lua_State* L) {
    scriptTrace(L, 1);
    u8 level = toUnsigned(L, 1);
    currentProfile().mMap = level;
    gSaveData.getRecord(level);
    return 0;
}

int GetCurrentLevel(lua_State* L) {
    u32 level = currentProfile().mMap;
    lua_pushnumber(L, level);
    return 1;
}

int SetLevelsDone(lua_State* L) {
    scriptTrace(L, 1);
    setLevelsDone(currentProfile(), toUnsigned(L, 1));
    return 0;
}

int GetLevelsDone(lua_State* L) {
    u32 levelsDone = currentProfile().mLevelsDone;
    lua_pushnumber(L, levelsDone);
    return 1;
}

// the highest level attempted or done
int GetLevelsAttemptedOrDone(lua_State* L) {
    cSaveProfile& progress = currentProfile();
    lua_pushnumber(L, highestAttempted(progress));
    return 1;
}

int RegisterMissionAttempt(lua_State* L) {
    scriptTrace(L, 1);
    u8 mission = toUnsigned(L, 1);
    u8 last = gSaveData.mHighestMissionAttempted;
    gSaveData.mHighestMissionAttempted = last > mission ? last : mission;
    return 0;
}

int GetSelectedSlot(lua_State* L) {
    u32 slot = (u8)(gSaveData.mCurrentProfile + 1);
    lua_pushnumber(L, slot);
    return 1;
}

int GetMissionData(lua_State* L) {
    cMissionStats& stats = gSaveData.mCursor;
    u32 data0 = stats.mByte0;
    u32 data1 = stats.mByte1;
    u32 data2 = stats.mByte2;
    u32 data3 = stats.mByte3;
    lua_pushnumber(L, data0);
    lua_pushnumber(L, data1);
    lua_pushnumber(L, data2);
    lua_pushnumber(L, data3);
    return 4;
}

// a slot's stored statistics (the current ones are parked in slot 0 meanwhile)
int GetStoredMissionData(lua_State* L) {
    scriptTrace(L, 1);
    u32 slot = toUnsigned(L, 1);
    gSaveData.setRecord(0);
    gSaveData.getRecord(slot);
    cMissionStats& stats = gSaveData.mCursor;
    u32 data0 = stats.mByte0;
    u32 data1 = stats.mByte1;
    u32 data2 = stats.mByte2;
    u32 data3 = stats.mByte3;
    lua_pushnumber(L, data0);
    lua_pushnumber(L, data1);
    lua_pushnumber(L, data2);
    lua_pushnumber(L, data3);
    gSaveData.getRecord(0);
    return 4;
}

int SetMissionStatus(lua_State* L) {
    scriptTrace(L, 1);
    u32 status = toUnsigned(L, 1);
    setMissionStatus(status);
    return 0;
}

int GetMissionStatus(lua_State* L) {
    lua_pushnumber(L, gSaveData.mStatus & 0x0FFFFFFF);
    return 1;
}

// all the given status bits set
int TestMissionStatus(lua_State* L) {
    scriptTrace(L, 1);
    u32 bits = toUnsigned(L, 1);
    lua_pushboolean(L, (bits & gSaveData.mStatus) == bits);
    return 1;
}

// no bonuses in this build
int IsBonusDone(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushboolean(L, false);
    return 1;
}

int SetBonusDone(lua_State* L) {
    scriptTrace(L, 1);
    return 0;
}

int GetSlotTime(lua_State* L) {
    scriptTrace(L, 1);
    u8 slot = toInt(L, 1);
    lua_pushnumber(L, gSaveData.mpFile->mProfiles[slot].mTime);
    return 1;
}

static char sTimeString[16];

// a slot's play time as "hh:mm:ss" (hours at most 99)
int GetSlotTimeString(lua_State* L) {
    scriptTrace(L, 1);
    u8 slot = toInt(L, 1);
    f32 time = gSaveData.mpFile->mProfiles[slot].mTime;
    u32 hours = time / 3600.0f;
    time -= hours * 3600;
    u32 minutes = time / 60.0f;
    time -= minutes * 60;
    u32 seconds = time;
    sprintf(sTimeString, "%02u:%02u:%02u", hours < 100 ? hours : 99, minutes, seconds);
    if (sTimeString[0]) {
        lua_pushstring(L, sTimeString);
    } else {
        lua_pushstring(L, 0);
    }
    return 1;
}

// does nothing in this build (and returns 1 without pushing)
int Rumble(lua_State* L) {
    scriptTrace(L, 3);
    return 1;
}

// player 0 in a network game
int ControlMode(lua_State* L) {
    scriptTrace(L, 2);
    u32 player = toUnsigned(L, 1);
    u32 mode = toUnsigned(L, 2);
    gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player]->mControlMode = mode;
    return 1;
}

int GetCardError(lua_State* L) {
    lua_pushnumber(L, gNandFile.getBusyState());
    return 1;
}

int ClearCardError(lua_State* L) {
    gNandFile.mCardError = 0;
    return 0;
}

int ResetToIPL(lua_State* L) {
    resetLeaveGame(gResetHandler, 1);
    return 0;
}

int CheckSaveFile(lua_State* L) {
    lua_pushboolean(L, gSaveData.fileCmd2());
    return 1;
}

int CreateSaveFile(lua_State* L) {
    lua_pushboolean(L, gSaveData.fileCmd1());
    return 1;
}

int WriteSaveFile(lua_State* L) {
    lua_pushboolean(L, gSaveData.fileCmd3());
    return 1;
}

int DeleteSaveFile(lua_State* L) {
    lua_pushboolean(L, gSaveData.fileCmd4());
    return 1;
}

int CheckNANDResources(lua_State* L) {
    scriptTrace(L, 2);
    u16 files = toInt(L, 1);
    u16 blocks = toInt(L, 2);
    lua_pushboolean(L, gNandQueue.postRange(files, blocks));
    return 1;
}

// the record converted straight from Lua's double
int SetCurrentMissionStats(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.setRecord(toNumber(L, 1));
    return 0;
}

int ClearCurrentMissionStats(lua_State* L) {
    memset(&gSaveData.mCursor, 0, sizeof(cMissionStats));
    return 0;
}

// the record converted straight from Lua's double, as SetCurrentMissionStats
int LoadCurrentMissionStats(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.getRecord(toNumber(L, 1));
    return 0;
}

int StartNewSlot(lua_State* L) {
    currentProfile().reset();
    return 0;
}

int GetMissionPowerData(lua_State* L) {
    u8 flag1, flag0;
    u32 data2, data4, data6, data1, data3, data5, data7, data0;
    scriptTrace(L, 1);
    data0 = gSaveData.mMissionResults.mKills[1][0][0];
    data1 = gSaveData.mMissionResults.mKills[1][0][1];
    data2 = gSaveData.mMissionResults.mKills[1][1][0];
    data3 = gSaveData.mMissionResults.mKills[1][1][1];
    data4 = gSaveData.mMissionResults.mKills[1][2][0];
    data5 = gSaveData.mMissionResults.mKills[1][2][1];
    data6 = gSaveData.mMissionResults.mKills[1][3][0];
    data7 = gSaveData.mMissionResults.mKills[1][3][1];
    flag0 = gSaveData.mMissionResults.mPowerFlags[0];
    flag1 = gSaveData.mMissionResults.mPowerFlags[1];
    setTableNumber(L, data0, 1, 1);
    setTableNumber(L, data1, 2, 1);
    setTableNumber(L, data2, 3, 1);
    setTableNumber(L, data3, 4, 1);
    setTableNumber(L, data4, 5, 1);
    setTableNumber(L, data5, 6, 1);
    setTableNumber(L, data6, 7, 1);
    setTableNumber(L, data7, 8, 1);
    setTableNumber(L, flag0, 9, 1);
    setTableNumber(L, flag1, 10, 1);
    return 0;
}

int GetMissionTechniqueData(lua_State* L) {
    u8 flag1, flag0;
    u32 data2, data4, data6, data1, data3, data5, data7, data0;
    scriptTrace(L, 1);
    data0 = gSaveData.mMissionResults.mKills[0][0][0];
    data1 = gSaveData.mMissionResults.mKills[0][0][1];
    data2 = gSaveData.mMissionResults.mKills[0][1][0];
    data3 = gSaveData.mMissionResults.mKills[0][1][1];
    data4 = gSaveData.mMissionResults.mKills[0][2][0];
    data5 = gSaveData.mMissionResults.mKills[0][2][1];
    data6 = gSaveData.mMissionResults.mKills[0][3][0];
    data7 = gSaveData.mMissionResults.mKills[0][3][1];
    flag0 = gSaveData.mMissionResults.mTechniqueFlags[0];
    flag1 = gSaveData.mMissionResults.mTechniqueFlags[1];
    setTableNumber(L, data0, 1, 1);
    setTableNumber(L, data1, 2, 1);
    setTableNumber(L, data2, 3, 1);
    setTableNumber(L, data3, 4, 1);
    setTableNumber(L, data4, 5, 1);
    setTableNumber(L, data5, 6, 1);
    setTableNumber(L, data6, 7, 1);
    setTableNumber(L, data7, 8, 1);
    setTableNumber(L, flag0, 9, 1);
    setTableNumber(L, flag1, 10, 1);
    return 0;
}

int GetMissionSpeedData(lua_State* L) {
    scriptTrace(L, 1);
    f32 step = gSaveData.mTimeStep;
    u32 data0 = gSaveData.mMissionResults.mSpeedData[0];
    u32 data1 = gSaveData.mMissionResults.mSpeedData[1];
    u32 speedTime = step;
    u32 time = gSaveData.mCursor.mTime;
    setTableNumber(L, data0, 1, 1);
    setTableNumber(L, data1, 2, 1);
    setTableNumber(L, speedTime, 3, 1);
    setTableNumber(L, time, 4, 1);
    return 0;
}

int NewSaveFile(lua_State* L) {
    gSaveData.initFile();
    return 0;
}

// the options screen edits a copy of the slot's options
int InitSettings(lua_State* L) {
    cGameOptions& slot = currentProfile().mOptions;
    cGameOptions& settings = gSaveData.mOptions;
    settings.mVolume0 = slot.mVolume0;
    settings.mVolume1 = slot.mVolume1;
    settings.mVolume2 = slot.mVolume2;
    settings.mFlags = slot.mFlags;
    settings.mRumble = slot.mRumble;
    return 0;
}

int EndSettings(lua_State* L) {
    cGameOptions& slot = currentProfile().mOptions;
    cGameOptions& settings = gSaveData.mOptions;
    slot.mVolume0 = settings.mVolume0;
    slot.mVolume1 = settings.mVolume1;
    slot.mVolume2 = settings.mVolume2;
    slot.mFlags = settings.mFlags;
    slot.mRumble = settings.mRumble;
    return 0;
}

// SetGameSaveValid(which, valid)
int SetGameSaveValid(lua_State* L) {
    scriptTrace(L, 2);
    bool which = lua_toboolean(L, 1) != 0;
    bool valid = lua_toboolean(L, 2) != 0;
    if (which) {
        gSaveData.mbCheckpointSaveValid = valid;
    } else {
        gSaveData.mbGameSaveValid = valid;
    }
    return 0;
}

int GetGameSaveValid(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushboolean(L, toBool(L, 1) ? gSaveData.mbCheckpointSaveValid : gSaveData.mbGameSaveValid);
    return 1;
}

int ApplySettings(lua_State* L) {
    gSaveData.mOptions.applyAll();
    return 0;
}

int GetMusicVolume(lua_State* L) {
    u32 volume = gSaveData.mOptions.mVolume0;
    lua_pushnumber(L, volume);
    return 1;
}

int SetMusicVolumeS(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.mOptions.mVolume0 = toInt(L, 1);
    gSaveData.mOptions.applyVolume0();
    return 0;
}

int GetSFXVolume(lua_State* L) {
    u32 volume = gSaveData.mOptions.mVolume1;
    lua_pushnumber(L, volume);
    return 1;
}

int SetSFXVolume(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.mOptions.mVolume1 = toInt(L, 1);
    gSaveData.mOptions.applyVolume1();
    return 0;
}

int GetCOVoiceVolume(lua_State* L) {
    u32 volume = gSaveData.mOptions.mVolume2;
    lua_pushnumber(L, volume);
    return 1;
}

int SetCOVoiceVolume(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.mOptions.mVolume2 = toInt(L, 1);
    gSaveData.mOptions.applyVolume2();
    return 0;
}

int GetCOSubtitles(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gSaveData.mOptions.mFlags & 1);
    return 1;
}

int SetCOSubtitles(lua_State* L) {
    scriptTrace(L, 1);
    if (toBool(L, 1)) {
        gSaveData.mOptions.mFlags |= 1;
    } else {
        gSaveData.mOptions.mFlags &= ~1;
    }
    gSaveData.mOptions.reserved0();
    return 0;
}

int GetMovieSubtitles(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, (gSaveData.mOptions.mFlags >> 1) & 1);
    return 1;
}

int SetMovieSubtitles(lua_State* L) {
    scriptTrace(L, 1);
    if (toBool(L, 1)) {
        gSaveData.mOptions.mFlags |= 2;
    } else {
        gSaveData.mOptions.mFlags &= ~2;
    }
    gSaveData.mOptions.reserved1();
    return 0;
}

// GetFollowMode() (also GetSpawnMode, GetAttackMode): the follow mode setting, 0 or 1
int GetFollowMode(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, (gSaveData.mOptions.mFlags >> 8) & 1);
    return 1;
}

int SetFollowMode(lua_State* L) {
    scriptTrace(L, 1);
    switch ((int)lua_tonumber(L, 1)) {
    case 1:
        gSaveData.mOptions.mFlags |= 0x100;
        break;
    case 0:
    default:
        gSaveData.mOptions.mFlags &= ~0x100;
        break;
    }
    gSaveData.mOptions.reserved2();
    return 0;
}

// GetFieldToggle()
int GetFieldToggle(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, (gSaveData.mOptions.mFlags >> 9) & 1);
    return 1;
}

int SetFieldToggle(lua_State* L) {
    scriptTrace(L, 1);
    switch ((int)lua_tonumber(L, 1)) {
    case 1:
        gSaveData.mOptions.mFlags |= 0x200;
        gSaveData.mOptions.mRumble = 1;
        break;
    case 0:
    default:
        gSaveData.mOptions.mFlags &= ~0x200;
        gSaveData.mOptions.mRumble = 0;
        break;
    }
    gSaveData.mOptions.refreshRumble();
    return 0;
}

// GetTutorialMode(): always true in this build
int GetTutorialMode(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, true);
    return 1;
}

int SetTutorialMode(lua_State* L) {
    scriptTrace(L, 1);
    if (toBool(L, 1)) {
        gSaveData.mOptions.mFlags |= 0x400;
    } else {
        gSaveData.mOptions.mFlags &= ~0x400;
    }
    gSaveData.mOptions.reserved4();
    return 0;
}

// 1 for 16:9
int GetScreenRatio(lua_State* L) {
    u32 wide = gWideScreen;
    lua_pushnumber(L, wide);
    return 1;
}

int ControllerErrorMessages(lua_State* L) {
    scriptTrace(L, 1);
    bool disable = lua_toboolean(L, 1) != 0;
    cControllerWatcher::get().mIdle = disable;    // also the Lua switch of the error messages
    return 0;
}

// returns the previous state
int EnableControllerErrorMessages(lua_State* L) {
    scriptTrace(L, 1);
    bool enable = toBool(L, 1);
    bool wasIdle = cControllerWatcher::get().mIdle;
    cControllerWatcher& watcher = cControllerWatcher::get();
    watcher.mIdle = !enable;
    lua_pushboolean(L, !wasIdle);
    return 1;
}

int GetControllerErrorMessagesEnabled(lua_State* L) {
    scriptTrace(L, 0);
    cControllerWatcher& watcher = cControllerWatcher::get();
    lua_pushboolean(L, !watcher.mIdle);
    return 1;
}

// in 640x480 units (a 16:9 screen is squeezed to 4:3)
int GetCursorPosition(lua_State* L) {
    sVec2 pos = gPointerPosition;
    if (gWideScreen) {
        pos.x = 1.3333333f * pos.x - 106.666664f;
    }
    lua_pushnumber(L, pos.x);
    lua_pushnumber(L, pos.y);
    return 2;
}

// in degrees

int GetCursorRoll(lua_State* L) {
    lua_pushnumber(L, 57.295776f * (3.1415927f + padGetCursorRoll()) - 180.0f);
    return 1;
}

int SetCursorState(lua_State* L) {
    guiSetCursorState(toUnsigned(L, 1));
    return 0;
}

int GetRumble(lua_State* L) {
    u32 rumble = padIsRumbleEnabled() != 0;
    lua_pushnumber(L, rumble);
    return 1;
}

// does nothing in this build
int SetRumble(lua_State* L) {
    scriptTrace(L, 1);
    toInt(L, 1);
    return 0;
}

int GetUnlockFlags(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, currentProfile().mUnlockFlags);
    return 1;
}

int SetUnlockFlags(lua_State* L) {
    scriptTrace(L, 1);
    currentProfile().mUnlockFlags = toUnsigned(L, 1);
    return 0;
}

int GetUnlockSeenFlags(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, currentProfile().mUnlockSeenFlags);
    return 1;
}

int SetUnlockSeenFlags(lua_State* L) {
    scriptTrace(L, 1);
    currentProfile().mUnlockSeenFlags = toUnsigned(L, 1);
    return 0;
}

// TestUnlockFlag(flags, flag): all of flag's bits set
int TestUnlockFlag(lua_State* L) {
    scriptTrace(L, 2);
    u32 flags = toUnsigned(L, 1);
    u32 flag = toUnsigned(L, 2);
    lua_pushboolean(L, (flag & flags) == flag);
    return 1;
}

int TestAnyUnlockFlag(lua_State* L) {
    scriptTrace(L, 2);
    u32 flags = toUnsigned(L, 1);
    u32 flag = toUnsigned(L, 2);
    lua_pushboolean(L, (flags & flag) != 0);
    return 1;
}

int AddUnlockFlag(lua_State* L) {
    scriptTrace(L, 2);
    u32 flags = toUnsigned(L, 1);
    u32 flag = toUnsigned(L, 2);
    lua_pushnumber(L, flags | flag);
    return 1;
}

int RemoveUnlockFlag(lua_State* L) {
    scriptTrace(L, 2);
    u32 flags = toUnsigned(L, 1);
    u32 flag = toUnsigned(L, 2);
    lua_pushnumber(L, flags & ~flag);
    return 1;
}

int SetGeneralPurposeFlags(lua_State* L) {
    scriptTrace(L, 1);
    gSaveData.mGeneralPurposeFlags = toUnsigned(L, 1);
    return 0;
}

int GetGeneralPurposeFlags(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gSaveData.mGeneralPurposeFlags);
    return 1;
}

int GetNumGlobalStrings(lua_State* L) {
    lua_pushnumber(L, gMissionData->getTextCount());
    return 1;
}

// the global string with an id, in 8 bits
int GetString(lua_State* L) {
    scriptTrace(L, 1);
    char text[512];
    stringCopyWideToNarrow(text, (const wchar_t*)guiGetText(toUnsigned(L, 1)));
    if (text[0]) {
        lua_pushstring(L, text);
    } else {
        lua_pushstring(L, 0);
    }
    return 1;
}

// GetStringFromTable(table): the table's texts joined, in 8 bits
int GetStringFromTable(lua_State* L) {
    scriptTrace(L, 1);
    cFxStringBuf texts;
    cFxString8 result("");
    if (lua_type(L, 1) == LUA_TTABLE) {
        guiReadTextList(L, &texts, 1);
        const u16* chars = bufChars(texts);
        char buffer[1024];
        char* out = buffer;
        int length = 0;
        while (*chars != 0 && length < 1023) {
            *out = *chars;
            chars++;
            out++;
            length++;
        }
        buffer[length] = 0;
        result.assign(buffer);
    }
    lua_pushstring(L, str8Chars(result));
    return 1;
}

// GetCharFromString(text, index)
int GetCharFromString(lua_State* L) {
    scriptTrace(L, 2);
    const char* text = lua_tostring(L, 1);
    int index = toInt(L, 2);
    if (text) {
        char c[2];
        c[0] = text[index];
        c[1] = 0;
        lua_pushstring(L, c);
    } else {
        lua_pushstring(L, "");
    }
    return 1;
}

// FormatString(format, ...): "%1" to "%9" become the arguments after the format
int FormatString(lua_State* L) {
    scriptTrace(L, 2, 10);
    char buffer[256];
    u8 length = 0;
    const char* format = lua_tostring(L, 1);
    u32 size = strlen(format);
    for (u32 i = 0; i < size; i++, format++) {
        if (*format == '%') {
            format++;
            i++;
            u8 arg = *format - '0';
            if (arg != 0 && arg < 10 && lua_gettop(L) > arg) {
                const char* text = lua_tostring(L, arg + 1);
                for (u32 j = 0; j < strlen(text); j++) {
                    buffer[length++] = text[j];
                    if (length >= sizeof(buffer)) {
                        length = 255;
                        break;
                    }
                }
            }
        } else {
            buffer[length++] = *format;
            if (length >= sizeof(buffer)) {
                length = 255;
                break;
            }
        }
    }
    buffer[length] = 0;
    lua_pushstring(L, buffer);
    return 1;
}

#if BUILD_VERSION >= BW2_EU
// EU: UnAccentString(text): the text with its accented letters made plain
int UnAccentString(lua_State* L) {
    scriptTrace(L, 1);
    char buffer[0x100];
    mpUnAccentString(lua_tostring(L, 1), buffer, sizeof(buffer));
    lua_pushstring(L, buffer);
    return 1;
}
#endif

int SetFontKernFactor(lua_State* L) {
    scriptTrace(L, 2);
    sFont* font = (sFont*)gFontTable.mpFonts[toInt(L, 1)];
    if (font) {
        font->mKernFactor = toFloat(L, 2);
    }
    return 0;
}

int SetFontLeadFactor(lua_State* L) {
    scriptTrace(L, 2);
    sFont* font = (sFont*)gFontTable.mpFonts[toInt(L, 1)];
    if (font) {
        font->mScale = toFloat(L, 2);
    }
    return 0;
}

// DrawText(text or string id, x, y, r, g, b, a, font)
int DrawText(lua_State* L) {
    scriptTrace(L, 8);
    sFont* font = (sFont*)gFontTable.mpFonts[toInt(L, 8)];
    if (font) {
        char buffer[512];
        const char* text = 0;
        switch (lua_type(L, 1)) {
        case LUA_TNUMBER:
            stringCopyWideToNarrow(buffer, (const wchar_t*)guiGetText(toUnsigned(L, 1)));
            text = buffer;
            break;
        case LUA_TSTRING:
            text = lua_tostring(L, 1);
            break;
        }
        if (text && *text) {
            sVec2 pos = { 0.0f, 0.0f };
            pos.x = toFloat(L, 2);
            pos.y = toFloat(L, 3);
            sU8Color colour;
            colour.r = toInt(L, 4);
            colour.g = toInt(L, 5);
            colour.b = toInt(L, 6);
            colour.a = toInt(L, 7);
            textDrawNarrow(font, text, &pos, &colour, 0, gDrawLayerCount, 0);
        }
    }
    return 0;
}

// GetWidgetValue(id, property): the property's value as an 8-bit string
int GetWidgetValue(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (!object) {
        invalidObjectError(L, id);
    }
    char text[512];
    cFxStringBuf value = object->getProperty(cFxString(lua_tostring(L, 2)), 0);
    u32 size = value.length() + 1;
    copyTo(value, text, size);
    lua_pushstring(L, text);
    return 1;
}

// SetWidgetValue(id, property, value)
int SetWidgetValue(lua_State* L) {
    scriptTrace(L, 3);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (!object) {
        invalidObjectError(L, id);
    }
    const char* property = lua_tostring(L, 2);
    const char* value = lua_tostring(L, 3);
    // the value is built as a cFxStringBuf; cReflect.h types setProperty's value cFxString
    if (!object->setProperty(cFxString(property), (const cFxString&)cFxStringBuf(value), 0)) {
        scriptError(L, "object %d has no attribute %s to set to %s", id.mValue, property, value);
    }
    return 0;
}

// StartWidget(page, id, flag)
int StartWidget(lua_State* L) {
    scriptTrace(L, 3);
    cObjectId id = toObjectId(L, 2);
    gFrontendPageStack.startWidget(L, id, toBool(L, 3));
    return 0;
}

int StopWidget(lua_State* L) {
    scriptTrace(L, 1);
    gFrontendPageStack.stopWidget(L, toObjectId(L, 1));
    return 0;
}

int RenderTextBox(lua_State* L) {
    scriptTrace(L, 2);
    cFrontendTextBox textBox;
    lua_pushvalue(L, 1);
    textBox.render(L);
    return 0;
}

// reads its argument and does nothing in this build
int DebugViewVar(lua_State* L) {
    toFloat(L, 1);
    toInt(L, 1);
    toBool(L, 1);
    lua_tostring(L, 1);
    return 0;
}

// The quadratic Bezier weights of three values (p0 at t = 1, p2 at t = 0)
inline f32 bezier(const f32& p0, const f32& p1, const f32& p2, f32 t) {
    f32 u = 1.0f - t;
    return p0 * (t * t) + p1 * (2.0f * t * u) + p2 * (u * u);
}

// QuadraticBezier(x0, y0, x1, y1, step, bend, points): a curve from (x0, y0) to (x1, y1) bent sideways
// by bend, one point per step of the chord into points[1..], their count in points.n
int QuadraticBezier(lua_State* L) {
    int i;
    int quadrant = 0;
    scriptTrace(L, 7);
    f32 x0 = toFloat(L, 1);
    f32 y0 = toFloat(L, 2);
    f32 x1 = toFloat(L, 3);
    f32 y1 = toFloat(L, 4);
    f32 step = toFloat(L, 5);
    f32 bend = -toFloat(L, 6);
    sVec2 end;
    sVec2 middle;
    sVec2 start;
    sVec2 control;
    sVec2 delta;
    if (x1 <= x0) {
        delta.x = x0 - x1;
        quadrant |= 1;
    } else {
        delta.x = x1 - x0;
    }
    if (y1 <= y0) {
        delta.y = y0 - y1;
        quadrant |= 2;
    } else {
        delta.y = y1 - y0;
    }
    f32 length = sqrtf(delta.x * delta.x + delta.y * delta.y);
    if (length > step) {
        f32 angle;
        f32 t;
        if (delta.x == 0.0f) {
            angle = 1.5707964f;
        } else if (delta.y == 0.0f) {
            angle = 0.0f;
        } else {
            angle = atan(delta.y / delta.x);
        }
        f32 radius = sqrtf(length / 2.0f * (length / 2.0f) + bend * bend);
        f32 offset = atan(bend / (length / 2.0f));
        int count = length / step;
        switch (quadrant) {
        case 0:
        default:
            control.x = x0 + radius * cosf(offset + angle);
            control.y = y0 + radius * sinf(offset + angle);
            break;
        case 1:
            control.x = x0 - radius * cosf(offset + angle);
            control.y = y0 + radius * sinf(offset + angle);
            break;
        case 2:
            control.x = x1 - radius * cosf(offset + angle);
            control.y = y1 + radius * sinf(offset + angle);
            break;
        case 3:
            control.x = x1 + radius * cosf(offset + angle);
            control.y = y1 + radius * sinf(offset + angle);
            break;
        }
        start.x = x1;
        start.y = y1;
        middle.x = control.x;
        middle.y = control.y;
        end.x = x0;
        end.y = y0;
        for (i = 1; i < count; i++) {
            t = (f32)i / (f32)count;
            lua_pushnumber(L, i);
            lua_newtable(L);
            setTableNumber(L, bezier(start.x, middle.x, end.x, t), 1, -1);
            setTableNumber(L, bezier(start.y, middle.y, end.y, t), 2, -1);
            lua_settable(L, 7);
        }
        setFieldNumber(L, "n", i - 1, 7);
    } else {
        setFieldNumber(L, "n", 0.0, 7);
    }
    return 0;
}

// SetCurrentMissionAttempted()
int SetCurrentMissionAttempted(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    if (isLevel(profile.mMap)) {
        profile.mMissionsAttempted |= 1 << profile.mMap;
    }
    return 0;
}

// GetCurrentMissionAttempted()
int GetCurrentMissionAttempted(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    lua_pushboolean(L, isLevel(profile.mMap) ? isSet(profile.mMissionsAttempted, profile.mMap) : false);
    return 1;
}

// SetCurrentMissionCompleted()
int SetCurrentMissionCompleted(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    if (isLevel(profile.mMap)) {
        profile.mMissionsCompleted |= 1 << profile.mMap;
    }
    return 0;
}

// GetCurrentMissionCompleted()
int GetCurrentMissionCompleted(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    lua_pushboolean(L, isLevel(profile.mMap) ? isSet(profile.mMissionsCompleted, profile.mMap) : false);
    return 1;
}

// SetCurrentFMVOutSeen()
int SetCurrentFMVOutSeen(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    if (isLevel(profile.mMap)) {
        profile.mFMVOutSeen |= 1 << profile.mMap;
    }
    return 0;
}

// GetCurrentFMVOutSeen()
int GetCurrentFMVOutSeen(lua_State* L) {
    cSaveProfile& profile = currentProfile();
    lua_pushboolean(L, isLevel(profile.mMap) ? isSet(profile.mFMVOutSeen, profile.mMap) : false);
    return 1;
}

int GetRegionStr(lua_State* L) {
#if BUILD_VERSION == BW2_JP
    lua_pushstring(L, "JPN");
#elif BUILD_VERSION == BW2_EU
    lua_pushstring(L, "EUR");
#else
    lua_pushstring(L, "USA");
#endif
    return 1;
}

int GetLanguageStr(lua_State* L) {
    lua_pushstring(L, kLanguageNames[gGame.mLanguage]);
    return 1;
}

int GetFramesPerSecond(lua_State* L) {
    lua_pushnumber(L, (u32)gFrameRate);
    return 1;
}

// a number the scripts keep between levels
int SetTmpStore(lua_State* L) {
    sTmpStore = toInt(L, 1);
    return 0;
}

int GetTmpStore(lua_State* L) {
    lua_pushnumber(L, sTmpStore);
    return 1;
}

// The build's date and time, shown by GetVersionStr.
#if BUILD_VERSION >= BW2_JP
const char* sBuildDate = "Dec 17 2007";                     // JP build's __DATE__
const char* sBuildTime = "13:12:28";
#elif BUILD_VERSION >= BW2_EU
const char* sBuildDate = "Oct 18 2007";                     // EU build's __DATE__
const char* sBuildTime = "15:39:22";
#else
const char* sBuildDate = "Sep  7 2007";                     // the build's __DATE__
const char* sBuildTime = "12:53:13";                        // and __TIME__
#endif
const char* sNoVersion = "";
f32 gGlobeLongitudeOffset = 0.5f;                                     // the map's longitude offset (GlobePickRegionFromMap)

static char sVersionString[0x100];

// "<date> <time> B2.29 USA Version 744" when the version display is on
int GetVersionStr(lua_State* L) {
    if (gVersionDisplayOn) {
        strcpy(sVersionString, sBuildDate);
        strcat(sVersionString, " ");
        strcat(sVersionString, sBuildTime);
        strcat(sVersionString, " ");
        strcat(sVersionString, "B2.29");
        strcat(sVersionString, " ");
#if BUILD_VERSION == BW2_JP
        strcat(sVersionString, "JPN");
#elif BUILD_VERSION == BW2_EU
        strcat(sVersionString, "EUR");
#else
        strcat(sVersionString, "USA");
#endif
        strcat(sVersionString, " ");
#if BUILD_VERSION >= BW2_JP
        strcat(sVersionString, "Version 845");
#elif BUILD_VERSION >= BW2_EU
        strcat(sVersionString, "Version 785");
#else
        strcat(sVersionString, "Version 744");
#endif
        lua_pushstring(L, sVersionString);
    } else {
        lua_pushstring(L, sNoVersion);
    }
    return 1;
}

// RequestNetworkOpen(mode): from 1; the home button is blocked while the network is open
int RequestNetworkOpen(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    int mode = (int)lua_tonumber(L, 1) - 1;
    blockHomeButton();
    gGame.mpSession->begin(mode, gSaveData.mbWANMode);
    return 0;
}

int RequestNetworkClose(lua_State* L) {
#if BUILD_VERSION >= BW2_EU
    mpClearFriendStatuses();                        // EU: the friends' statuses go with the connection
#endif
    gGame.mpSession->stop();
    unblockHomeButton();
    return 0;
}

int GetNetworkStatus(lua_State* L) {
    int status = 1;
    cNetGame* net = gGame.mpSession;
    u32 state = net->mState;
    if (state == 1 || state == 2) {
        status = 2;
    } else if (net->mpKnet->isConnectionLost()) {
        status = 3;
    } else {
        switch (state) {
        case 13:
            status = 4;
            break;
        case 14:
            status = 5;
            break;
        case 15:
            status = 6;
            break;
        case 18:
            status = 7;
            break;
        case 4:
            status = 8;
            break;
        case 17:
            status = 9;
            break;
        case 8:
            status = 10;
            break;
        case 16:
            status = 11;
            break;
        case 0:
            status = 91;
            break;
        }
    }
    lua_pushnumber(L, status);
    return 1;
}

int GetNetworkErrorCode(lua_State* L) {
    int code = gGame.mpSession->getGlueType();
    lua_pushnumber(L, code);
    return 1;
}

int RequestServerList(lua_State* L) {
    lua_pushboolean(L, gGame.mpSession->getReserved());
    return 1;
}

// no server list in this build
int GetServerList(lua_State* L) {
    return 0;
}

// RequestJoinMPGame(index): joins the index-th valid entry of the transport's server list
int RequestJoinMPGame(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    int index = (int)lua_tonumber(L, 1);
    u32 count = 0;
    sNetServerEntry* entries = gGame.mpSession->mpKnet->getServerList(&count);
    u32 valid = 0;
    for (u32 i = 0; i < count; i++) {
        if (entries[i].mValid) {
            if (valid == index) {
                gGame.mpSession->onSessionEventB((int)&entries[i], 0, 0);
                gGame.setNetworkGame();
            }
            valid++;
        }
    }
    return 0;
}

// RequestCreateMPGame(players)
int RequestCreateMPGame(lua_State* L) {
    scriptTrace(L, 1);
    int players = toInt(L, 1);
    cNetGame* net = gGame.mpSession;
    net->onSessionEventA(players, 2, net->mName);
    gGame.setNetworkGame();
    return 0;
}

int CloseMPGame(lua_State* L) {
    gGame.mpSession->leave();
    gGame.clearNetworkGame();
    return 0;
}

// not while the lobby slot is in state 4
int LeaveMPGame(lua_State* L) {
    cNetGame* net = gGame.mpSession;
    cNetLobby* lobby = net ? net->mpLobby : 0;
    if (lobby && lobby->stateOf(lobby->mLocal) == 4) {
        return 0;
    }
    net->closeKnet();
    gGame.clearNetworkGame();
    return 0;
}

int OtherPlayerQuit(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gGame.mpSession->mQuitRemote);
    return 1;
}

int IQuit(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gGame.mpSession->mQuitLocal);
    return 1;
}

int GetLobbyStatus(lua_State* L) {
    int status = 2;
    lua_pushnumber(L, status);
    return 1;
}

int GetLobbyReadyFlag(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gGame.mpSession->mpLobby->isReady());
    return 1;
}

int ToggleLobbyReadyFlag(lua_State* L) {
    scriptTrace(L, 0);
    gGame.mpSession->mpLobby->toggleReady();
    return 0;
}

// the top 4 bits of the status word
int SetIsClientOrServer(lua_State* L) {
    scriptTrace(L, 1);
    u32 role = toUnsigned(L, 1);
    gSaveData.mStatus = (gSaveData.mStatus & 0x0FFFFFFF) | (role & 0xF0000000);
    return 0;
}

int GetIsClientOrServer(lua_State* L) {
    lua_pushnumber(L, gSaveData.mStatus & ~0x0FFFFFFF);
    return 1;
}

// the session leaves its failure states
int AcceptNetFailure(lua_State* L) {
    scriptTrace(L, 0);
    cNetGame* net = gGame.mpSession;
    switch (net->mState) {
    case 16:
    case 17:
        net->mState = 3;
        break;
    case 13:
    case 14:
    case 15:
    case 18:
        net->mState = 0;
        break;
    }
    return 0;
}

// PrepareSkipCutscene()
int PrepareSkipCutscene(lua_State* L) {
    scriptTrace(L, 0);
    gCutsceneSkip.prepare();
    return 0;
}

// CheckSkipCutscene(): whether the cutscene was skipped
int CheckSkipCutscene(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, gCutsceneSkip.mState == 0);
    return 1;
}

// CleanupSkipCutscene()
int CleanupSkipCutscene(lua_State* L) {
    scriptTrace(L, 0);
    gCutsceneSkip.cleanup();
    return 0;
}

// CoopSetup(object, object, value)
int CoopSetup(lua_State* L) {
    scriptTrace(L, 3);
    cObjectId id = toObjectId(L, 1);
    cObjectId otherId = toObjectId(L, 2);
    cReflect* object = findObject(id);
    cReflect* other = findObjectIf(otherId);
    gCoopMarkers.init(L, static_cast<cObjectiveMarker*>(object), static_cast<cObjectiveMarker*>(other), toFloat(L, 3));
    return 0;
}

// StartMatchMaking(a, b (from 1), c, map (from 1), maps table, d)
int StartMatchMaking(lua_State* L) {
    scriptTrace(L, 6);
    u32 arg1 = toInt(L, 1);
    int arg2 = toInt(L, 2) - 1;
    u32 arg3 = toInt(L, 3);
    int map = toInt(L, 4) - 1;
    if (map > 30) {
        map -= 30;
    }
    u8 maps[30];
    int i = 30;
    while (--i >= 0) {
        lua_pushnumber(L, i + 1);
        lua_gettable(L, 5);
        maps[i] = toBool(L, -1);
        lua_pop(L, 1);
    }
    lua_pushboolean(L, mpStartMatch(arg3, map, arg1, arg2, maps, toInt(L, 6)));
    return 1;
}

int StopMatchMaking(lua_State* L) {
    scriptTrace(L, 0);
    mpCancelMatch();
    return 0;
}

int CheckMatchMaking(lua_State* L) {
    scriptTrace(L, 0);
    int state = mpGetMatchState();
    lua_pushnumber(L, state);
    return 1;
}

// UpdateRematch(choice): 0 when the other player declines or is gone, 1 while undecided, 2 when the
// rematch is on
int UpdateRematch(lua_State* L) {
    scriptTrace(L, 1);
    int choice = toInt(L, 1);
    mpSetPreferredPlayer(-1, 0);
    cNetLobby* lobby = gGame.mpSession->mpLobby;
    if (choice == 0 && lobby->stateOf(lobby->mLocal) == 1) {
        lobby->setLocalState(2, 1);
    }
    if ((s32)lobby->mLocal < 4) {
        switch (lobby->getState(1 - lobby->mLocal)) {
        case 2:
        case 3:
            lua_pushnumber(L, 0.0);
            break;
        case 0:
            lua_pushnumber(L, 2.0);
            break;
        default:
            lua_pushnumber(L, 1.0);
            break;
        }
    } else {
        lua_pushnumber(L, 2.0);
    }
    return 1;
}

// profiles count from 1 in the scripts
int ClearProfile(lua_State* L) {
    scriptTrace(L, 1);
    mpClearProfile(toInt(L, 1) - 1);
    return 0;
}

int GetProfileName(lua_State* L) {
    scriptTrace(L, 1);
    u8 slot = toInt(L, 1) - 1;
    cFxStringBuf name((const u16*)gSaveData.mpFile->mProfiles[slot].mName);
    char text[12];
    copyBufTo(name, text, 9);
    lua_pushstring(L, text);
    return 1;
}

int GetProfileNameCheckResult(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, gGame.mpSession->getGlueMode());
    return 1;
}

int SetProfileName(lua_State* L) {
    scriptTrace(L, 1);
    cFxStringBuf name(lua_tostring(L, 1));
    currentProfile().setName((const wchar_t*)bufChars(name));
    return 0;
}

// GetFriendKey([friend]): the friend's key, or our own, as text
int GetFriendKey(lua_State* L) {
    scriptTrace(L, 0, 1);
    u64 key;
    if (lua_gettop(L) == 1) {
        key = mpGetFriendCode(toInt(L, 1) - 1);
    } else {
        key = mpGetOwnFriendCode();
    }
    u16 wide[16];
    mpFormatFriendKey(key, wide);
    char text[16];
    stringCopyWideToNarrow(text, (const wchar_t*)wide);
    lua_pushstring(L, text);
    return 1;
}

int GetFriendName(lua_State* L) {
    scriptTrace(L, 1);
    cFxStringBuf name((const u16*)mpGetFriendName(toInt(L, 1) - 1));
    char text[12];
    copyBufTo(name, text, 9);
    lua_pushstring(L, text);
    return 1;
}

int GetFriendRank(lua_State* L) {
    scriptTrace(L, 1);
    u8 rank = mpGetFriendRank(toInt(L, 1) - 1);
    lua_pushnumber(L, rank);
    return 1;
}

int SetFriendRank(lua_State* L) {
    scriptTrace(L, 2);
    checkNumber(L, 1);
    int index = (int)lua_tonumber(L, 1) - 1;
    mpSetFriendRank(index, (int)lua_tonumber(L, 2));
    return 0;
}

int SetFriendName(lua_State* L) {
    scriptTrace(L, 2);
    int index = toInt(L, 1) - 1;
    cFxStringBuf name(lua_tostring(L, 2));
    mpSetFriendName(index, (const wchar_t*)bufChars(name));
    return 0;
}

int IsOkToChangeFriends(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpIsOkToChangeFriends());
    return 1;
}

// AddFriend(key text): the result code
int AddFriend(lua_State* L) {
    scriptTrace(L, 1);
    int result = mpAddFriend(atoll(lua_tostring(L, 1)));
    lua_pushnumber(L, result);
    return 1;
}

int DeleteFriend(lua_State* L) {
    scriptTrace(L, 1);
    mpDeleteFriend(toInt(L, 1) - 1);
    return 0;
}

int SaveProfileToUndoBuffer(lua_State* L) {
    scriptTrace(L, 0);
    mpSaveProfileToUndoBuffer();
    return 0;
}

int RestoreProfileFromUndoBuffer(lua_State* L) {
    scriptTrace(L, 0);
    mpRestoreProfileFromUndoBuffer();
    return 0;
}

int MultiPlayerNeedsLoading(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpNeedsLoading());
    return 1;
}

int MultiPlayerNeedsSaving(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpNeedsSaving());
    return 1;
}

int RequestLoadMultiPlayer(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpRequestLoad());
    return 1;
}

int RequestCreateMultiPlayer(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpRequestCreate());
    return 1;
}

int RequestSaveMultiPlayer(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpRequestSave() != 0);
    return 1;
}

int DontSaveMultiPlayer(lua_State* L) {
    scriptTrace(L, 0);
    mpDontSave();
    return 0;
}

int RequestDeleteMultiPlayer(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushboolean(L, mpRequestDelete() != 0);
    return 1;
}

// SetCurrentMPProfile(profile): from 1; also selects that slot
int SetCurrentMPProfile(lua_State* L) {
    scriptTrace(L, 1);
    int profile = toInt(L, 1) - 1;
    mpSetCurrentProfile(profile);
    u8 slot = profile + 1;
    gSaveData.mCurrentProfile = slot - 1;
    gSaveData.mHighestMissionAttempted = 0;
    return 0;
}

int GetCurrentMPProfile(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushnumber(L, mpGetCurrentProfile() + 1);
    return 1;
}

int GetFriendStatusCode(lua_State* L) {
    scriptTrace(L, 1);
    u8 status = mpGetFriendStatusCode(toInt(L, 1) - 1);
    lua_pushnumber(L, status);
    return 1;
}

int GetRankFromDiff(lua_State* L) {
    scriptTrace(L, 1);
    int rank = rankFromDiff(toInt(L, 1));
    lua_pushnumber(L, rank);
    return 1;
}

int GetOwnRank(lua_State* L) {
    scriptTrace(L, 1);
    int rank = mpGetOwnRank();
    lua_pushnumber(L, rank);
    return 1;
}

int GetRankIncreased(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushboolean(L, gSaveData.mbRankIncreased);
    return 1;
}

int GetRankDecreased(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushboolean(L, gSaveData.mbRankDecreased);
    return 1;
}

// compares the rank with the last one seen
int ResetRankChange(lua_State* L) {
    scriptTrace(L, 1);
    u32 rank = mpGetOwnRank();
    gSaveData.mbRankIncreased = rank > gSaveData.mLastRank;
    gSaveData.mbRankDecreased = rank < gSaveData.mLastRank;
    gSaveData.mLastRank = rank;
    return 0;
}

// GetFriendStatusStringTag(friend, tag)
int GetFriendStatusStringTag(lua_State* L) {
    scriptTrace(L, 2);
    int index = toInt(L, 1) - 1;
    if (mpGetFriendCode(index) == 0) {
        return 0;
    }
    int length;
    const char* value = mpGetFriendStatusTag(lua_tostring(L, 2), index, &length);
    if (!value || length < 0) {
        return 0;
    }
    char text[256];
    strncpy(text, value, length);
    text[length] = 0;
    lua_pushstring(L, text);
    return 1;
}

// SetOwnStatusStringTag(tag, value)
int SetOwnStatusStringTag(lua_State* L) {
    scriptTrace(L, 2);
    const char* tag = lua_tostring(L, 1);
    mpSetOwnStatusTag(tag, lua_tostring(L, 2));
    return 0;
}

int RemoveOwnStatusStringTag(lua_State* L) {
    scriptTrace(L, 1);
    mpRemoveOwnStatusTag(lua_tostring(L, 1));
    return 0;
}

// GetMPStatistics(a (from 1), b (from 1), c)
int GetMPStatistics(lua_State* L) {
    scriptTrace(L, 3);
    checkNumber(L, 1);
    u32 arg1 = (u32)lua_tonumber(L, 1) - 1;
    checkNumber(L, 2);
    u32 arg2 = (u32)lua_tonumber(L, 2) - 1;
    int value = mpGetStatistic(arg1, arg2, toUnsigned(L, 3));
    lua_pushnumber(L, value);
    return 1;
}

// records the finished match (levels 52-61 are the skirmish maps)
int UpdateMPStatistics(lua_State* L) {
    bool skirmish;
    scriptTrace(L, 0);
    int result = 1;
    skirmish = false;
    int map = currentProfile().mMap - 32;
    if (map >= 20 && map <= 29) {
        skirmish = true;
    }
    u32 online = (gSaveData.mStatus >> 15) & 1;
    if (online) {
        int outcome = gSaveData.mCursor.mByte3;
        if (!skirmish) {
            outcome = 4;
        }
        switch (outcome) {
        case 0:
            result = 1;
            break;
        case 1:
            result = 2;
            break;
        case 2:
            result = 3;
            break;
        case 3:
            result = 4;
            break;
        case 4:
            result = 5;
            break;
        }
    }
    mpUpdateStatistics(mpGetFriendIndex(), map, result, 1);
    if (!skirmish) {
        mpUpdateSkill(online);
    }
    gGame.mpSession->sendProfile();
    return 0;
}

// returns the previous value
int UpdateMPUnlockStatus(lua_State* L) {
    scriptTrace(L, 1);
    int status = toInt(L, 1);
    u32 previous = gSaveData.mMPUnlockStatus;
    gSaveData.mMPUnlockStatus = status;
    lua_pushnumber(L, previous);
    return 1;
}

// GetPlayerInformation(player): name, two numbers and six counts of a lobby player
int GetPlayerInformation(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    u32 player = (u32)lua_tonumber(L, 1) - 1;
    sNetPlayerInfo* info = gGame.mpSession->mpLobby->getPlayerInfo(player);
    cFxStringBuf name((const u16*)info->mName);
    char text[12];
    copyTo(name, text, 9);
    lua_pushstring(L, text);
    lua_pushnumber(L, info->mSkill);
    lua_pushnumber(L, info->mUncertainty);
    lua_pushnumber(L, info->mFinishedLevels0To9);
    lua_pushnumber(L, info->mUnfinishedLevels0To9);
    lua_pushnumber(L, info->mFinishedLevels10To19);
    lua_pushnumber(L, info->mUnfinishedLevels10To19);
    lua_pushnumber(L, info->mStat5Levels20To29);
    lua_pushnumber(L, info->mFinishedLevels20To29);
    return 9;
}

int GetPlayerInformationReady(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    u32 player = (u32)lua_tonumber(L, 1) - 1;
    sNetPlayerInfo* info = gGame.mpSession->mpLobby->getPlayerInfo(player);
    lua_pushboolean(L, info->mValid);
    return 1;
}

// fixed numbers in this build
int GetMatchesStarted(lua_State* L) {
    scriptTrace(L, 1);
    lua_pushnumber(L, 99);
    return 1;
}

int GetMatchesFinished(lua_State* L) {
    scriptTrace(L, 1, 2);
    lua_pushnumber(L, 88);
    return 1;
}

int GetMatchesWon(lua_State* L) {
    scriptTrace(L, 1, 2);
    lua_pushnumber(L, 77);
    return 1;
}

int GetSkill(lua_State* L) {
    scriptTrace(L, 0);
    char text[16];
    sprintf(text, "%.1f", mpGetSkill());
    lua_pushstring(L, text);
    return 1;
}

int GetSkillUncertainty(lua_State* L) {
    scriptTrace(L, 0);
    char text[16];
    sprintf(text, "%.1f", mpGetSkillUncertainty());
    lua_pushstring(L, text);
    return 1;
}

// GetDistanceBetweenPlayers(a, b): between the players' units (the session's slot objects online); 0
// without both
int GetDistanceBetweenPlayers(lua_State* L) {
    cNetPlayerUnits* slots;
    int a;
    int b;
    scriptTrace(L, 2);
    checkNumber(L, 1);
    a = (int)lua_tonumber(L, 1);
    checkNumber(L, 2);
    b = (int)lua_tonumber(L, 2);
    f32 distance = 0.0f;
    cReflect* unitA = 0;
    cReflect* unitB = 0;
    if (gGame.mIsNetworkGame) {
        slots = gGame.mpSession->mpPlayerUnits;
        if (slots) {
            unitA = slots->getSlotObject(a);
            unitB = slots->getSlotObject(b);
        }
    } else {
        if (gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : a]) {
            unitA = static_cast<cReflect*>(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : a]->mpUnit);
        }
        if (gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : b]) {
            unitB = static_cast<cReflect*>(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : b]->mpUnit);
        }
    }
    if (unitA && unitB) {
        sVector4 offset =
            psSub3(static_cast<cWorldObject*>(unitA)->mPosition, static_cast<cWorldObject*>(unitB)->mPosition);
        distance = vecLength(&offset);
    }
    lua_pushnumber(L, distance);
    return 1;
}

// SetCameraEffectIntensity(intensity)
int SetCameraEffectIntensity(lua_State* L) {
    scriptTrace(L, 1, 1);
    gEffectManager->mCameraEffectIntensity = toFloat(L, 1);
    return 0;
}

// SetCameraEffectFadeIn(seconds)
int SetCameraEffectFadeIn(lua_State* L) {
    scriptTrace(L, 1, 1);
    f32 seconds = toFloat(L, 1);
    cEffectManager* effects = gEffectManager;
    effects->mCameraEffectFade = 1;
    effects->mCameraEffectFadeTime = seconds;
    effects->mCameraEffectFadeElapsed = 0.0f;
    return 0;
}

// SetCameraEffectFadeOut(seconds)
int SetCameraEffectFadeOut(lua_State* L) {
    scriptTrace(L, 1, 1);
    f32 seconds = toFloat(L, 1);
    cEffectManager* effects = gEffectManager;
    effects->mCameraEffectFade = -1;
    effects->mCameraEffectFadeTime = seconds;
    effects->mCameraEffectFadeElapsed = 0.0f;
    return 0;
}

// DeclareVictory(army): army 0 to 4 or 6
int DeclareVictory(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    int army = (int)lua_tonumber(L, 1);
    if (army != 0 && army != 1 && army != 2 && army != 3 && army != 4 && army != 6) {
        scriptError(L, "Invalid army ID passed to DeclareVictory");
    }
    armiesSetInvulnerable(1);
    cMissionEndMessage message(army, 0, 0);
    cPostMessageVisitor visitor(&message, false);
    visitListedObjects(&visitor);
    gGame.mVictoryArmy = army;
    return 0;
}

// VictoryDance(army[, characters only])
int VictoryDance(lua_State* L) {
    scriptTrace(L, 1, 2);
    checkNumber(L, 1);
    int army = (int)lua_tonumber(L, 1);
    if (army != 0 && army != 1 && army != 2 && army != 3 && army != 4 && army != 6) {
        scriptError(L, "Invalid army ID passed to VictoryDance");
    }
    bool charactersOnly = false;
    u32 args = lua_gettop(L);
    if (args == 2) {
        charactersOnly = toFlag(L, 2);
    }
    cMissionEndMessage message(army, 1, 0);
    cPostMessageVisitor visitor(&message, charactersOnly);
    visitListedObjects(&visitor);
    gGame.mVictoryDanceArmy = army;
    return 0;
}

// DefeatLament(army[, characters only])
int DefeatLament(lua_State* L) {
    scriptTrace(L, 1, 2);
    checkNumber(L, 1);
    int army = (int)lua_tonumber(L, 1);
    if (army != 0 && army != 1 && army != 2 && army != 3 && army != 4 && army != 6) {
        scriptError(L, "Invalid army ID passed to Defeatlament");
    }
    bool charactersOnly = false;
    u32 args = lua_gettop(L);
    if (args == 2) {
        charactersOnly = toFlag(L, 2);
    }
    cMissionEndMessage message(army, 0, 1);
    cPostMessageVisitor visitor(&message, charactersOnly);
    visitListedObjects(&visitor);
    gGame.mDefeatLamentArmy = army;
    return 0;
}

// ResetPathBlocking(object)
int ResetPathBlocking(lua_State* L) {
    scriptTrace(L, 1);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cWorldObject::sClass)) {
        pathWorldResetObjectBlocking(gGame.mpPathWorld, object);
    }
    return 0;
}

// SetPathReblocking(on)
int SetPathReblocking(lua_State* L) {
    gTileGrid->mPathReblocking = toBool(L, 1);
    return 0;
}

// DestroyableGetCurrentAnim(object): 0 for anything but a destroyable object or a building
int DestroyableGetCurrentAnim(lua_State* L) {
    scriptTrace(L, 1);
    cReflect* object = findObject(toObjectId(L, 1));
    int anim = 0;
    if (object && (object->isKindOf(&cDestroyableObject::sClass) || object->isKindOf(&cBuildingImp::sClass))) {
        cAnimatedModel* animator = static_cast<cWorldObject*>(object)->getModel()->getAnimatedModel();
        if (animator) {
            anim = animator->mAnimationState;
        }
    }
    lua_pushnumber(L, anim);
    return 1;
}

// DestroyablePlayAnim(object, anim[, next])
int DestroyablePlayAnim(lua_State* L) {
    scriptTrace(L, 2, 3);
    u32 args = lua_gettop(L);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && (object->isKindOf(&cDestroyableObject::sClass) || object->isKindOf(&cBuildingImp::sClass))) {
        cAnimatedModel* animator = static_cast<cWorldObject*>(object)->getModel()->getAnimatedModel();
        if (animator) {
            u32 anim = toUnsigned(L, 2);
            if (anim < animator->mpResource->mAnimationCount) {
                if (anim != animator->mAnimationState) {
                    animator->playAnimation(anim, 0.0f);
                }
                if (args > 2) {
                    u32 next = toUnsigned(L, 3);
                    if (next < animator->mpResource->mAnimationCount) {
                        animator->queueAnimation(next, 0.1f);
                    }
                }
            }
        }
    }
    return 0;
}

// SetTimer(seconds)
int SetTimer(lua_State* L) {
    scriptTrace(L, 1, 1);
#if BUILD_VERSION >= BW2_JP
    f32 seconds = toFloat(L, 1);
    if (seconds > 600.0f && gGame.mMissionId == 0x24) {
        seconds = 600.0f;           // JP: mission 0x24's timer is at most ten minutes
    }
    setTimer(seconds);
#else
    setTimer(toFloat(L, 1));
#endif
    return 1;
}

// starts the mission timer; on the network clock in a network game (as timerRemaining)
void setTimer(f32 seconds) {
    f32 now;
    if (gGame.mIsNetworkGame) {
        int ms;
        getTimeMs(&ms);
        now = 0.001f * ms;
    } else {
        now = gGameTime;
    }
    sTimerEnd = now + seconds;
}

// GetTimeLeft()
int GetTimeLeft(lua_State* L) {
    lua_pushnumber(L, timerRemaining(0));
    return 1;
}

// counts the characters of the player that are in play and not carried (or carried in a building)
void cPlayerTroopCountVisitor::visit(void* part) {
    cReflect* object = static_cast<cReflect*>(part);
    if (object->isKindOf(&cCharacter::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unit->State && unitIsActive(unit) && objectIsLive(unit)) {
            sScriptPlayerControllers* players = gPlayerControllers;
            if (unit->mOwnerArmy == players->mpPlayers[gGame.mIsNetworkGame ? 0 : mPlayer]->getArmy()) {
                if (findObject(unit->mContainerId)) {
                    if (findObject(unit->mContainerId)->isKindOf(&cBuildingImp::sClass)) {
                        mCount++;
                    }
                } else {
                    mCount++;
                }
            }
        }
    }
}

// CountRemainingPlayerTroops([player])
int CountRemainingPlayerTroops(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 0, 1);
    u32 player = 0;
    if (lua_gettop(L) > 0) {
        player = toInt(L, 1);
    }
    cPlayerTroopCountVisitor visitor(player);
    visitListedObjects(&visitor);
    lua_pushnumber(L, visitor.mCount);
    return 1;
}

// ShowTimer(show): nonzero shows it
int ShowTimer(lua_State* L) {
    scriptTrace(L, 1, 1);
    gShowTimer = (f32)toNumber(L, 1) != 0.0f;
    return 1;
}

// SetControllerIdleTimeout(seconds)
int SetControllerIdleTimeout(lua_State* L) {
    scriptTrace(L, 1, 1);
    gControllerTable.setIdleTimeout(toFloat(L, 1));
    return 0;
}

// The sound of the scripted speaker passed as argument idx.
inline void* speakerSound(lua_State* L, int idx) {
    return static_cast<cScriptedSound*>(findObject(toObjectId(L, idx)))->mSound;
}

// StoreSummaryMessage(text, style, speaker) or (player, text, style, speaker)
int StoreSummaryMessage(lua_State* L) {
    scriptTrace(L, 3, 4);
    if (lua_gettop(L) == 3) {
        u32 text = toUnsigned(L, 1);
        u32 count = gMissionData->getTextCount();
        u32 message = count + text;
        checkNumber(L, 2);
        u32 style = (u32)lua_tonumber(L, 2);
        void* emitter = speakerSound(L, 3);
        if (hudGetByPlayerIndex(0)) {
            hudMenuForwardMessagePage(hudGetByPlayerIndex(0), message, style, emitter, 0);
        }
    } else if (lua_gettop(L) == 4) {
        u32 player = toInt(L, 1);
        u32 text = toUnsigned(L, 2);
        u32 count = gMissionData->getTextCount();
        u32 message = count + text;
        checkNumber(L, 3);
        u32 style = (u32)lua_tonumber(L, 3);
        void* emitter = speakerSound(L, 4);
        if (gGame.mIsNetworkGame) {
            if (player == gGame.mpSession->getLocalPlayer()) {
                hudMenuForwardMessagePage(hudGetByPlayerIndex(0), message, style, emitter, 0);
            }
        } else if (hudGetByPlayerIndex(player)) {
            hudMenuForwardMessagePage(hudGetByPlayerIndex(player), message, style, emitter, 0);
        }
    }
    return 0;
}

// SetUnitAllegiance(unit, army)
int SetUnitAllegiance(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    int army = armyFromMask(toUnsigned(L, 2));
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit) {
        unitSetArmy(unit, army);
    }
    return 0;
}

// SetTickScriptWhenDead(unit[, on]): on by default
int SetTickScriptWhenDead(lua_State* L) {
    scriptTrace(L, 1, 2);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        return 0;
    }
    if (unit) {
        if (lua_gettop(L) > 1) {
            unit->mTickScriptWhenDead = toBool(L, 2);
        } else {
            unit->mTickScriptWhenDead = true;
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetTickScriptWhenDespawned(unit[, on]): on by default
int SetTickScriptWhenDespawned(lua_State* L) {
    scriptTrace(L, 1, 2);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        return 0;
    }
    if (unit) {
        if (lua_gettop(L) > 1) {
            unit->mTickScriptWhenDespawned = toBool(L, 2);
        } else {
            unit->mTickScriptWhenDespawned = true;
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetInstallationOwner(installation, army): army 0 to 6
int SetInstallationOwner(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cStrategicInstallation::sClass)) {
        cStrategicInstallation* installation = static_cast<cStrategicInstallation*>(findObject(id));
        int army = toInt(L, 2);
        if (army >= 0 && army < 7) {
            installationSetOwner(installation, army, 1);
        }
    } else {
        scriptError(L, "Non-strategic installation passed into func_SetInstallationOwner");
    }
    return 0;
}

// GetInstallationOwner(installation)
int GetInstallationOwner(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cStrategicInstallation::sClass)) {
        lua_pushnumber(L, static_cast<cStrategicInstallation*>(findObject(id))->mOwner);
    } else {
        scriptError(L, "Non-strategic installation passed into func_getInstallationOwner");
    }
    return 1;
}

// Brace(troop)
int Brace(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cTroop::sClass)) {
            cTroop* troop = static_cast<cTroop*>(object);
            if (troop->mRemote) {
                return 0;
            }
            cBraceOrderMessage order;
            postOrder(troop, &order, gBraceOrderMessageTypeIdGuard, gBraceOrderMessageTypeId);
        } else {
            scriptError(L, "Brace only supports Troops");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// Cower(troop)
int Cower(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cTroop::sClass)) {
            cTroop* troop = static_cast<cTroop*>(object);
            if (troop->mRemote) {
                return 0;
            }
            cCowerOrderMessage order;
            postOrder(troop, &order, gCowerOrderMessageTypeIdGuard, gCowerOrderMessageTypeId);
        } else {
            scriptError(L, "Cower only supports Troops");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetIdle(unit, idle)
int SetIdle(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                return 0;
            }
            if (toBool(L, 2)) {
                cIdleOrderMessage order;
                order.mFlag12 = 1;
                postOrder(unit, &order, gIdleOrderMessageTypeIdGuard, gIdleOrderMessageTypeId);
            } else {
                cGuardPositionOrderMessage order;
                order.mFlag12 = 1;
                postOrder(unit, &order, gGuardPositionOrderMessageTypeIdGuard, gGuardPositionOrderMessageTypeId);
            }
        } else {
            scriptError(L, "SetIdle - object is not a unit");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// ForceUnitTransfer(player, unit[, option[, option2]]): the player's unit hands over to the unit
// The returned id goes to findObject as is and is compared signed
int ForceUnitTransfer(lua_State* L) {
    scriptTrace(L, 2, 4);
    u32 args = lua_gettop(L);
    int player = toInt(L, 1);
    if (player >= 4) {
        return 0;
    }
    cObjectIdRef commanded = playerGetCommandedUnitId(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player]);
    cUnit* current = static_cast<cUnit*>(findObject(*(cObjectId*)&commanded));
    if (!current || !current->isKindOf(&cUnit::sClass)) {
        return 0;
    }
    cObjectId id = toObjectId(L, 2);
    if ((s32)commanded.mValue == (s32)id.mValue) {
        return 0;
    }
    if (!current->mbTransferAllowed) {
        return 0;
    }
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit) {
        if (unit->isKindOf(&cUnit::sClass)) {
            if (unit->mRemote) {
                return 0;
            }
            const char* reason = 0;
            if (unitCanTransferToArmy(unit, current->mOwnerArmy, &reason)) {
                int flags = 1;
                if (args > 2 && toFlag(L, 3)) {
                    flags |= 0x14;
                }
                if (args > 3 && toFlag(L, 4)) {
                    flags |= 0x10;
                }
                unitTransferPlayer(current, unit, 0, 0, flags);
                if (unit->mpPlayer) {
                    unit->mpPlayer->mAllUnitsDead = false;
                }
            } else if (reason) {
                scriptError(L, "ForceUnitTransfer - can't currently transfer to target unit, reason: %s", reason);
            } else {
                scriptError(L, "ForceUnitTransfer - can't currently transfer to target unit, Not sure why");
            }
        } else {
            scriptError(L, "ForceUnitTransfer - can only transfer to units");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetUnitInvulnerable(unit or destroyable, on)
int SetUnitInvulnerable(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            static_cast<cUnit*>(object)->mInvulnerable = toBool(L, 2);
        } else if (object->isKindOf(&cDestroyableObject::sClass)) {
            destroyableSetInvulnerable(static_cast<cDestroyableObject*>(object), toBool(L, 2));
        } else {
            scriptError(L, "MakeUnitInvulnerable - object is not a unit or a Destroyable");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// ActivateArmyEffect(destroyable, army): army 0 to 6
int ActivateArmyEffect(lua_State* L) {
    scriptTrace(L, 2);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cDestroyableObject::sClass)) {
        int army = toInt(L, 2);
        if (army >= 0 && army < 7) {
            destroyableStartArmyEffect(static_cast<cDestroyableObject*>(object), army);
        }
    }
    return 0;
}

// DectivateArmyEffect(destroyable)
int DectivateArmyEffect(lua_State* L) {
    scriptTrace(L, 1);
    cReflect* object = findObject(toObjectId(L, 1));
    if (object && object->isKindOf(&cDestroyableObject::sClass)) {
        destroyableStopArmyEffect(static_cast<cDestroyableObject*>(object));
    }
    return 0;
}

// SetTutorialBButtonState(on, x, y)
int SetTutorialBButtonState(lua_State* L) {
    cHUD* hud;
    bool on;
    scriptTrace(L, 3);
    hud = hudGetByPlayerIndex(0);
    on = lua_toboolean(L, 1) != 0;
    sVec2 position;
    position.x = toFloat(L, 2);
    position.y = toFloat(L, 3);
    hudSetTutorialBButtonState(hud, on, position);
    return 0;
}

// SetFunctionIndicatorState(on)
int SetFunctionIndicatorState(lua_State* L) {
    scriptTrace(L, 1);
    cHUD* hud = hudGetByPlayerIndex(0);
    hudSetTargetPromptEnabled(hud, toBool(L, 1));
    return 0;
}

// SetFunctionIndicatorMode(mode): the mode is read and dropped in this build
int SetFunctionIndicatorMode(lua_State* L) {
    scriptTrace(L, 1);
    hudGetByPlayerIndex(0);
    toInt(L, 1);
    return 0;
}

// SetFunctionIndicatorAction(action)
int SetFunctionIndicatorAction(lua_State* L) {
    scriptTrace(L, 1);
    cHUD* hud = hudGetByPlayerIndex(0);
    hudSetTargetPromptMode(hud, toUnsigned(L, 1));
    return 0;
}

// SetFunctionIndicatorPosition(x, y): both are read and dropped in this build
int SetFunctionIndicatorPosition(lua_State* L) {
    scriptTrace(L, 2);
    hudGetByPlayerIndex(0);
    toFloat(L, 1);
    toFloat(L, 2);
    return 0;
}

// SetupPauseTutorialStack(a, b, c[, object]): player 0's HUD
int SetupPauseTutorialStack(lua_State* L) {
    cHUD* hud;
    bool a;
    u32 b;
    bool c;
    hud = hudGetByPlayerIndex(0);
    scriptTrace(L, 3, 4);
    u32 args = lua_gettop(L);
    a = lua_toboolean(L, 1) != 0;
    checkNumber(L, 2);
    b = (int)lua_tonumber(L, 2);
    c = lua_toboolean(L, 3) != 0;
    s32 objectId = gNoObject[0];
    if (args > 3) {
        objectId = toInt(L, 4);
    }
    cObjectId object;
    object.mValue = objectId;
    hudSetupPauseTutorialStack(hud, a, b, c, &object);
    return 0;
}

// RenderOptionalHUDComponent(player, on): in a network game only for the local player (its HUD is 0)
int RenderOptionalHUDComponent(lua_State* L) {
    scriptTrace(L, 2);
    u32 player = toInt(L, 1);
    bool on = toBool(L, 2);
    if (gGame.mIsNetworkGame) {
        if (player == gGame.mpSession->getLocalPlayer()) {
            player = 0;
        } else {
            return 0;
        }
    }
    hudGetByPlayerIndex(player)->mRenderOptional = on;
    return 0;
}

// SetRenderHUDComponent(player, component, on): in a network game only for the local player
int SetRenderHUDComponent(lua_State* L) {
    u32 player;
    u32 component;
    bool on;
    scriptTrace(L, 3);
    checkNumber(L, 1);
    player = (int)lua_tonumber(L, 1);
    checkNumber(L, 2);
    component = (int)lua_tonumber(L, 2);
    on = lua_toboolean(L, 3) != 0;
    if (gGame.mIsNetworkGame) {
        if (player == gGame.mpSession->getLocalPlayer()) {
            player = 0;
        } else {
            return 0;
        }
    }
    hudSetComponentRenderEnabled(hudGetByPlayerIndex(player), component, on);
    return 0;
}

// SetEnableGuardMode(player, on)
int SetEnableGuardMode(lua_State* L) {
    scriptTrace(L, 2);
    u32 player = toInt(L, 1);
    bool on = toBool(L, 2);
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        view->mGuardModeEnabled = on;
    }
    return 0;
}

// commandCheck's host-only message (dead, see sUnitTypeNames)
const char* sHostOnlyMessage[] = { "This script command can only be used on the host machine" };

// empty in this build; 24 bindings call it first
static void commandCheck(lua_State* L) {
}

// in a network game, only the machine with authority over an army may command it
static void checkArmyAuthority(lua_State* L, int army) {
    if (gGame.mIsNetworkGame && army != playerGetArmy(gGame.mpSession->getLocalPlayer())) {
        if (!gLevelSettings->mHostAuthority[army] || !gGame.isLocalPlayerFirst()) {
            scriptError(L, "This script command can only be used on the machine that has authority over the army in quesiton");
        }
    }
}

// in a network game, only the machine with authority over a unit may command it
static void checkUnitAuthority(lua_State* L, cUnit* unit) {
    if (gGame.mIsNetworkGame && unit->mRemote) {
        scriptError(L, "This script command can only be used on the machine that has authority over the unit in quesiton");
    }
}

// in a network game, only the player's own machine may use the command
static void checkPlayerAuthority(lua_State* L, u32 player) {
    if (gGame.mIsNetworkGame && player != gGame.mpSession->getLocalPlayer()) {
        scriptError(L, "This script command can only be used on the machine that belongs to the player in quesiton");
    }
}

// SetViewDistanceAdjustment(distance, divisor)
int SetViewDistanceAdjustment(lua_State* L) {
    scriptTrace(L, 2);
    int distance = toInt(L, 1);
    int divisor = toInt(L, 2);
    if (gRenderParams) {
        cRenderParams* params = (cRenderParams*)gRenderParams;
        renderParamsSetViewDistance(params, (f32)distance, 1.0f / (f32)divisor);
    }
    return 0;
}

// SetRenderParamTintBlendFactor(factor)
int SetRenderParamTintBlendFactor(lua_State* L) {
    scriptTrace(L, 1);
    f32 factor = toFloat(L, 1);
    if (gRenderParams) {
        gRenderParams->mTintBlendFactor = factor;
    }
    return 0;
}

// SetReflectionRenderObjects(on)
int SetReflectionRenderObjects(lua_State* L) {
    scriptTrace(L, 1);
    bool on = toBool(L, 1);
    u32 flags = gRenderFlags;
    if (on == true) {
        flags |= 0x8000;
    } else {
        flags &= ~0x8000;
    }
    gRenderFlags = flags;
    return 0;
}

// SetWaterRenderEnable(on)
int SetWaterRenderEnable(lua_State* L) {
    scriptTrace(L, 1);
    gWorldInstance->mWaterRender = toBool(L, 1);
    return 0;
}

// SetWRTerrainDistanceScaler(scale): a water reflection distance scale, in [0.1, 1]
int SetWRTerrainDistanceScaler(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    f32 scale = lua_tonumber(L, 1);
    if (scale < 0.1) {
        scale = 0.1f;
    }
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    gWorldInstance->mReflectionScale[0] = scale;
    return 0;
}

// SetWRObjectDistanceScaler(scale)
int SetWRObjectDistanceScaler(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    f32 scale = lua_tonumber(L, 1);
    if (scale < 0.1) {
        scale = 0.1f;
    }
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    gWorldInstance->mReflectionScale[1] = scale;
    return 0;
}

// SetWRUnitDistanceScaler(scale)
int SetWRUnitDistanceScaler(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    f32 scale = lua_tonumber(L, 1);
    if (scale < 0.1) {
        scale = 0.1f;
    }
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    gWorldInstance->mReflectionScale[2] = scale;
    return 0;
}

// SetWREffectDistanceScaler(scale)
int SetWREffectDistanceScaler(lua_State* L) {
    scriptTrace(L, 1);
    checkNumber(L, 1);
    f32 scale = lua_tonumber(L, 1);
    if (scale < 0.1) {
        scale = 0.1f;
    }
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    gWorldInstance->mReflectionScale[3] = scale;
    return 0;
}

// TriggerFrameSave()
int TriggerFrameSave(lua_State* L) {
    scriptTrace(L, 0);
    gFrameSaveWanted = true;
    return 0;
}

// table[key] = value, the table at stack index table
static void setTableNumber(lua_State* L, lua_Number value, int key, int table) {
    lua_pushnumber(L, key);
    if (table < 0) {
        table--;
    }
    lua_pushnumber(L, value);
    if (table < 0) {
        table--;
    }
    lua_settable(L, table);
}

// table[key] = value, for the table at stack index table
static void setFieldNumber(lua_State* L, const char* key, lua_Number value, int table) {
    lua_pushstring(L, key);
    if (table < 0) {
        table--;
    }
    lua_pushnumber(L, value);
    if (table < 0) {
        table--;
    }
    lua_settable(L, table);
}

// table[key], for the table at stack index table
static lua_Number getTableNumber(lua_State* L, int key, int table) {
    lua_pushnumber(L, key);
    if (table < 0) {
        table--;
    }
    lua_gettable(L, table);
    lua_Number value = lua_tonumber(L, -1);
    lua_settop(L, -2);
    return value;
}

// writes the colour into the table argument (1-4: red, green, blue, alpha)
static void colourToTable(lua_State* L, const sU8Color* colour) {
    setTableNumber(L, colour->r, 1, 1);
    setTableNumber(L, colour->g, 2, 1);
    setTableNumber(L, colour->b, 3, 1);
    setTableNumber(L, colour->a, 4, 1);
}

// reads a colour from the table argument
static void colourFromTable(lua_State* L, sU8Color* colour) {
    colour->r = (int)getTableNumber(L, 1, 1);
    colour->g = (int)getTableNumber(L, 2, 1);
    colour->b = (int)getTableNumber(L, 3, 1);
    colour->a = (int)getTableNumber(L, 4, 1);
}

// writes a direction into the table argument as 1: pitch and 2: heading, in degrees
static void directionToTable(lua_State* L, const sVector4* direction) {
    sVector4 unit = *direction;
    normalizeRowKeepNewton(&unit.x);
    f32 pitch = asin(-unit.y);
    f32 scale = 1.0f / (f32)cos(pitch);
    f32 z = unit.z * scale;
    f32 x = unit.x * scale;
    f32 heading = atan2(x, z);
    setTableNumber(L, GAME_RAD_TO_DEG * pitch, 1, 1);
    setTableNumber(L, GAME_RAD_TO_DEG * heading, 2, 1);
}

// reads a direction from the table argument (1: pitch and 2: heading, in degrees)
static void directionFromTable(lua_State* L, sVector4* direction) {
    f32 cosPitch;
    f32 pitch = getTableNumber(L, 1, 1) * GAME_DEG_TO_RAD;
    f32 heading = getTableNumber(L, 2, 1) * GAME_DEG_TO_RAD;
    cosPitch = cos(-pitch);
    f32 sinHeading = (f32)sin(heading);
    direction->x = sinHeading * cosPitch;
    direction->y = sin(-pitch);
    cosPitch = cos(-pitch);
    f32 cosHeading = (f32)cos(heading);
    direction->z = cosHeading * cosPitch;
    direction->w = 0.0f;
    normalizeRowKeepNewton(&direction->x);
}

// GetSunAmbientColour(table)
int GetSunAmbientColour(lua_State* L) {
    scriptTrace(L, 1);
    colourToTable(L, &gRenderParams->mSunAmbient);
    return 0;
}

// SetSunAmbientColour(table)
int SetSunAmbientColour(lua_State* L) {
    scriptTrace(L, 1);
    sU8Color colour;
    colourFromTable(L, &colour);
    gRenderParams->mSunAmbient = colour;
    return 0;
}

// GetSunDirectionalColour(table)
int GetSunDirectionalColour(lua_State* L) {
    scriptTrace(L, 1);
    colourToTable(L, &gRenderParams->mSunDirectional);
    return 0;
}

// SetSunDirectionalColour(table)
int SetSunDirectionalColour(lua_State* L) {
    scriptTrace(L, 1);
    sU8Color colour;
    colourFromTable(L, &colour);
    gRenderParams->mSunDirectional = colour;
    return 0;
}

// GetAntiSunDirectionalColour(table)
int GetAntiSunDirectionalColour(lua_State* L) {
    scriptTrace(L, 1);
    colourToTable(L, &gRenderParams->mAntiSunDirectional);
    return 0;
}

// SetAntiSunDirectionalColour(table)
int SetAntiSunDirectionalColour(lua_State* L) {
    scriptTrace(L, 1);
    sU8Color colour;
    colourFromTable(L, &colour);
    gRenderParams->mAntiSunDirectional = colour;
    return 0;
}

// GetSunDirection(table)
int GetSunDirection(lua_State* L) {
    scriptTrace(L, 1);
    directionToTable(L, &gRenderParams->mSunDirection);
    return 0;
}

// SetSunDirection(table)
int SetSunDirection(lua_State* L) {
    scriptTrace(L, 1);
    sVector4 direction;
    directionFromTable(L, &direction);
    psCopyVec4HiFirst(&gRenderParams->mSunDirection, &direction);
    return 0;
}

// GetAntiSunDirection(table)
int GetAntiSunDirection(lua_State* L) {
    scriptTrace(L, 1);
    directionToTable(L, &gRenderParams->mAntiSunDirection);
    return 0;
}

// SetAntiSunDirection(table)
int SetAntiSunDirection(lua_State* L) {
    scriptTrace(L, 1);
    sVector4 direction;
    directionFromTable(L, &direction);
    psCopyVec4HiFirst(&gRenderParams->mAntiSunDirection, &direction);
    return 0;
}

// reads a matrix row from a table (1 to 4)
static void rowFromTable(lua_State* L, f32* row, int table) {
    row[0] = getTableNumber(L, 1, table);
    row[1] = getTableNumber(L, 2, table);
    row[2] = getTableNumber(L, 3, table);
    row[3] = getTableNumber(L, 4, table);
}

// writes a matrix row into a table (1 to 4)
static void rowToTable(lua_State* L, f32* row, int table) {
    setTableNumber(L, row[0], 1, table);
    setTableNumber(L, row[1], 2, table);
    setTableNumber(L, row[2], 3, table);
    setTableNumber(L, row[3], 4, table);
}

// reads a matrix from a table of four row tables
static void matrixFromTable(lua_State* L, cMatrix4x4* matrix, int table) {
    lua_pushnumber(L, 1);
    lua_gettable(L, table);
    rowFromTable(L, matrix->m[0], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 2);
    lua_gettable(L, table);
    rowFromTable(L, matrix->m[1], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 3);
    lua_gettable(L, table);
    rowFromTable(L, matrix->m[2], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 4);
    lua_gettable(L, table);
    rowFromTable(L, matrix->m[3], -1);
    lua_pop(L, 1);
}

// writes a matrix into a table of four row tables
static void matrixToTable(lua_State* L, cMatrix4x4* matrix, int table) {
    lua_pushnumber(L, 1);
    lua_gettable(L, table);
    rowToTable(L, matrix->m[0], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 2);
    lua_gettable(L, table);
    rowToTable(L, matrix->m[1], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 3);
    lua_gettable(L, table);
    rowToTable(L, matrix->m[2], -1);
    lua_pop(L, 1);
    lua_pushnumber(L, 4);
    lua_gettable(L, table);
    rowToTable(L, matrix->m[3], -1);
    lua_pop(L, 1);
}

// MatrixMultiply(a, b, result): this build writes b (no product is computed)
int MatrixMultiply(lua_State* L) {
    scriptTrace(L, 3);
    cMatrix4x4 a = gIdentityMatrix;
    cMatrix4x4 b = gIdentityMatrix;
    cMatrix4x4 result = gIdentityMatrix;
    matrixFromTable(L, &a, 1);
    matrixFromTable(L, &b, 2);
    psCopyMtx44(&result, &b);
    matrixToTable(L, &result, 3);
    return 0;
}

// ToggleBlankPauseScreen(on)
int ToggleBlankPauseScreen(lua_State* L) {
    scriptTrace(L, 1);
    commandCheck(L);
    if (hudGetByPlayerIndex(0) && hudGetByPlayerIndex(0)->mpMenu) {
        sHUDMenu* menu = hudGetByPlayerIndex(0)->mpMenu;
        hudMenuSetBlank((cHUDPauseMenu*)menu, toBool(L, 1));
    }
    return 0;
}

// RotationToVector(x, y, z) in degrees: the vector (0, 0, -1) turned about x, then y, then z
int RotationToVector(lua_State* L) {
    f32 sine;
    f32 angle;
    f32 cosine;
    f32 y;
    f32 z;
    f32 x;
    scriptTrace(L, 3);
    checkNumber(L, 1);
    x = lua_tonumber(L, 1);
    checkNumber(L, 2);
    y = lua_tonumber(L, 2);
    checkNumber(L, 3);
    z = lua_tonumber(L, 3);
    cMatrix4x4 rotation = gIdentityMatrix;
    angle = GAME_DEG_TO_RAD * x;
    sine = sin(angle);
    cosine = cos(angle);
    psRotateXPairs(rotation, sine, cosine);
    angle = GAME_DEG_TO_RAD * y;
    sine = sin(angle);
    cosine = cos(angle);
    psRotateYPairs(rotation, sine, cosine);
    angle = GAME_DEG_TO_RAD * z;
    sine = sin(angle);
    cosine = cos(angle);
    psRotateZPairs(rotation, sine, cosine);
    sVector4 forward(0.0f, 0.0f, -1.0f, 0.0f);
    psXformPoint(&forward, &forward, &rotation);
    lua_pushnumber(L, forward.x);
    lua_pushnumber(L, forward.y);
    lua_pushnumber(L, forward.z);
    return 3;
}

// GlobeLatLonToOrientationMatrix(matrix, latitude, longitude): the globe's orientation for a point
// (degrees), into the matrix table
int GlobeLatLonToOrientationMatrix(lua_State* L) {
    scriptTrace(L, 3);
    f32 angle, sine, cosine;
    f32 latitude;
    f32 longitude;
    checkNumber(L, 2);
    latitude = lua_tonumber(L, 2);
    checkNumber(L, 3);
    longitude = lua_tonumber(L, 3);
    cMatrix4x4 orientation = gIdentityMatrix;
    angle = GAME_DEG_TO_RAD * latitude;
    sine = sin(angle);
    cosine = cos(angle);
    psRotateXPairs(orientation, sine, cosine);
    angle = GAME_DEG_TO_RAD * (90.0f - longitude);
    sine = sin(angle);
    cosine = cos(angle);
    psRotateYPairs(orientation, sine, cosine);
    matrixToTable(L, &orientation, 1);
    return 0;
}

// The view the Globe functions work in (a copy kept by setGlobeView).
cFrustum gGlobeView;

// keeps a copy of the camera's view for the Globe functions (none without a camera)
void setGlobeView(const cViewer* camera) {
    if (camera) {
        sMatRows17* view = (sMatRows17*)&gGlobeView;
        sMatRow* d = view->a;
        const sMatRow* src;
        const sMatRows17* frustum = (const sMatRows17*)&camera->mFrustum;
        src = frustum->a;
        sMatRow* e = d + 8;
        do {
            psCopyVec4(d, src);
            d++;
            src++;
        } while (d < e);
        const sMatRow* src2 = frustum->b;
        sMatRow* d2 = view->b;
        sMatRow* e2 = d2 + 6;
        do {
            psCopyVec4(d2, src2);
            d2++;
            src2++;
        } while (d2 < e2);
        psCopyVec4(&view->c[0], &frustum->c[0]);
        psCopyVec4(&view->c[1], &frustum->c[1]);
        psCopyVec4(&view->c[2], &frustum->c[2]);
        sGlobeViewValid = true;
    } else {
        sGlobeViewValid = false;
    }
}

// an orientation looking along dir: y = the x axis crossed with dir (normalised), z = dir, x = y crossed
// with z (w of y), no translation.
void orientationFromDirection(cMatrix4x4* matrix, const sVector4* dir) {
    psCopyVec4(matrix->m[2], dir);
    sVector4 side(0.0f, -dir->z, dir->y, 0.0f);
    psCopyVec4(matrix->m[1], &side);
    normalizeRowKeepNewton(matrix->m[1]);
    const f32* y = matrix->m[1];
    sVector4 x;
    x.x = y[1] * dir->z - y[2] * dir->y;
    x.y = y[2] * dir->x - y[0] * dir->z;
    x.z = y[0] * dir->y - y[1] * dir->x;
    x.w = y[3];
    psCopyVec4(matrix->m[0], &x);
    sVector4 origin(0.0f, 0.0f, 0.0f, 1.0f);
    psCopyVec4(matrix->m[3], &origin);
}

// Scales a direction to length 1 (to 0 when shorter than 1e-6).
static inline void normalize(sVector3& v) {
    f32 length = fastSqrtAssigned(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}

// a centre's bounds on one axis
static inline f32 upperBound(const f32& centre, const f32& radius) {
    return centre + radius;
}

static inline f32 lowerBound(const f32& centre, const f32& radius) {
    return centre - radius;
}

// the first point where the segment ray[0] -> ray[1] enters the sphere (xyz centre, w radius); the origin when it
// misses or enters outside the segment
static inline bool segmentEntersSphere(const sVector4* ray, const sVector4& sphere, sVector4* hit) {
    if (!(ray[0].x > upperBound(sphere.x, sphere.w) && ray[1].x > upperBound(sphere.x, sphere.w)) &&
        !(ray[0].x < lowerBound(sphere.x, sphere.w) && ray[1].x < lowerBound(sphere.x, sphere.w)) &&
        !(ray[0].z > upperBound(sphere.z, sphere.w) && ray[1].z > upperBound(sphere.z, sphere.w)) &&
        !(ray[0].z < lowerBound(sphere.z, sphere.w) && ray[1].z < lowerBound(sphere.z, sphere.w)) &&
        !(ray[0].y > upperBound(sphere.y, sphere.w) && ray[1].y > upperBound(sphere.y, sphere.w)) &&
        !(ray[0].y < lowerBound(sphere.y, sphere.w) && ray[1].y < lowerBound(sphere.y, sphere.w))) {
        sVector4 dir = psSub3(ray[1], ray[0]);
        sVector4 offset = psSub3(ray[0], sphere);
        f32 length = vecLength(&dir);
        if (length != 0.0f) {
            if (length > 1e-6f) {
                f32 scale = 1.0f / length;
                dir.x *= scale;
                dir.y *= scale;
                dir.z *= scale;
            } else {
                dir.x = dir.y = dir.z = 0.0f;
            }
        }
        f32 b = 2.0f * (dir.x * offset.x + dir.y * offset.y + dir.z * offset.z);
        f32 c = (offset.x * offset.x + offset.y * offset.y + offset.z * offset.z) - sphere.w * sphere.w;
        f32 discriminant = b * b - 4.0f * c;
        if (discriminant >= 0.0f) {
            f32 root = psSqrtNewton(discriminant);
            f32 near = (-b - root) / 2.0f;
            f32 far = (root - b) / 2.0f;
            f32 t = -1.0f;
            if (near > 0.0f && near < length) {
                t = near;
            }
            if (far < near && far > 0.0f && far < length) {
                t = far;
            }
            if (t > 0.0f) {
                sVector4 point = psAdd3(ray[0], psScale4XyFirst(dir, t));
                psCopyVec4(hit, &point);
                return true;
            }
        }
    }
    psCopyVec4(hit, &gOrigin);
    return false;
}

// the x of a 4:3 layout on a wide screen (squeezed to 0.75 and centred; cSprite's squeezeX)
inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 squeeze = 0.75f;
        x = squeeze * x + offset;
    }
    return x;
}

// x as a fraction of range, kept in 0 .. limit
inline f32 fractionClamped(f32 x, f32 range, f32 limit) {
    x /= range;
    return clampInPlace(x, 0.0f, limit);
}

// CalcGlobeInterection(x, y, centre x, y, z, radius): the unit vector from the point under the screen
// position (640x480 units) where the view's ray enters the globe to its centre; (0, 0, 0) without a view or a hit
int CalcGlobeInterection(lua_State* L) {
    scriptTrace(L, 6);
    sVec2 screen;
    sVector4 ray[2];
    sVector4 sphere;
    sVector4 hit;
    sVector4 limit;
    screen.x = squeezeX(toNumber(L, 1));
    screen.y = toFloat(L, 2) / 480.0f;
    limit.z = 1.0f;
    screen.x = fractionClamped(screen.x, 640.0f, limit.z);
    sVector3 normal = { 0.0f, 0.0f, 0.0f };
    if (sGlobeViewValid) {
        frustumMakeRayFromScreenPoint(&gGlobeView, &screen, ray);
        sphere.x = toFloat(L, 3);
        sphere.y = toFloat(L, 4);
        sphere.z = toFloat(L, 5);
        sphere.w = toFloat(L, 6);
        bool inside = segmentEntersSphere(ray, sphere, &hit);
        if (inside == true) {
            normal.x = sphere.x - hit.x;
            normal.y = sphere.y - hit.y;
            normal.z = sphere.z - hit.z;
            normalize(normal);
        }
    }
    lua_pushnumber(L, normal.x);
    lua_pushnumber(L, normal.y);
    lua_pushnumber(L, normal.z);
    return 3;
}

// Writes the transpose of a matrix, element by element.
static inline void transpose(cMatrix4x4& out, const cMatrix4x4& in) {
    out.m[0][0] = in.m[0][0];
    out.m[0][1] = in.m[1][0];
    out.m[0][2] = in.m[2][0];
    out.m[0][3] = in.m[3][0];
    out.m[1][0] = in.m[0][1];
    out.m[1][1] = in.m[1][1];
    out.m[1][2] = in.m[2][1];
    out.m[1][3] = in.m[3][1];
    out.m[2][0] = in.m[0][2];
    out.m[2][1] = in.m[1][2];
    out.m[2][2] = in.m[2][2];
    out.m[2][3] = in.m[3][2];
    out.m[3][0] = in.m[0][3];
    out.m[3][1] = in.m[1][3];
    out.m[3][2] = in.m[2][3];
    out.m[3][3] = in.m[3][3];
}

// A matrix row as a vector.
static inline sVector4* rowOf(cMatrix4x4& m, int row) {
    return reinterpret_cast<sVector4*>(m.m[row]);
}

// Room for a vector the out-of-line constructor fills (no constructor of its own)
struct sVecRoom {
    sVecRoom() {}
    f32 mWords[4];
};

// vec4Make returns its this, which the copy reads
static inline const sVector4& makeIn(f32 x, f32 y, f32 z, f32 w, const sVecRoom& room = sVecRoom()) {
    return *((sVector4* (*)(const sVecRoom*, f32, f32, f32, f32))vec4Make)(&room, x, y, z, w);
}

// The rotation about y by (cosYaw, sinYaw) after the one about x by (cosPitch, sinPitch); the last row is set apart.
static inline void setYawPitch(cMatrix4x4& m, f32 cosYaw, f32 sinYaw, f32 cosPitch, f32 sinPitch) {
    sVecRoom room2, room1, room0;
    assignVector(rowOf(m, 0), makeIn(cosYaw, sinPitch * sinYaw, -cosPitch * sinYaw, 0.0f, room0));
    assignVector(rowOf(m, 1), makeIn(0.0f, cosPitch, sinPitch, 0.0f, room1));
    assignVector(rowOf(m, 2), makeIn(sinYaw, -sinPitch * cosYaw, cosPitch * cosYaw, 0.0f, room2));
}

// The squared distance from target of the orientation's z row turned by the rotation (into turned, the difference
// into miss).
static inline f32 turnError(cMatrix4x4& orientation, const cMatrix4x4& rotation, const sVector4& target, sVector4& turned,
                            sVector4& miss) {
    matrixTransformDirection(rowOf(orientation, 2), reinterpret_cast<const sMatrix*>(&rotation), &turned);
    assignVector(&miss, vec3Sub(target, turned));
    return vec3SquaredLength(&miss);
}

// Scales (c, s) to length 1 when longer, and sets clamped then.
static inline void clampUnit(f32& c, f32& s, bool& clamped) {
    if (s * s + c * c > 1.0f) {
        f32 length = mathSqrt(s * s + c * c);
        c /= length;
        clamped = true;
        s /= length;
    }
}

// GlobeSelectCalcTargetOrientation(orientation, x, y, z, current, maxPitch): the yaw and pitch rotation that
// turns the orientation's z row onto (x, y, z). Each angle solves a cos + b sin = c (two roots, or the current
// matrix's angle when degenerate); the pitch stays within maxPitch degrees. Of the four root pairs, the closest to the
// target with a pitch cosine >= 0 goes into table 5 (the closest other one when that misses by 0.05 or more). Returns
// the pitch and the heading in degrees and 1 when a value had to be clamped.
int GlobeSelectCalcTargetOrientation(lua_State* L) {
    f32 forwardZ;
    scriptTrace(L, 6);
    f32 cosPitch;
    f32 cosYaw;
    f32 sinYaw;
    cMatrix4x4 orientation;
    matrixCopyByFloats(&orientation, &gIdentityMatrix);
    matrixFromTable(L, &orientation, 1);
    sVector4 target = vec4Make(toNumber(L, 2), toNumber(L, 3), toNumber(L, 4), 0.0f);
    cMatrix4x4 current;
    __ct__10cMatrix4x4Fv(&current);
    matrixFromTable(L, &current, 5);
    f32 maxPitch = GAME_DEG_TO_RAD * toFloat(L, 6);
    cMatrix4x4 currentT;
    __ct__10cMatrix4x4Fv(&currentT);
    matrixTranspose(&currentT, &current);
    cMatrix4x4 best;
    __ct__10cMatrix4x4Fv(&best);

    f32 cosPitch2 = 0.0f;
    f32 cosYaw2 = 0.0f;
    f32 sinPitch2 = 0.0f;
    f32 sinYaw2 = 0.0f;
    f32 forwardX, forwardY;
    forwardX = orientation.m[2][0];
    forwardY = orientation.m[2][1];
    forwardZ = orientation.m[2][2];
    f32 targetX = target.x;
    f32 targetY = target.y;
    f32 targetZ = target.z;
    f32 bestCosYaw, bestSinYaw;
    f32 a2;
    f32 sinPitch;
    bool clamped = false;
    bool onePitch;
    bool oneYaw;

    // yaw: forward.x cos + forward.z sin = target.x; pitch: target.y cos + target.z sin = forward.y
    f32 a = forwardX * forwardX + forwardZ * forwardZ;
    a2 = targetY * targetY + targetZ * targetZ;
    f32 b = -2.0f * forwardX * targetX;
    f32 b2 = -2.0f * targetY * forwardY;
    f32 c = -forwardZ * forwardZ + targetX * targetX;
    f32 c2 = -targetZ * targetZ + forwardY * forwardY;
    if (a < 0.00001) {
        cosYaw = current.m[0][0];
        oneYaw = true;
        sinYaw = current.m[2][0];
    } else {
        f32 bScaled = b * (1.0f / a);
        c = c * (1.0f / a);
        f32 d = 0.25f * (bScaled * bScaled) - c;
        if (d <= 0.0f) {
            if (d < -0.01) {
                clamped = true;
            }
            oneYaw = true;
            cosYaw = 0.5f * -bScaled;
            sinYaw = (targetX - forwardX * cosYaw) / forwardZ;
        } else {
            f32 root = mathSqrt(d);
            cosYaw = 0.5f * -bScaled + root;
            cosYaw2 = 0.5f * -bScaled - root;
            if (mathAbs(forwardZ) < 1e-10f) {
                if (cosYaw > 1.0f) {
                    cosYaw2 = mathClamp(cosYaw2, -1.0f, 1.0f);
                    cosYaw = cosYaw2;
                    sinYaw = mathSqrt(1.0f - cosYaw2 * cosYaw2);
                    sinYaw2 = -sinYaw;
                } else if (cosYaw2 > 1.0f) {
                    cosYaw2 = cosYaw;
                    sinYaw = mathSqrt(1.0f - cosYaw * cosYaw);
                    sinYaw2 = -sinYaw;
                } else {
                    cosYaw2 = targetX / forwardX;
                    cosYaw = cosYaw2;
                    if (__fpclassifyf(cosYaw2) == FP_NAN || __fpclassifyf(cosYaw) == FP_INFINITE) {
                        cosYaw2 = cosYaw2 >= 0.0f ? 1.0f : -1.0f;
                        cosYaw = cosYaw2;
                    }
                    sinYaw = mathSqrt(1.0f - cosYaw * cosYaw);
                    sinYaw2 = -sinYaw;
                }
            } else {
                sinYaw = (targetX - forwardX * cosYaw) / forwardZ;
                sinYaw2 = (targetX - forwardX * cosYaw2) / forwardZ;
            }
            if (sinYaw2 < -1.0f || sinYaw2 > 1.0f || cosYaw2 < -1.0f || cosYaw2 > 1.0f) {
                oneYaw = true;
                if (sinYaw < -1.0f) {
                    sinYaw = -1.0f;
                    cosYaw = 0.0f;
                } else if (sinYaw > 1.0f) {
                    sinYaw = 1.0f;
                    cosYaw = 0.0f;
                } else if (cosYaw < -1.0f) {
                    cosYaw = -1.0f;
                    sinYaw = 0.0f;
                } else if (cosYaw > 1.0f) {
                    cosYaw = 1.0f;
                    sinYaw = 0.0f;
                }
            } else if (sinYaw < -1.0f || sinYaw > 1.0f || cosYaw < -1.0f || cosYaw > 1.0f) {
                sinYaw = sinYaw2;
                oneYaw = true;
                cosYaw = cosYaw2;
            } else {
                oneYaw = false;
            }
        }
    }

    // pitch
    if (a2 < 0.00001) {
        cosPitch = current.m[1][1];
        onePitch = true;
        sinPitch = current.m[1][2];
    } else {
        b2 *= 1.0f / a2;
        c2 = c2 * (1.0f / a2);
        f32 d = 0.25f * (b2 * b2) - c2;
        if (d <= 0.0f) {
            if (d < -0.01) {
                clamped = true;
            }
            onePitch = true;
            cosPitch = 0.5f * -b2;
            sinPitch = (forwardY - targetY * cosPitch) / targetZ;
        } else {
            f32 root = mathSqrt(d);
            cosPitch = 0.5f * -b2 + root;
            cosPitch2 = 0.5f * -b2 - root;
            if (mathAbs(targetZ) < 1e-10f) {
                if (cosPitch > 1.0f) {
                    cosPitch = cosPitch2;
                    sinPitch = mathSqrt(1.0f - cosPitch2 * cosPitch2);
                    sinPitch2 = -sinPitch;
                } else if (cosPitch2 > 1.0f) {
                    cosPitch2 = cosPitch;
                    sinPitch = mathSqrt(1.0f - cosPitch * cosPitch);
                    sinPitch2 = -sinPitch;
                } else {
                    cosPitch2 = -forwardY / targetY;
                    cosPitch = cosPitch2;
                    if (__fpclassifyf(cosPitch2) == FP_NAN || __fpclassifyf(cosPitch) == FP_INFINITE) {
                        cosPitch2 = cosPitch2 >= 0.0f ? 1.0f : -1.0f;
                        cosPitch = cosPitch2;
                    }
                    sinPitch = mathSqrt(1.0f - cosPitch * cosPitch);
                    sinPitch2 = -sinPitch;
                }
            } else {
                sinPitch = (forwardY - targetY * cosPitch) / targetZ;
                sinPitch2 = (forwardY - targetY * cosPitch2) / targetZ;
            }
            if (sinPitch2 < -1.0f || sinPitch2 > 1.0f) {
                onePitch = true;
                if (sinPitch < -1.0f) {
                    sinPitch = -1.0f;
                    cosPitch = 0.0f;
                } else if (sinPitch > 1.0f) {
                    sinPitch = 1.0f;
                    cosPitch = 0.0f;
                }
            } else if (sinPitch < -1.0f || sinPitch > 1.0f) {
                sinPitch = sinPitch2;
                onePitch = true;
                cosPitch = cosPitch2;
            } else {
                onePitch = false;
            }
        }
    }

    cMatrix4x4 rotation;
    __ct__10cMatrix4x4Fv(&rotation);
    cMatrix4x4 other;
    __ct__10cMatrix4x4Fv(&other);
    assignVector(rowOf(rotation, 3), makeIn(0.0f, 0.0f, 0.0f, 1.0f));
    sVector4 turned;
    __ct__8sVector4Fv(&turned);
    sVector4 miss;
    __ct__8sVector4Fv(&miss);
    clampUnit(cosPitch, sinPitch, clamped);
    clampUnit(cosPitch2, sinPitch2, clamped);
    f32 cosMax = mathCosine(maxPitch);
    f32 sinMax = mathSine(maxPitch);
    if (cosPitch < cosMax) {
        clamped = true;
        cosPitch = cosMax;
        sinPitch = sinPitch >= 0.0f ? sinMax : -sinMax;
    }
    if (cosPitch2 < cosMax && !onePitch) {
        clamped = true;
        cosPitch2 = cosMax;
        sinPitch2 = sinPitch2 >= 0.0f ? sinMax : -sinMax;
    }
    clampUnit(cosYaw, sinYaw, clamped);
    clampUnit(cosYaw2, sinYaw2, clamped);

    setYawPitch(rotation, cosYaw, sinYaw, cosPitch, sinPitch);
    f32 bestError = turnError(orientation, rotation, target, turned, miss);
    matrixCopy(&best, &rotation);
    f32 otherError;
    bestCosYaw = cosYaw;
    bestSinYaw = sinYaw;
    otherError = 100.0f;
    if (cosPitch < 0.0f) {
        otherError = bestError;
        bestError = 100.0f;
        matrixCopy(&other, &best);
    }
    if (!oneYaw) {
        setYawPitch(rotation, cosYaw2, sinYaw2, cosPitch, sinPitch);
        f32 error = turnError(orientation, rotation, target, turned, miss);
        if (error < bestError && cosPitch >= 0.0f) {
            bestError = error;
            matrixCopy(&best, &rotation);
            bestCosYaw = cosYaw2;
            bestSinYaw = sinYaw2;
        } else if (error < otherError && cosPitch <= 0.0f) {
            otherError = error;
            matrixCopy(&other, &rotation);
        }
    }
    if (!onePitch) {
        setYawPitch(rotation, cosYaw, sinYaw, cosPitch2, sinPitch2);
        f32 error = turnError(orientation, rotation, target, turned, miss);
        if (error < bestError && cosPitch2 >= 0.0f) {
            bestError = error;
            matrixCopy(&best, &rotation);
            sinPitch = sinPitch2;
            bestCosYaw = cosYaw;
            bestSinYaw = sinYaw;
        } else if (error < otherError && cosPitch2 <= 0.0f) {
            otherError = error;
            matrixCopy(&other, &rotation);
        }
    }
    if (!onePitch && !oneYaw) {
        setYawPitch(rotation, cosYaw2, sinYaw2, cosPitch2, sinPitch2);
        f32 error = turnError(orientation, rotation, target, turned, miss);
        if (error < bestError && cosPitch2 >= 0.0f) {
            bestError = error;
            matrixCopy(&best, &rotation);
            sinPitch = sinPitch2;
            bestCosYaw = cosYaw2;
            bestSinYaw = sinYaw2;
        } else if (error < otherError && cosPitch2 <= 0.0f) {
            otherError = error;
            matrixCopy(&other, &rotation);
        }
    }
    if (bestError >= 0.05f && otherError < bestError) {
        matrixCopy(&best, &other);
    }
    matrixToTable(L, &best, 5);
    f32 pitch = GAME_RAD_TO_DEG * mathAsinFloat(sinPitch);
    f32 heading = GAME_RAD_TO_DEG * mathAtan2Float(bestCosYaw, bestSinYaw);
    lua_pushnumber(L, pitch);
    lua_pushnumber(L, heading);
    lua_pushnumber(L, clamped);
    return 3;
}

// GlobePickRegionFromMap(longitude, latitude): the region number (0-15) the "map_select" texture holds
// the point (latitude -1..1), 0 off the map, -1 without the texture
int GlobePickRegionFromMap(lua_State* L) {
    f32 longitude;
    f32 latitude;
    sTexture* map = textureFindByName("map_select");
    if (!map) {
        lua_pushnumber(L, -1.0);
        return 1;
    }
    scriptTrace(L, 2);
    checkNumber(L, 1);
    longitude = lua_tonumber(L, 1);
    checkNumber(L, 2);
    latitude = lua_tonumber(L, 2);
    if (latitude > 1.0f || latitude < -1.0f) {
        lua_pushnumber(L, 0.0);
        return 1;
    }
    longitude += gGlobeLongitudeOffset;
    int degrees = (int)longitude;
    degrees %= 360;
    if (degrees < 0) {
        degrees += 360;
    }
    u32 width = map->mWidth;
    u32 height = map->mHeight;
    int x = (f32)(degrees * width) / 360.0f;
    int y = 0.5f * (1.0f + latitude) * height;
    if (x < 0 || x >= width || y < 0 || y >= height) {
        lua_pushnumber(L, 0.0);
        return 1;
    }
    u8 region = *textureGetTexelAddress(map, x, y);
    if (textureGetBitsPerTexel(map) == 4) {
        if (x % 2 == 1) {
            region &= 0xF;
        } else {
            region >>= 4;
        }
    } else {
        region >>= 4;
    }
    lua_pushnumber(L, region);
    return 1;
}

// GlobeCalcClickedPos(x, y, z, orientation, location): the point turned by the inverse orientation, the
// location matrix looking along it (into the table), and its latitude and longitude (degrees)
int GlobeCalcClickedPos(lua_State* L) {
    scriptTrace(L, 5);
    sVector4 point((f32)toNumber(L, 1), (f32)toNumber(L, 2), (f32)toNumber(L, 3), 0.0f);
    cMatrix4x4 orientation = gIdentityMatrix;
    matrixFromTable(L, &orientation, 4);
    cMatrix4x4 inverse;
    transpose(inverse, orientation);
    psXformDirAzPtr(&point, &point, &inverse);
    cMatrix4x4 location;
    orientationFromDirection(&location, &point);
    matrixToTable(L, &location, 5);
    f32 latitude = GAME_RAD_TO_DEG * (f32)asin(location.m[2][1]);
    f32 x = location.m[2][0];
    f32 z = location.m[2][2];
    f32 longitude = GAME_RAD_TO_DEG * (f32)atan2(z, x);
    lua_pushnumber(L, latitude);
    lua_pushnumber(L, longitude);
    return 2;
}

// GlobeCalcLatLonFromLocationMtx(matrix): the latitude and longitude (degrees) the matrix's z row points
int GlobeCalcLatLonFromLocationMtx(lua_State* L) {
    cMatrix4x4 location = gIdentityMatrix;
    matrixFromTable(L, &location, 1);
    f32 latitude = -(GAME_RAD_TO_DEG * (f32)asin(location.m[2][1]));
    f32 z = location.m[2][2];
    f32 x = location.m[2][0];
    f32 longitude = GAME_RAD_TO_DEG * (f32)atan2(x, z);
    lua_pushnumber(L, latitude);
    lua_pushnumber(L, longitude);
    return 2;
}

// GlobeCalcLatLonFromOrientationMtx(matrix): as GlobeCalcLatLonFromLocationMtx for the transposed matrix
int GlobeCalcLatLonFromOrientationMtx(lua_State* L) {
    cMatrix4x4 orientation = gIdentityMatrix;
    matrixFromTable(L, &orientation, 1);
    cMatrix4x4 location;
    transpose(location, orientation);
    f32 latitude = -(GAME_RAD_TO_DEG * (f32)asin(location.m[2][1]));
    f32 z = location.m[2][2];
    f32 x = location.m[2][0];
    f32 longitude = GAME_RAD_TO_DEG * (f32)atan2(x, z);
    lua_pushnumber(L, latitude);
    lua_pushnumber(L, longitude);
    return 2;
}

// GetNumItemsInMessageQueue(player): the messages queued on the player's HUD (the local one online)
int GetNumItemsInMessageQueue(lua_State* L) {
    scriptTrace(L, 1);
    u32 player = toInt(L, 1);
    u32 count = 0;
    if (gGame.mIsNetworkGame) {
        if (player == gGame.mpSession->getLocalPlayer()) {
            count = hudGetMessageBoxEntryCountWithActive(hudGetByPlayerIndex(0));
        }
    } else if (hudGetByPlayerIndex(player)) {
        count = hudGetMessageBoxEntryCountWithActive(hudGetByPlayerIndex(player));
    }
    lua_pushnumber(L, count);
    return 1;
}

// posts the message to the object (only to characters when mCharactersOnly is set)
void cPostMessageVisitor::visit(void* part) {
    cReflect* object = static_cast<cReflect*>(part);
    if (mCharactersOnly) {
        if (object->isKindOf(&cCharacter::sClass)) {
            postMessage(static_cast<cWorldObject*>(object), mpMessage);
        }
    } else {
        postMessage(static_cast<cWorldObject*>(object), mpMessage);
    }
}

void cItemCountVisitor::visit(void* part) {
    cReflect* object = static_cast<cReflect*>(part);
    cUnit* unit = static_cast<cUnit*>(object);
    if ((mKinds & unitGetKindMask(unit)) && unit->getHealth() > 0.0f) {
        mCount++;
    }
}

