// The game application object (global gGame): owns the world, the session and the load/play state machine.
#ifndef GAME_NET_CGAME_H
#define GAME_NET_CGAME_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/net/cNetGame.h"
#include "game/net/cGameLoop.h"
#include "game/net/cPathWorld.h"
#include "game/net/cPageManager.h"
#include "game/net/cLoadingScreen.h"
#include "game/cLevelDescription.h"

class cMissionData;

class cOrderLinkManager;
class cLevelLoader;
class cBootSequence;
class cWorldRenderer;

class cGame {
public:
    cGame();
    ~cGame() {}
    void init();
    void shutdown();
    bool update();                              // false once the quit state is reached
    void beginLoadMenu();
    void beginLoad(u16 missionId);
    void setLanguage(int language);
    void loadMission();                         // state 1
    void endMission();
    void buildLoadingScreen(sTexture* image, cLoadingScreen* screen);
    void setupNetBuffers();
    void applyViewMode();
    void updateEngine();
    bool anyViewNotReady();
    void reservedA();
    void reservedB();
    void reservedC();
    void playFrame();                           // state 2
    void unloadMission();                       // state 3
    void waitForMission();                      // state 5
    void idleFrame();                           // state 7
    void* getPlayerView(u32 player);
    int getLocalPlayerCount();
    void setNetworkGame();
    void clearNetworkGame();
    bool isLocalPlayerFirst();
    bool controllerLost();

  cPathWorld* mpPathWorld;
  cGameLoop* mpGameLoop;
  cWorldRenderer* mpWorldRenderer;                    // frame buffer copies
  cOrderLinkManager* mpOrderLinkManager;
  cNetGame* mpSession;         // the network game
  cNetPlatform* mpNetGlue;
  s32 mState;
  s32 mNextState;                  // -1: none
  u32 mStateFrames;
  s32 mControlsMode;
  u16 mMissionId;
  u16 mNextMissionId;
  s32 mLanguage;
  u8 pad_30[4];
  s32 mNumPlayers;
  u8 mbExitRequested;
  u8 mbRestartRequested;
  u8 pad_3A[2];
  cBootSequence* mpBootSequence;            // the boot sequence
  s32 mFadeFrames;
  f32 mFade;
  cLevelLoader* mpLevelLoader;
  u8 pad_4C[4];
  cLevelDescription* mpMissionInfo;
  cLevelDescription* mpPrevMissionInfo;
  cPageManager* mpPageManager;
  u8 mIsNetworkGame;
  bool mbMenuLevel;                     // the mission is the menu (kind 0)
  bool mbFrontend;                     // front end: menu or kind 1 (no gameplay); also the split-screen flag
  u8 pad_5F;
  s32 mVictoryArmy;
#if BUILD_VERSION >= BW2_EU   // EU: a new flag (the constructor clears it; updateEngine tests it while a movie plays)
  u8 mbAttractMode;                  // set by the script's SetAttractMode: keeps the pointer on over the attract movie
  u8 pad_65[3];
#endif
  s32 mVictoryDanceArmy;
  s32 mDefeatLamentArmy;
#if BUILD_VERSION < BW2_EU    // EU: the flag above takes these 4 bytes (gGame stays 0x70)
  u8 pad_6C[4];
#endif
};

extern cGame gGame;

void addFade(f32 amount);  // (cGame)

void decayFade();
// two of the network functions
void releaseResourceBank();

extern cMissionData* gMissionData;  // the game data (strings, mission score board)
extern const char* kLanguageNames[];  // the language names, by cGame's language
extern f32 gActivity;  // GetActivity's value

#endif
