// What the script bindings use of other files: their functions and globals, with what the code shows of them.
#ifndef GAME_SCRIPT_CALLS_H
#define GAME_SCRIPT_CALLS_H

#include "game/sControllerItemState.h"
#include "game/msl_math_calls.h"
#include "game/frame_time.h"
#include "game/sGUIState.h"      // gPointerPosition
#include "game/gtypes.h"
#include "game/eArmy.h"
#include "game/cTileGrid.h"
#include "game/cLuaStateHolder.h"
#include "game/cFxString8.h"
#include "game/sVector4.h"
#include "game/sVector4_ctor_call.h"   // vec4Make
#include "game/vector_matrix_calls.h"   // matrixTransformDirection
#include "game/atan2_call.h"   // mathAtan2Float
#include "game/cMatrix4x4.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cNetLobby.h"
#include "game/net/cNandFile.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cMissionData.h"
#include "game/net/cSaveData.h"
#include "game/sUnitGroup.h"
#include "game/sAreaCylinder.h"
#include "game/cReflect.h"
#include "game/cReflectionManager.h"
#include "game/findObject.h"
#include "game/cCameraManager.h"
#include "game/cFxStringBuf.h"
#include "game/cFrustum.h"
#include "game/net/cControllerWatcher.h"
#include "game/cViewer.h"
#include "game/net/cScreenImage.h"
#include "game/cObjectId.h"
#include "game/net/cNandQueue.h"
#include "game/sVector3.h"
#include "game/sReviveSpot.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/cLevelLoader.h"
#include "game/net/cVideoPlayer.h"
#include "game/net/sRenderSettings.h"
#include "revolution/OS.h"
#include "game/net/net_calls.h"
#include "game/engine_unit_calls.h"
#include "game/cWorld.h"
#include "game/net/gcnConsoleReset.h"
#include "game/cHUDPauseMenu.h"
#include "game/cWaterVehicleSounds.h"

struct lua_State;
class cLog;

// The script manager (cScriptManager, sScriptManagerHolder.h): owns the Lua state and the script threads.
struct sScriptManagerHolder;

// The frontend: it holds the pause menu.
struct sScriptLevelFrontend {
  u8 pad_00[0x68];
  void* mpPauseMenu;
};

// Game settings object: holds the Lua heap size in KB, less 100.
struct sScriptLevelSettings {
    // The mission's music files, two per piece (StartMusic INTRO, MUSIC, OUTRO); out of line
    cFxString8 getIntroMusic1() const { return mIntroMusic1; }
    cFxString8 getIntroMusic2() const { return mIntroMusic2; }
    cFxString8 getMusic1() const { return mMusic1; }
    cFxString8 getMusic2() const { return mMusic2; }
    cFxString8 getOutroMusic1() const { return mOutroMusic1; }
    cFxString8 getOutroMusic2() const { return mOutroMusic2; }

  u8 pad_000[0x64];
  sScriptLevelFrontend* mpFrontend;
  u8 pad_068[0xA4 - 0x68];
  cFxString8 mIntroMusic1;
  cFxString8 mIntroMusic2;
  cFxString8 mMusic1;
  cFxString8 mMusic2;
  cFxString8 mOutroMusic1;
  cFxString8 mOutroMusic2;
  f32 mMusicVolume;                           // the mission's music volume (SetMusicVolume scales by it)
  u8 pad_0C0[0x11C - 0xC0];
  s32 mHostAuthority[11];                            // by army: nonzero lets another machine command it

  int mLuaScriptMemory;
  u8 pad_14C[0x178 - 0x14C];
  f32 mGradientGentle;                        // cLevelSettings' Pathfinding_GradientGentle / Medium / Steep, in degrees (pathfindingUpdate turns them into radians)
  f32 mGradientMedium;
  f32 mGradientSteep;
  u8 pad_184[0x18C - 0x184];
  int mLevelType;                                // 3: SetNetworkMissionComplete also ends the match
};
extern sScriptLevelSettings* gLevelSettings;

class cHUD;
class cMissionData;

extern bool gArmyInvulnerable[8];                                  // per army: invulnerable (SetInvulnerable)
extern bool gMissionComplete;                                   // the mission has ended
extern bool gMissionWon[2];                                // by player: won (SetMissionComplete)

// The path finder: a flag lets blocked paths block again.
extern bool gFrameSaveWanted;                                   // a frame save is wanted (TriggerFrameSave)

class cCapturePoint;
class cSurfaceVehicle;
class cAmbientAreaPointSound;
class cMapZone;
// The sound manager (main: cStreamedAudioPlayer; its music stream is mStereoB) and the music playlist.
class cStreamPlayer;
class cMusicPlaylist;
extern cStreamPlayer* gStreamPlayer;
extern u8 kColourByteGrey[4];                                  // a default colour (Colour's result when invalid)

// What cGame::getPlayerView returns for a player.
struct sPlayerView {
  u8 pad_0000[8];
  u8 mControls;                              // the player's control scheme
  u8 pad_0009[0x1FA - 9];
  bool mGuardModeEnabled;                    // SetEnableGuardMode
  u8 pad_01FB[0xF44 - 0x1FB];
  sControllerItemState mItemStates[0x1670 - 0xF44];   // by controller item
  bool mItemState0[0x16FD - 0x1670];                   // by controller item
  bool mItemDisabled[0x178C - 0x16FD];          // by controller item (EnableControllerItem)
  u32 mFlags;                                // bit 0 frozen (FreezePlayer)
  u8 pad_1790[0x18B8 - 0x1790];
  cHUD* mpHUD;
  u8 pad_18BC[6];
  bool mIgnoreScript;                        // SetIgnoreScript
};

extern cLog* gActiveLog;                          // active log

// The math helpers, called out of line by GlobeSelectCalcTargetOrientation
extern "C" {
void matrixCopy(cMatrix4x4* dst, const cMatrix4x4* src);
void matrixTranspose(cMatrix4x4* out, const cMatrix4x4* in);
f32 mathSqrt(f32 x);
f32 mathAbs(f32 x);
f32 mathClamp(f32 x, f32 low, f32 high);                                  // clamp
}

inline f32 Min(f32 a, f32 b) {
    return a <= b ? a : b;
}

inline f32 Max(f32 a, f32 b) {
    return a >= b ? a : b;
}

// Whether bit is set in flags.
inline bool isSet(u32 flags, int bit) {
    u32 mask = 1 << bit;
    return (flags & mask) == mask;
}

inline u32 Min(u32 a, u32 b) {
    return a < b ? a : b;
}

inline u32 Max(u32 a, u32 b) {
    return a > b ? a : b;
}

inline s32 Min(s32 a, s32 b) {
    return a < b ? a : b;
}

inline s32 Max(s32 a, s32 b) {
    return a > b ? a : b;
}

// The binding's call trace: the Lua state and the argument count.
inline void scriptTrace(lua_State* L, int nargs, ...) {
}

extern s32 gDrawLayerCount;                                    // draw order base
extern u8 gHomeMenuWanted;                                     // home button: pressed while blocked
extern s32 gHomeButtonBlockCount;                                    // home button: block count
extern s64 gHomeIconTimerEnd;                                    // home button: when it was blocked

// The home button stays blocked while the count is above 0.
inline void blockHomeButton() {
    gHomeButtonBlockCount++;
    gHomeMenuWanted = 0;
    gHomeIconTimerEnd = OSGetTime();
}

inline void unblockHomeButton() {
    if (gHomeButtonBlockCount != 0) {
        gHomeButtonBlockCount--;
    }
}

// A local player; the players are kept by the game.
struct sScriptPlayerController {
  u8 pad_0000[0x1D0];
  u8 mCommandBar[0x184C - 0x1D0];              // the command bar
  s32 mTransferredArmy;                      // ClearPlayerTransferred sets -1
  u8 pad_1850[0x1888 - 0x1850];
  class cCamera* mpCamera;                 // cCamera::onLevelLoaded stores itself here and the player in its mpPlayer
  cObjectHeader* mpUnit;                     // the unit the player commands (GetPlayerUnit)
  u8 pad_1890[0x18AC - 0x1890];
  bool mAllUnitsDead;                        // AllPlayerUnitsDead
  u8 pad_18AD[3];
  s32 mArmy;                              // a unit's army word equals it (CountRemainingPlayerTroops)
    eArmy getArmy() const { return (eArmy)mArmy; }
  u8 pad_18B4[4];
  cHUD* mpHUD;                               // as sPlayerView's
  u8 pad_18BC[0x19FC - 0x18BC];
  u32 mControlMode;
};
struct sScriptPlayerControllers {
  u8 pad_00[8];
  sScriptPlayerController* mpPlayers[4];
};
extern sScriptPlayerControllers* gPlayerControllers;

struct sVec2;

extern "C" {
f32 padGetCursorRoll(void);
void guiSetCursorState(u32 state);
int sprintf(char* buffer, const char* format, ...);
// the global strings
}

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
}

// cFxStringBuf's copyTo: up to capacity
// 8-bit chars, the terminator included.
inline void copyTo(const cFxStringBuf& string, char* out, u32 capacity) {
    u32 i;
    bool done;
    done = false;
    i = 0;
    while (i <= string.length() && i < capacity && !done) {
        *out = string.chars()[i];
        if (*out == 0) {
            done = true;
        }
        ++out;
        ++i;
    }
}

extern "C" {
char* strncpy(char* dst, const char* src, u32 n);
// the Wii profiles, friends and matchmaking
u64 atoll(const char* text);                                // a friend key from its text (MSL atoll)
}

struct sFont;

// the Wii profiles, friends and matchmaking
int mpNeedsLoading();                                       // mpScript says u8; the callers do not truncate
int mpNeedsSaving();
#if BUILD_VERSION >= BW2_EU
void mpUnAccentString(const char* text, char* out, int size);       // accented letters to plain ASCII
#endif
#if BUILD_VERSION >= BW2_EU
void mpClearFriendStatuses();
#endif

class cCamera;
class cHUD;
class cHUDUnitSelector;
struct sNetGameLobby;
struct sHUDMenu;

extern "C" {

// the engine allocator
}

class cUnit;

// sReviveSpot: where ReviveDeadUnit puts the unit back (sReviveSpot.h)

extern "C" {
// the game
void* memcpy(void* dest, const void* src, unsigned long size);
double strtod(const char* text, char** end);              // strtod: the number at the start of the text, end receives where it stopped
// rendering
void aimSetFrozen(void* controls, int frozen);
// cUnit
cObjectHeader* unitFindDeadOfArmy(int army, u8 type, int a, int b);
void unitReviveAtSpot(cUnit* unit, const sReviveSpot* spot);          // revives
void unitSpawnAtSpot(cUnit*, const sReviveSpot*, const char*);
class cUnitCarrier;
u32 unitFindDeadOfArmyMany(int, u8, int, cUnit**, u32);
int unitSpawnInCarrier(cUnit*, cUnitCarrier*, const char*);
int playerGetArmy(u32 player);
void* unitGetActions(cUnit* unit);
bool unitQueryBottomAction(cUnit* unit);
void* unitGetWeapons(cUnit* unit);
int unitTransferPlayer(cUnit* carrier, cUnit* unit, int a, int b, int c);
void weaponTableAllowAllFiring(void* weapons);                                 // EnableWeapon(unit, 1)
void weaponTableBlockAllFiring(void* weapons);                                 // EnableWeapon(unit, other)
void unitSetActive(cUnit* unit, bool on, bool b, int c);           // SetAutoTransferable
struct sSeat;
int unitIsActive(cUnit* unit);
void armiesSetInvulnerable(int a);
class cDestroyableObject;
// a unit's actions
void actionStackGetAttackTarget(cObjectId* target, void* actions, int* index);
int actionStackIsAttacking(void* actions);
void actionStackGetBottomActionTarget(cObjectId* target, void* actions);
struct sVector4;
int playerGetTransferred(const sScriptPlayerController* player, int* army, int* b);
// the players
struct cObjectIdRef;
cObjectIdRef playerGetCommandedUnitId(sScriptPlayerController* player);  // returned through a hidden pointer (cObjectId has a copy
                                                                     // constructor)
// the scripted effects
class cScriptedEffectBase;
class cWorldObject;
class cMapZone;
}

class cProbeHit;
class cWorld;
#include "game/collision_box_calls.h"   // vec3SquaredLength
// What AddToGroup adds from the area (the user data of its query).
struct sGroupArea {
  f32 mMinHealth;
  f32 mMaxHealth;
  u32 mType;                                            // -1: any (hasGroupType)
  u32 mFlags;                                           // the query's shape flags
  sUnitGroup* mpGroup;
};

// What NumItemsInArea counts (the user data of its sphere query).
struct sAreaCount {
  u32 mFlags;                                            // shape flags that must all be set, when mFiltered
  u32 mCount;
  bool mFiltered;
};

// The pool the effect instances come from.
template <class T> class cTypedFixedPoolList;
class cScriptedEffectPoolItem;
typedef cTypedFixedPoolList<cScriptedEffectPoolItem> cScriptedEffectPoolList;
extern cScriptedEffectPoolList gScriptedEffectPoolList;

#endif
