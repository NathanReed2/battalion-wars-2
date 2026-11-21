// KNET ping bookkeeping of cKNETSession: per peer a ring of 8 timestamp records, averages, and the pending
// ping mask; allocated from the object pool. The only message it handles is type 8 (timestamp exchange).
#ifndef GAME_CNETPINGTRACKER_H
#define GAME_CNETPINGTRACKER_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"
#include "game/net/knet_pools.h"

class cKNETSession;

class cNetPingTracker {
public:
    struct sPingRecord {
        int mSent;              // time the request was sent
        int mReplied;           // time stamped by the peer
        int mRoundTrip;         // 0 until the reply arrived
    };

  cKNETSession* mpSession;
  int mLastTime;
  int mCounter;
  sPingRecord mRecords[4][8];
  u8 mRing[4];            // next record to overwrite, per peer
  int mAverage[4];        // mean of half round trips
  int mOffset[4];         // mean of (reply - sent)
  u16 mPending;           // peers to ping at the next tick

    cNetPingTracker();
    ~cNetPingTracker();
    void reset(cKNETSession* session);
    void shutdown();
    void dropPeer(int peer);
    void requestPing(int peer);
    void tick();
    bool handle(u32 type, int unused, int sender, cBitStream* stream, int length);

    KNET_POOL_ALLOCATION
};

extern void (*gKnetTextCallback)(const char*);
void knetSetTextCallback(void (*callback)(const char*));   // the session passes sendNetMessage

#endif
