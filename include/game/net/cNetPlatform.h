// The Wii side of the network start-up and of KNET's transport: one object (gNetPlatform) that brings the network up
// (SOInit, SOStartup, the DWC init and login), runs the blocking calls on a thread of its own, and maps KNET's player
// numbers to DWC AIDs. The state machine is step().
#ifndef GAME_NET_CNETPLATFORM_H
#define GAME_NET_CNETPLATFORM_H

#include "game/gtypes.h"

#include "game/net/os_types.h"

class cKNETSession;

// Called by onUpdateServers with DWC's error and changed flag
typedef void (*cNetReadyCallback)(int error, int changed);

enum eNetPlatformState {
    NETSTATE_START = 0,
    NETSTATE_INIT_SO = 1,
    NETSTATE_SO_READY = 2,
    NETSTATE_STARTUP_SO = 3,
    NETSTATE_INIT_DWC = 4,
    NETSTATE_DWC_FRIENDS = 5,
    NETSTATE_LOGIN = 6,
    NETSTATE_UPDATE_SERVERS = 7,
    NETSTATE_UP = 8,                // servers updated and the local IP known (the session maps it to its state 2)
    NETSTATE_STOPPED_EARLY = 9,     // 9-12 are final: shutdown(0) sets them
    NETSTATE_FAILED_SO = 10,
    NETSTATE_FAILED_DWC = 11,
    NETSTATE_CLOSED = 12            // shut down after it had been up
};

class cNetPlatform {
public:
    cNetPlatform();
    void initHeap();                                                    // cGame passes its platform; unused
    void shutdownHeap();
    int isHeapUp();
    void closeConnections(const u16* playerMask);
    int send(int player, const void* data, u32 size);
    void setConnectionHook(u32 timeout);
    int step();                                                         // one state-machine step, returns mState
    int getState() const;
    void shutdown(int reset);
    void hookReceive();
    void unhookReceive();
    void setPlayerSwap(int swap);
    static void onLogin(int error, int profileId, void* self);
    static void onUpdateServers(int error, int changed, void* self);
    static void onIdle();
    static void onReceive(int aid, const void* data, u32 size);
    static void onConnectionClosed(int error, int isLocal, int isServer, int aid, int index, void* self);
    static void onPeerDropped(int aid);
    void playerLeft(int aid);
    int toPlayer(int aid) const;
    u8 toAid(int player) const;
    int pollThread(OSThreadFunc entry, volatile int* result, int failState);   // the worker thread writes *result
    int startThread(OSThreadFunc entry, void* arg, int resume);
    int joinThread(volatile int* result);                               // startSockets re-reads its result
    int resumeThread();
    int suspendThread();
    int killThread();
    void update();
    void checkError();
    void initSockets();
    void startSockets();
    static void* startSocketsThread(void*);
    static void* initFriendsThread(void* self);
    void startDwc();
    static void* initDwcThread(void*);
    void waitLogin();
    void waitAddress();
    void updateServers();
    void configure(void* userData, void* inGameName, void* friendList, int friendCount, cNetReadyCallback onReady,
                   void* onFriendStatus, void* onDelete, void* onStore);
    int isPlayerConnected(int player);

  int mError;                                              // negative SO/DWC error
  u32 mMatch;                                              // DWC friends-match handle
  void* mUserData;
  void* mInGameName;
  void* mFriendList;
  int mFriendCount;
  cNetReadyCallback mOnReady;
  void* mOnFriendStatus;
  void* mOnDelete;
  void* mOnStore;
  u8 mLoggedIn;
  u8 mServersUpdated;
  int mIngamesnCheck; // DWCIngamesnCheckResult (0 not checked, 1 valid, 2 invalid): waitAddress stores DWC_GetIngamesnCheckResult(); getGlueMode switches on 0/1/2
  int mState;
  cKNETSession* mGame;                                     // the KNET transport
  int mSwapPlayers;                                        // 1 on a client after the side swap: player = 1 - AID
  u32 pad_3C;
  OSThread mThread;
  void* mThreadStack;
  u32 pad_35C;
};

extern cNetPlatform* gNetPlatform;

#endif
