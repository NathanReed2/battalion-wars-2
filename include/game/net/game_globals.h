// Globals of other systems that cGame uses.
#ifndef GAME_NET_GAME_GLOBALS_H
#define GAME_NET_GAME_GLOBALS_H

#include "game/gtypes.h"
#include "game/cMemTag.h"
#include "game/sGUIState.h"
#include "game/cUnitGroupManager.h"       // gUnitGroupManager
#include "game/net/cVideoPlayer.h"
#include "game/net/sRenderSettings.h"
#include "game/net/cPlayerInput.h"      // gPadControlPool

class cSizeClassPool;
extern cSizeClassPool gHUDPool;           // the pool of the HUD components and the GUI items
extern cSizeClassPool gHUDComponentPool;
extern f32 gPatchDetailBias;
extern f32 gCopyFilterScale;
extern u8 gFrameCopyEnabled;
extern f32 gStreamDuckLevel;
extern u8 gMissionComplete;
extern u8 gMissionWon[4];
extern cMemTag gGameTag;
extern cMemTag gResourceTag;
extern f32 gNoPauseTime;
extern u8 gMissionActive;
extern int gDrawLayerCount;
extern u8 gWideScreen;
extern u32 gFrameCounter;
extern s32 gViewSplitMode;
extern u8 gTargetFps;
extern cMemTag gLevelTag;
extern sGUIColour kColourByteBlack;
extern u8 gHomeMenuUp;
extern u8 gHomeMenuWanted;
extern s32 gHomeButtonBlockCount;
extern s64 gHomeIconTimerEnd;
extern void* gStreamPlayer;

#endif
