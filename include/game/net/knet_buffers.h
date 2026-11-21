// Message entries of the KNET object table: the payload is copied into a block of one of the pools and freed again.
#ifndef GAME_NET_KNET_BUFFERS_H
#define GAME_NET_KNET_BUFFERS_H

#include "game/gtypes.h"

// Four ints cleared by the inline constructor (the per-peer arrays).
struct sNetIntArray4 {
    int v[4];
    sNetIntArray4() {
        int* p = v;
        do {
            *p = 0;
            p++;
        } while (p < v + 4);
    }
};

// Acknowledgement record of a received packet
class cKNETAckRecord {
public:
    virtual ~cKNETAckRecord() {}

  int mId;
  int mTime;               // last acknowledged
  int mExpire;
  u16 mMask;
  u8 mHighest;
  u8 mLowest;
};

// Entry of a pending list: the players that still have to receive (or acknowledge) the message.
class cKNETPendingBase {
public:
    ~cKNETPendingBase() {}
};
class cKNETPendingMessage : public cKNETPendingBase {
public:
    cKNETPendingMessage();
    cKNETPendingMessage(const cKNETPendingMessage& other);
    virtual ~cKNETPendingMessage() {}
    virtual bool allocate(const void* data, int bits) = 0;
    virtual void release() = 0;

  int mId;
  u16 mMask;               // players still to serve
  u8 mHighest;             // highest / lowest player bit of the mask
  u8 mLowest;
  int mTime;
  void* mpData;
  int mBits;
};

// A class with a constructor, copied one word at a time.
struct sNetSendTime {
    sNetSendTime() : mTime(0) {}
    int mTime;
};

// Guaranteed-message entry
class cNetUnreliableEntry : public cKNETPendingMessage {
public:
    virtual ~cNetUnreliableEntry() {}
    virtual bool allocate(const void* data, int bits);
    virtual void release();
};

// Packet entry
class cNetGuaranteedEntry : public cKNETPendingMessage {
public:
    cNetGuaranteedEntry() {}
    virtual ~cNetGuaranteedEntry() {}
    virtual bool allocate(const void* data, int bits);
    virtual void release();

  sNetSendTime mSendTime[4];        // per player: time of the last send
  int mNext[4];            // per player: id of the previous entry of that player's chain
  u8 mOrdered;
};

// Message held back until its predecessor has arrived (mpOrderedA of the object table)
class cNetHeldMessageEntry {
public:
  int mAfter;              // id this message must follow
  int mId;
  void* mpData;
  int mBits;

    // Empty, but any constructor gives the class a memberwise copy constructor.
    cNetHeldMessageEntry() {}

    bool allocate(const void* data, int bits);
    void release();
};

// Gap record of the unordered stream (mpOrderedB)
struct sNetSeqGap {
  int mAfter;
  int mId;
};

#endif
