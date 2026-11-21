// KNET object table of cKNETSession, allocated from the object pool; three pool-backed lists and per-peer
// (4 peers) lists and buffers.
#ifndef GAME_CNETTRANSPORT_H
#define GAME_CNETTRANSPORT_H

#include "game/gtypes.h"
#include "game/net/knet_pools.h"
#include "game/net/knet_mask.h"
#include "game/net/cBitStream.h"
#include "game/net/knet_lists.h"
#include "game/net/knet_buffers.h"

class cKNETSession;

// List of the gap records of one peer: the destroy pass is a member of its own.
class cNetGapList {
public:
    cNetGapList(cNetPool* pool) : mList(pool) {}
    ~cNetGapList();
    void destroyAll();
    sNetSeqGap* eraseCurrent() { return (sNetSeqGap*)mList.removeCursor(); }
    sNetSeqGap* first() { return (sNetSeqGap*)mList.first(); }
    sNetSeqGap* next() { return (sNetSeqGap*)mList.next(); }
    bool append(const sNetSeqGap& value) {
        void* place = mList.append(sizeof(sNetSeqGap));
        if (place) {
            new (place) sNetSeqGap(value);
            return true;
        }
        return false;
    }

  cNodeList mList;     // a member, not a base
};

// The per-peer lists are classes of their own over the list types, allocated from the object pool.
class cNetOrderedList : public cNetList<cNetHeldMessageEntry> {
public:
    cNetOrderedList(cNetPool* pool) : cNetList<cNetHeldMessageEntry>(pool) {}
    KNET_POOL_ALLOCATION
};

class cNetPeerGapList : public cNetGapList {
public:
    cNetPeerGapList(cNetPool* pool) : cNetGapList(pool) {}
    KNET_POOL_ALLOCATION
};

class cNetTransport {
public:
  cNetList<cNetUnreliableEntry> mPackets;       // unreliable messages waiting to go out
  cNetList<cNetGuaranteedEntry> mGuaranteed;     // guaranteed messages (getPending / takePending walk it)
  cNetList<cKNETAckRecord> mAcks;           // acknowledgement records of received packets
  cNetOrderedList* mpOrderedA[4];       // per peer, from the guaranteed-ordered pool
  u32 mOrderedA[4];              // id of the last delivered ordered message, -1 when unused
  cNetPeerGapList* mpOrderedB[4];
  u32 mOrderedB[4];
  u8* mpFrameBlock;                // 0x4C0-byte block from the object pool
  u8* mpFrame;                     // mpFrameBlock rounded up to 0x20: the frame buffer
  int m90;
  int m94;
  int m98;
  int m9C;
  cNetUnreliableEntry** mpBufA[4];      // per peer: up to 100 packet entries to send (0x190 bytes)
  int mCountA[4];
  cNetGuaranteedEntry** mpBufB[4];      // per peer: up to 100 guaranteed entries
  int mCountB[4];
  cKNETAckRecord** mpBufC[4];      // per peer: up to 50 acknowledgement records (0xC8 bytes)
  int mCountC[4];
  u8 pad_100[0x10];
  int m110[4];
  int m120[4];
  sNetSendTime mPeerTime[4];              // time of the last reset per peer
  sNetSendTime m140[4];                  // last time a packet came from the peer
  int m150;
  int m154;                      // statistics of the frames: totals, per-second window, averages
  int m158;
  int m15C;
  int m160;
  int m164;                      // start of the statistics second
  int m168;                      // end of it
  f32 m16C;
  f32 m170;
  int m174;
  int m178;
  int m17C;
  u32 m180;
  u32 m184;
  int m188;
  int m18C;
  int m190;
  int m194;
  int m198;
  u8 pad_19C[4];
  int m1A0;
  int m1A4;
  int m1A8;
    int m1AC[4];                   // per peer: statistics started
    sNetSendTime m1BC[4];                  // per peer: time of the first frame
    int m1CC[4];                   // per peer counters (bytes / entries per frame section)
    int m1DC[4];
    int m1EC[4];
    int m1FC[4];
  int m20C[4];
  int m21C[4];
  int m22C[4];
  int m23C[4];
  u32 m24C;
  u32 m250;
  u32 m254;
  u32 m258;
  f32 m25C;
  f32 m260;
  f32 m264;
  f32 m268;
  int m26C;
  u16 m270;

    cNetTransport();
    virtual ~cNetTransport();

  cKNETSession* m278;

    void reset(cKNETSession* session);                  // per-peer buffers for the 4 peers
    void shutdown();
    void releasePeer(int peer);                         // drops one peer's lists and buffers
    void dropPeers(const u16* mask);
    void collectPending();                              // refills the per-peer send arrays
    int queue(const u16* target, cBitStream* stream, int bits, const int* time, int mode);
    sNetMask getPending(u32 id);                       // players that have not acknowledged message id
    sNetMask takePending(u32 id);                       // the same, and drops the entry
    cKNETAckRecord* findAck(u32 id, int peer);
    void acknowledge(u32 id, int peer);
    void sendFrame(int peer, const int* time);          // (decides whether a frame is due)
    void buildFrame(int peer, int unusedA, cNetUnreliableEntry** packets, u32 packetCount, int unusedB,
                    cNetGuaranteedEntry** guaranteed, u32 guaranteedCount, int unusedC, cKNETAckRecord** acks, u32 ackCount,
                    const int* time);       // writes one frame and sends it
    int receive(int peer, void* data, u32 length);
    void tick(const int* time);
    void receiveOrdered(u32 id, u32 after, int peer, cBitStream* stream, int bits);
    void receiveUnordered(u32 id, u32 after, int peer, cBitStream* stream, int bits);

    KNET_POOL_ALLOCATION
};

#endif
