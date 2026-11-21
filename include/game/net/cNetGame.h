// The online session (owned by the global game object, built at boot): owns the KNET game, its pool, the lobby (netinfo) and the Wii glue, runs the session state machine and sets up host / client roles.
#ifndef GAME_NET_CNETGAME_H
#define GAME_NET_CNETGAME_H

#include "game/gtypes.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/cKNETWiiSession.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/net/cNetPlatform.h"
class cNetLobby;
#include "game/net/cNetPlayerUnits.h"
class cNetObjectTable;                              // the net object table
#include "game/net/cNetAddress.h"

class cNetGame : public cNetEvents {
public:
    cNetGame(cNetPlatform* glue, void* heapMem, u32 heapSize);
    virtual void onPeerJoin(int player);        // (passes the player on: cNetLobby::markJoined)
    virtual void onPeerLeave(int player);
    virtual void onClosed();

    void begin(int arg, bool flag);
    void stop();
    void onSessionEventA(int, int, const char*);  // (empty)
    void leave();
    void closeKnet();
    void onSessionEventB(int, int, const char*);  // (empty)
    void dropRemoteSlot();
    bool swapSides();
    void beginSwapped();
    void endSwapped();
    int getReserved();                          // (returns 0)
    int update();
    void quitMatch();
    int getSwapFlag() const;
    int isSwapDone(u8 map) const;               // map unused
    int getGlueType() const;
    int getGlueMode() const;
    int getLocalPlayer();
    int getKnetLocalIndex() const;
    int stateAfterMode() const;
    void sendProfile();
    static int mapPlayerToAid(cNetGame* self, int player);
    int findPlayerByAid(u32 aid);
    const wchar_t* getPlayerName(int index);    // (cNetLobby::getPlayerInfo(index)->mName)
    void reportBandwidth();
    void pumpKnet(const int* now, int arg, int flush);
    void setupRoles(int me, int other);
    void setGlueCallbackArg(u32 timeout);
    void registerPlayers(int me, int other, bool isHost);

  cKNETWiiSession* mpKnet;
  cNetMessageDispatcher* mpPool;
  cNetPlatform* mpGlue;
  cNetLobby* mpLobby;
  cNetObjectTable* mpMessages;
  cNetPlayerUnits* mpPlayerUnits;
  u8 mFlag1C;              // set on entering state 3
  u8 pad_1D[9];
  cNetAddress mHostAddress;
  u8 pad_32[2];
  cFxMemoryHeapDougLea mHeap;   // "cNetGame Heap"
    u32 mState;              // session state machine, 0 to 18
    char mName[0x40];        // "UNKNOWN NAME"
    u8 mFlagE4;
    u8 mFlagE5;
    u8 pad_E6[2];
    int mLocalPlayer;        // my player index, saved by dropRemoteSlot
    u8 mQuitLocal;
    u8 mQuitRemote;
};

#include "game/net/cNetLobby.h"

void sendNetMessage(const char* text);  // global, defined after pumpKnet

#endif
