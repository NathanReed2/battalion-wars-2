// KNET connection manager of cKNETSession: up to 4 peers, a bit mask of present players, two state machines
// (join handshake, connection phase).
#ifndef GAME_CNETCONNECTIONMANAGER_H
#define GAME_CNETCONNECTIONMANAGER_H

#include "game/gtypes.h"
#include "game/net/cNetAddress.h"
#include "game/net/sNetPeer.h"
#include "game/net/cBitStream.h"
#include "game/net/knet_mask.h"
#include "game/net/knet_pools.h"
#include "game/net/knet_buffers.h"

class cKNETSession;

// The peers of a join/roster message.
struct sNetPeerSet {
  int mCount;
  sNetPeer mPeers[4];
    u8 mIndex[4];
    u8 mRaw[4][12];         // peer data the session fills and reads back through its virtuals

    sNetPeerSet();
};

class cNetConnectionManager {
public:
  cKNETSession* mpOwner;
  u32 mLocalIndex;        // own player index, 0x29a while unset
  u32 mHostIndex;
  u16 mPresentMask;       // one bit per player index, 4 players
  u16 mPendingMask;
  sNetPeer mJoiner;       // the joining peer's record (message 2)
  int m38;
  u16 mJoinMask;
  int mJoinState;
  int m44;
  u32 mJoinIndex;           // 0x29a while unset, like mLocalIndex
  int m4C;
  int mJoinDeadline;
  u16 m54;
  u16 m56;
  u16 m58;
  int m5C[4];
  sNetPeer mPeers[4];
  sNetIntArray4 m10C;
  int mState;
  int m120;
  int m124;
  int mDeadline;
  int m12C;
  u16 m130;
  int m134[4];
  int m144;

    KNET_POOL_ALLOCATION

    cNetConnectionManager()
        : mPresentMask(0), mPendingMask(0), mJoinMask(0), mJoinDeadline(0), m54(0), m56(0), m58(0), mDeadline(0),
          m12C(0), m130(0), m144(0) {
    }

    void init(cKNETSession* owner);
    void clearMasks();
    void clientUpdate(const int* time);
    void dropAll();
    void checkTimeouts();
    void kickPeer(int index);
    void connect(int index);
    void hostUpdate(const int* time);
    int handleMessage(u32 type, int arg, int sender, cBitStream* stream, int length);
    sNetMask getOthers() const;
    void addHost(int index);
    void removePeerCleanup(int index);
    void removePeer(int index);
    void update(const int* time);
    int getLocalIndex() const;
    bool hasLocalIndex() const;
    void addPeer(int index, const char* name);
    void addLocal(int index, const char* name);
    void addPeer2(int index, const char* name);
    void removePeer2(int index);
    int getState() const { return mState; }    // cNetGame::update reads it twice for its 7 / 8 tests
};

#endif
