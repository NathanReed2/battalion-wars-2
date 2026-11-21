// Lobby state machine of an online match: one state per player (mState), driven by the messages of the other
// consoles and by the host. Built with the listener and the environment of cNetLobbyLink.
#ifndef GAME_NET_CNETLOBBY_H
#define GAME_NET_CNETLOBBY_H

#include "game/gtypes.h"
#include "game/net/sNetPlayerInfo.h"
#include "game/net/cNetLobbyListener.h"
#include "game/net/cNetLobbyEnvInterface.h"

class cNetLobbyLeaveMessage;
class cNetLobbyPlayerInfoMessage;
class cNetLobbyEventMessage;
class cNetLobbyStateMessage;

// Per-player lobby states.
enum eNetLobbyState {
    LOBBY_NONE = 0,
    LOBBY_JOINED = 1,
    LOBBY_READY = 2,        // the host starts the level when everybody is here and ready
    LOBBY_SWAPPING = 3,     // 2 s + 2 s wait of the 1v1 side swap
    LOBBY_LEVEL = 4,        // playing
    LOBBY_GAME_END = 5,
    LOBBY_POST_GAME = 6,
    LOBBY_QUIT = 7,
    LOBBY_STATE_8 = 8,      // tickQuit sets it together with requestExit; takes it back to 1
    LOBBY_STATE_9 = 9
};

class cNetLobby {
public:
    cNetLobby(cNetLobbyListener* listener, cNetLobbyEnvInterface* env);
    void onSessionStart();
    void shutdown();
    bool isReady() const;
    void setReady(bool ready);
    void toggleReady();
    void onMissionEnd();
    void requestQuit();
    void onLeave();
    bool isGameEnd() const;
    void handleGameOver();
    void markJoined(int player);
    void handlePlayerRemove(int player);
    void handleSessionEnd();
    void update(const int* now);
    void onStateMessage(int player, const cNetLobbyStateMessage& msg);
    void onMessage(int player, const cNetLobbyEventMessage& msg);
    void onPlayerInfoMessage(int player, const cNetLobbyPlayerInfoMessage& msg);
    void onRemoteQuit(int player, const cNetLobbyLeaveMessage& msg);
    void sendLocalState();
    void broadcast(int type, int arg);
    bool allPresentInState(int state);
    void setAllStates(int state);
    void startLevel(int map);
    void sendTimeSync();
    void tickReady();
    void tickSwapping(const int* now);
    void tickGameEnd();
    void tickPostGame();
    void tickQuit();
    sNetPlayerInfo* getPlayerInfo(int index);
    void setPlayerInfo(int index, sNetPlayerInfo* info);
    s32 getState(int player) const;
    void setLocalState(int state, int notify);
    bool isPostGame() const;
    void gameOverLobbyCallback();

    // State of a player; 0 for an index out of range (the local index is 4 before a session starts).
    s32 stateOf(u32 player) const {
        return player < 4 ? mState[player] : 0;
    }

    bool isLocal(u32 player) const {
        return player == mLocal;
    }

  s32 mState[4];                   // lobby state of each player
  u32 mLocal;                      // local player index (4 = none)
  u8 mQuitRequested;
  u8 pad_15[3];
  s32 mSyncCounter;
  f32 mTimeSent;                   // last value sent by sendTimeSync
  cNetLobbyListener* mpListener;
  cNetLobbyEnvInterface* mpEnv;
  s32 mMap;                        // map chosen by the host
  s32 mReadyTime;                  // first tick + 2000
  s32 mSwapTime;                   // second wait
  s32 mMission;                    // map - 0x20 of the level in progress (-1 none)
  u8 mSidePicked;
  u8 pad_39[3];
  sNetPlayerInfo mPlayers[2];      // 0 = local player, 1 = the other
};

#endif
