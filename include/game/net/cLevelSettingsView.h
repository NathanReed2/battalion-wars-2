// cLevelSettings: the level settings object (a cReflect).
#ifndef GAME_CLEVELSETTINGSVIEW_H
#define GAME_CLEVELSETTINGSVIEW_H

#include "game/cReflect.h"
#include "game/cFxString8.h"
#include "game/gtypes.h"

class cRenderParams;
class cWorldFreeListSizeLoader;

struct sLevelMode {
  u8 pad_00[0x1C];
  u8 mFadeInWorld;
};

class cLevelSettingsView : public cReflect {
public:
    virtual ~cLevelSettingsView();
    s32 getPlayerArmy(int player) const { return mArmy[player]; }   // a getter: loadMission's army is its result
  u32 mNumPlayers;            // mNumPlayers (reflected); copied to the game
  f32 mMipBias;               // mMipBias
  cRenderParams* mpRenderParams;  // mpRenderParams
  cWorldFreeListSizeLoader* mpFreelistSettings;   // mpFreelistSettings: the sizes the world is built with
  sLevelMode* mpSkuSpecificData;
  f32 mQuadtreeRadiusSmall;   // mfQuadtreeRadiusSmallSize
  f32 mQuadtreeRadiusMedium;  // mfQuadtreeRadiusMediumSize
  s32 mArmy[4];           // mPlayerArmy1..4 (reflected): army (side) per player; the 2-player code reads entries 0 and 1
  u8 pad_040[0x64 - 0x40];
  void* mpHud[4];         // gameHUDs (reflected, 4 pointers); [0] set: the controller watcher asks before drawing
  u8 pad_074[0x8C - 0x74];
  cRenderParams* mpCurrentRenderParams;   // copy of mpRenderParams made when the settings become current
  u8 pad_090[0x98 - 0x90];
  cFxString8 mLevelAmbiencePath;  // mLevelAmbiencePath (reflected)
  cFxString8 mLevelAmbienceFile;  // mLevelAmbienceFile
  u8 pad_0A0[0x14C - 0xA0];
  u32 mRenderToTextureMemory; // mRenderToTextureMemory (bytes >> 10)
  u32 mRenderToTextureUseMem1;    // mbRenderToTextureUseMem1
  u32 mMaxTerrainMemory;      // miMaxTerrainMemorySize (bytes >> 10)
  u32 mHeapKb0;           // in KB
  u32 mHeapKb1;           // in KB
  u8 pad_160[0x28];
  s32 mLoadAllArmyDependentHudGraphics;                // nonzero: debug skip commands are never rejected (cArmyTextureFilter)
  s32 mMode;                  // 3: versus
  u8 pad_190[0x1A8 - 0x190];
  s32 mPointsKill;
    s32 mPointsCapture;
  s32 mPointsBonus;
};

extern cLevelSettingsView* gLevelSettings;

#endif
