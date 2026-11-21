// KNET masks, ping tracker, messages, the packet entries' pool members and the message dispatcher.
#include "game/gtypes.h"
#include "game/net/libc.h"
#include "revolution/OS.h"
#include "game/net/knet_pools.h"
#include "game/net/cNetAddress.h"
#include "game/net/cKNETSession.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/net/cNetConnectionManager.h"
#include "game/net/cNetTransport.h"
#include "game/net/cNetPingTracker.h"
#include "game/net/knet_mask.h"
#include "game/net/knet_msgs.h"
#include "game/net/knet_buffers.h"
#include "game/net/knet_sig.h"
#include "game/kuju_ps.h"
#include "game/sLockedCache.h"
#include "game/cViewer.h"
#include "revolution/OS.h"

// The u8* overload, used by buildFrame and the scratch stream.
inline cBitStream::cBitStream(u8* data, int sizeInBits) {
    mData = data;
    mPosition = 0;
    mSizeInBits = sizeInBits;
}

// Scratch stream the message registry serialises into: N bytes, the last bit unused.
template <int N>
class cNetScratchStream : public cBitStream {
public:
    cNetScratchStream();
    u8 mData[N];
};

template <int N>
cNetScratchStream<N>::cNetScratchStream() : cBitStream(mData, N * 8 - 1) {}

static cNetScratchStream<0x40C> sScratchStream;

u8 gKnetLowestBitTable[16] = {0, 1, 2, 1, 3, 1, 2, 1, 4, 1, 2, 1, 3, 1, 2, 1};     // lowest set bit + 1

sNetMask::sNetMask(int keep) {
    if (keep == 0) {
        mBits = 0xF;
    }
}

int maskHighestBit(const u16* mask) {
    return cBitStream::bitLength(*mask) - 1;
}

int maskLowestBit(const u16* mask) {
    u32 bits = *mask;
    int offset = 0;
    if (bits == 0) {
        bits = (u32)bits >> 16;
        offset = 16;
    }
    if ((u8)bits == 0) {
        bits >>= 8;
        offset += 8;
    }
    if ((bits & 0xF) == 0) {
        bits >>= 4;
        offset += 4;
    }
    return offset + gKnetLowestBitTable[bits & 0xF] - 1;
}

u32 maskCount(const u16* mask) {
    u32 count = 0;
    u32 bits = *mask;
    while (bits != 0) {
        if (bits & 1) {
            count++;
        }
        bits >>= 1;
    }
    return count;
}

cNetPingTracker::cNetPingTracker() {
    mLastTime = 0;
    sPingRecord* record = &mRecords[0][0];
    do {
        record->mSent = 0;
        record->mReplied = 0;
        record->mRoundTrip = 0;
        record++;
    } while (record < &mRecords[4][0]);
    int* average = mAverage;
    do {
        *average = 0;
        average++;
    } while (average < &mAverage[4]);
    mPending = 0;
}

cNetPingTracker::~cNetPingTracker() {
}

void cNetPingTracker::reset(cKNETSession* session) {
    for (u32 i = 0; i < 4; i++) {
        dropPeer(i);
    }
    mpSession = session;
    mCounter = 0;
    mLastTime = 0;
    mPending = 0;
    memset(mRing, 0, 4);
}

void cNetPingTracker::shutdown() {
}

void cNetPingTracker::dropPeer(int peer) {
    memset(mRecords[peer], 0, sizeof(mRecords[peer]));
    mAverage[peer] = 0;
    mOffset[peer] = 0;
}

void cNetPingTracker::requestPing(int peer) {
    mPending |= 1 << peer;
}

void cNetPingTracker::tick() {
    int time;
    getTimeMs(&time);
    const int& now = time;
    if (now - mLastTime >= 600) {
        sNetMsg8 msg;
        msg.mFirst = 0;
        msg.mSecond = 0;
        u16 bits = 0;
        cNetConnectionManager* connections = mpSession->mpConnections;
        u16 mask = connections->mPresentMask;
        if (mask != 0) {
            mask = mask & ~(1 << connections->mLocalIndex);
        }
        msg.mSecond = 0;
        msg.mFirst = now;
        int i;
        int slot;
        for (i = 0; i < 4; i++) {
            slot = mCounter + i;
            bits |= 1 << ((mCounter + slot) & 3);
        }
        mCounter = slot & 3;
        bits |= mPending;
        mPending = 0;
        mask = mask & bits;
        if (mask != 0) {
            int outId;
            sendMsg8(&msg, mpSession, &mask, &outId);
            for (int peer = 0; peer < 4; peer++) {
                if (mask & (1 << peer)) {
                    u8 ring = mRing[peer];
                    mRecords[peer][ring].mSent = msg.mFirst;
                    mRecords[peer][ring].mReplied = 0;
                    mRecords[peer][ring].mRoundTrip = 0;
                    mRing[peer] = (mRing[peer] + 1) % 8;
                }
            }
        }
        mLastTime = now;
        for (u32 peer = 0; peer < 4; peer++) {
            int count = 0;
            int sumRoundTrip = 0;
            int sumDelta = 0;
            for (int k = 0; k < 8; k++) {
                if (mRecords[peer][k].mRoundTrip != 0) {
                    sumRoundTrip += mRecords[peer][k].mRoundTrip >> 1;
                    count++;
                    sumDelta += mRecords[peer][k].mReplied - mRecords[peer][k].mSent;
                }
            }
            mAverage[peer] = 0;
            mOffset[peer] = 0;
            if (count != 0) {
                mAverage[peer] = sumRoundTrip / count;
                mOffset[peer] = sumDelta / count;
            }
        }
    }
}

bool cNetPingTracker::handle(u32 type, int unused, int sender, cBitStream* stream, int length) {
    sNetMsg8 msg;
    msg.mFirst = 0;
    msg.mSecond = 0;
    if (type != 8) {
        return false;
    }
    if (!readMsg8(&msg, stream, length)) {
        return false;
    }
    if (msg.mSecond == 0) {
        int outId;
        int now;
        getTimeMs(&now);
        msg.mSecond = now;
        u16 mask = 1 << sender;
        sendMsg8(&msg, mpSession, &mask, &outId);
        return true;
    }
    for (int k = 0; k < 8; k++) {
        sNetMsg8* reply = &msg;
        if (reply->mFirst == mRecords[sender][k].mSent) {
            mRecords[sender][k].mReplied = reply->mSecond;
            mRecords[sender][k].mSent = reply->mFirst;
            int now;
            getTimeMs(&now);
            mRecords[sender][k].mRoundTrip = now - reply->mFirst;
            return true;
        }
    }
    return true;
}

void (*gKnetTextCallback)(const char*);

void knetSetTextCallback(void (*callback)(const char*)) {
    gKnetTextCallback = callback;
}

bool sendMsg1(const u8* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg1(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x67 / 32];
    cBitStream stream(buffer, 0x67);
    stream.writeRangeU(1, 0, 0x10);
    stream.writeRangeU(*msg, 0, 4);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg1(u8* msg, cBitStream* s, int length) {
    int start = s->mPosition;
    if (s->readRangeU(0, 0x10) != 1) {
        return false;
    }
    *msg = s->readRangeU(0, 4);
    return length == s->mPosition - start;
}

bool validateMsg1(const u8* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me)) || !maskIsSingle(mask)) {
        return false;
    }
    return *msg < 4;
}

bool maskIsSingle(const u16* mask) {
    u16 bits = *mask;
    return bits == (bits & -(int)bits);
}

bool sendMsg15(sNetMsgEmpty* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg15(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x67 / 32];
    cBitStream stream(buffer, 0x67);
    stream.writeRangeU(15, 0, 0x10);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg15(sNetMsgEmpty* msg, cBitStream* s, int length) {
    int start = s->mPosition;
    if (s->readRangeU(0, 0x10) != 15) {
        return false;
    }
    return length == s->mPosition - start;
}

bool validateMsg15(sNetMsgEmpty* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me)) || !maskIsSingle(mask)) {
        return false;
    }
    return true;
}

bool sendMsg2(const sNetPeer* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg2(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x19F / 32];
    cBitStream stream(buffer, 0x19F);
    stream.writeRangeU(2, 0, 0x10);
    stream.writeHost(msg);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg2(sNetPeer* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 2) {
        return false;
    }
    s->readHost(msg);
    return true;
}

bool validateMsg2(const sNetPeer* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me == session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me)) || !maskIsSingle(mask)) {
        return false;
    }
    return strlen(msg->mName) < 0x18;
}

bool readMsg14(sNetMsg14* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 14) {
        return false;
    }
    msg->mIndex = s->readRangeU(0, 4);
    msg->mFlag = s->readBit();
    return true;
}

bool sendMsg3(const sNetPeerSet* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg3(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x71F / 32];
    cBitStream stream(buffer, 0x71F);
    stream.writeRangeU(3, 0, 0x10);
    stream.writeRangeU(msg->mCount, 0, 4);
    stream.writeBit(0);
    for (u32 i = 0; i < msg->mCount; i++) {
        stream.writeRangeU(msg->mIndex[i], 0, 4);
        stream.writeHost(&msg->mPeers[i]);
    }
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg3(sNetPeerSet* msg, cBitStream* s, int length) {
    int start = s->mPosition;
    if (s->readRangeU(0, 0x10) != 3) {
        return false;
    }
    msg->mCount = s->readRangeU(0, 4);
    if ((u32)msg->mCount >= 4) {
        return false;
    }
    s->readBit();
    for (u32 i = 0; i < msg->mCount; i++) {
        u32 index = s->readRangeU(0, 4);
        if (index >= 4) {
            return false;
        }
        msg->mIndex[i] = index;
        s->readHost(&msg->mPeers[i]);
    }
    return length == s->mPosition - start;
}

bool validateMsg3(const sNetPeerSet* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me))) {
        return false;
    }
    u32 count = msg->mCount;
    if (count > 4) {
        return true;
    }
    for (u32 i = 0; i < count; i++) {
        if (msg->mIndex[i] > 4) {
            return false;
        }
        if (strlen(msg->mPeers[i].mName) > 0x18) {
            return false;
        }
    }
    return true;
}

bool sendMsg4(const char* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg4(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x13F / 32];
    cBitStream stream(buffer, 0x13F);
    stream.writeRangeU(4, 0, 0x10);
    stream.writeBitArray(msg, 0xC0);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg4(char* msg, cBitStream* s, int length) {
    int start = s->mPosition;
    int tag = s->readRangeU(0, 0x10);
    int used = s->mPosition - start;
    if (tag != 4) {
        return false;
    }
    s->readBitArray(msg, length - used);
    return true;
}

bool validateMsg4(const char* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me)) || !maskIsSingle(mask)) {
        return false;
    }
    return strlen(msg) <= 0x18;
}

bool sendMsg5(const sNetMsg5* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg5(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x23F / 32];
    cBitStream stream(buffer, 0x23F);
    stream.writeRangeU(5, 0, 0x10);
    stream.writeBit(0);
    stream.writeRangeU(msg->mIndex, 0, 4);
    stream.writeHost(&msg->mPeer);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg5(sNetMsg5* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 5) {
        return false;
    }
    s->readBit();
    msg->mIndex = s->readRangeU(0, 4);
    s->readHost(&msg->mPeer);
    return true;
}

bool validateMsg5(const sNetMsg5* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me))) {
        return false;
    }
    if (msg->mIndex > 4 || strlen(msg->mPeer.mName) > 0x18) {
        return false;
    }
    return true;
}

bool sendMsg6(const u8* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg6(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x87 / 32];
    cBitStream stream(buffer, 0x87);
    stream.writeRangeU(6, 0, 0x10);
    stream.writeRangeU(*msg, 0, 4);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg6(u8* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 6) {
        return false;
    }
    *msg = s->readRangeU(0, 4);
    return true;
}

bool validateMsg6(const u8* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me))) {
        return false;
    }
    return *msg <= 4;
}

bool sendMsg7(const sNetMsg7* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg7(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x1AF / 32];
    cBitStream stream(buffer, 0x1AF);
    stream.writeRangeU(7, 0, 0x10);
    stream.writeRangeU(msg->mIndex, 0, 4);
    stream.writeBitArray(msg->mName, 0xC0);
    stream.writeAddress(&msg->mAddress);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg7(sNetMsg7* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 7) {
        return false;
    }
    msg->mIndex = s->readRangeU(0, 4);
    s->readBitArray(msg->mName, 0xC0);
    s->readAddress(&msg->mAddress);
    return true;
}

bool validateMsg7(const sNetMsg7* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me > 4) {
        return false;
    }
    if (*mask == 0 || (*mask & (1 << me))) {
        return false;
    }
    if (!maskIsSingle(mask) && me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (msg->mIndex > 4 || strlen(msg->mName) > 0x18) {
        return false;
    }
    return true;
}

bool sendMsg8(const sNetMsg8* msg, cKNETSession* session, const u16* mask, int* out) {
    u32 buffer[0xBF / 32];
    cBitStream stream(buffer, 0xBF);
    int first = msg->mFirst;
    int second = msg->mSecond;
    stream.writeRangeU(8, 0, 0x10);
    stream.writeVarSInt(first);
    if (second == 0) {
        stream.writeBit(0);
    } else {
        stream.writeBit(1);
        stream.writeVarSInt(second);
    }
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg8(sNetMsg8* msg, cBitStream* s, u32 length) {
    int start = s->mPosition;
    int tag = s->readRangeU(0, 0x10);
    if (tag != 8) {
        return false;
    }
    msg->mFirst = s->readVarSInt();
    if (s->readBit() != 0) {
        msg->mSecond = s->readVarSInt();
    } else {
        msg->mSecond = 0;
    }
    u32 used = s->mPosition - start;
    if (used == length) {
        return true;
    }
    return false;
}

bool readMsg11(sNetMsg11* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 11) {
        return false;
    }
    msg->mIndex = s->readRangeU(0, 4);
    s->readBitArray(msg->mName, 0xC0);
    return true;
}

bool readMsg12(char* msg, cBitStream* s, int length) {
    int tag = s->readRangeU(0, 0x10);
    if (tag != 12) {
        return false;
    }
    s->readBitArray(msg, 0xC0);
    return true;
}

bool sendMsg13(sNetMsgEmpty* msg, cKNETSession* session, const u16* mask, int* out) {
    if (!validateMsg13(msg, session, session->mpConnections->getLocalIndex(), mask)) {
        return false;
    }
    u32 buffer[0x67 / 32];
    cBitStream stream(buffer, 0x67);
    stream.writeRangeU(13, 0, 0x10);
    *out = session->sendMode2(mask, &stream, stream.takeBits());
    return true;
}

bool readMsg13(sNetMsgEmpty* msg, cBitStream* s, int length) {
    int start = s->mPosition;
    if (s->readRangeU(0, 0x10) != 13) {
        return false;
    }
    return length == s->mPosition - start;
}

bool validateMsg13(sNetMsgEmpty* msg, cKNETSession* session, u32 me, const u16* mask) {
    if (me != session->mpConnections->mHostIndex) {
        return false;
    }
    if (maskCount(mask) != 1 || (*mask & (1 << me))) {
        return false;
    }
    return true;
}

bool cNetGuaranteedEntry::allocate(const void* data, int bits) {
    u32 bytes = (u32)(bits + 7) >> 3;
    mpData = getGuaranteedPool()->alloc(bytes);
    mBits = bits;
    if (mpData == 0) {
        return false;
    }
    memcpy(mpData, data, bytes);
    return true;
}

void cNetGuaranteedEntry::release() {
    getGuaranteedPool()->free(mpData);
    mpData = 0;
}

bool cNetUnreliableEntry::allocate(const void* data, int bits) {
    u32 bytes = (u32)(bits + 7) >> 3;
    mpData = getPacketPool()->alloc(bytes);
    mBits = bits;
    if (mpData == 0) {
        return false;
    }
    memcpy(mpData, data, bytes);
    return true;
}

void cNetUnreliableEntry::release() {
    getPacketPool()->free(mpData);
    mpData = 0;
}

bool cNetHeldMessageEntry::allocate(const void* data, int bits) {
    u32 bytes = (u32)(bits + 7) >> 3;
    mpData = getGuaranteedOrderedPool()->alloc(bytes);
    if (mpData == 0) {
        return false;
    }
    mBits = bits;
    memcpy(mpData, data, bytes);
    return true;
}

void cNetHeldMessageEntry::release() {
    getGuaranteedOrderedPool()->free(mpData);
    mpData = 0;
    mBits = 0;
}

cNetMessageDispatcher::cNetMessageDispatcher(cKNETSession* session) : mpSession(session), mTimers(getObjectPool()) {
    mpHandlers = 0;
    mHandlerCount = 0;
    mLastBits = 0;
    mLastPeers = 0;
}

int cNetMessageDispatcher::send1(cNetMessage* msg, const u16* mask) {
    if (*mask != 0) {
        u16 targets;
        int pos;
        sScratchStream.mPosition = 0;
        sScratchStream.writeRangeU(msg->getType(), 0, 0x2E);
        msg->write(&sScratchStream);
        int me = mpSession->mpConnections->getLocalIndex();
        targets = *mask;
        int myBit = 1 << me;
        if (targets & myBit) {
            pos = sScratchStream.mPosition;
            sScratchStream.mPosition = 0;
            dispatch(0, me, &sScratchStream);
            sScratchStream.mPosition = pos;
            targets &= ~myBit;
        }
        mLastBits = sScratchStream.mPosition;
        mLastPeers = maskCount(&targets);
        mLastBits = (mLastBits + 0x18) * 6;
        if (targets != 0) {
            return mpSession->sendMode1(&targets, &sScratchStream, sScratchStream.mPosition);
        }
    }
    mLastBits = 0;
    mLastPeers = 0;
    return 0;
}

int cNetMessageDispatcher::send3(cNetMessage* msg, const u16* mask) {
    if (*mask != 0) {
        u16 targets;
        int pos;
        sScratchStream.mPosition = 0;
        sScratchStream.writeRangeU(msg->getType(), 0, 0x2E);
        msg->write(&sScratchStream);
        int me = mpSession->mpConnections->getLocalIndex();
        targets = *mask;
        int myBit = 1 << me;
        if (targets & myBit) {
            pos = sScratchStream.mPosition;
            sScratchStream.mPosition = 0;
            dispatch(0, me, &sScratchStream);
            sScratchStream.mPosition = pos;
            targets &= ~myBit;
        }
        mLastBits = sScratchStream.mPosition;
        mLastPeers = maskCount(&targets);
        mLastBits = (mLastBits + 0x18) * 6;
        if (targets != 0) {
            return mpSession->sendMode3(&targets, &sScratchStream, sScratchStream.mPosition);
        }
    }
    mLastBits = 0;
    mLastPeers = 0;
    return 0;
}

int cNetMessageDispatcher::send0(cNetMessage* msg, const u16* mask) {
    if (*mask != 0) {
        u16 targets;
        int pos;
        sScratchStream.mPosition = 0;
        sScratchStream.writeRangeU(msg->getType(), 0, 0x2E);
        msg->write(&sScratchStream);
        int me = mpSession->mpConnections->getLocalIndex();
        targets = *mask;
        int myBit = 1 << me;
        if (targets & myBit) {
            pos = sScratchStream.mPosition;
            sScratchStream.mPosition = 0;
            dispatch(0, me, &sScratchStream);
            sScratchStream.mPosition = pos;
            targets &= ~myBit;
        }
        mLastBits = sScratchStream.mPosition;
        mLastPeers = maskCount(&targets);
        mLastBits = mLastBits + 0x10;
        if (targets != 0) {
            return mpSession->sendMode0(&targets, &sScratchStream, sScratchStream.mPosition);
        }
    }
    mLastBits = 0;
    mLastPeers = 0;
    return 0;
}

void cNetMessageDispatcher::dispatch(int a, int b, cBitStream* stream) {
    int tag = stream->readRangeU(0, 0x2E);
    for (u32 i = 0; i < mHandlerCount; i++) {
        const sNetHandler* handler = &mpHandlers[i];
        if (tag == handler->mTag) {
            switch (handler->mKind) {
            case 0: {
                void* object = handler->mpRead(stream);
                mpHandlers[i].mpHandle(a, b, object);
                break;
            }
            case 1:
                handler->mpHandleStream(a, b, stream);
                break;
            }
            break;
        }
    }
}

void cNetMessageDispatcher::update(const int* time) {
    tick(time);
}

void cNetMessageDispatcher::tick(const int* time) {
    for (mTimers.first(); mTimers.mList.hasCursor(); mTimers.next()) {
        cNetTimer* timer = *mTimers.current();
        int due = timer->mLast + timer->mInterval;
        if (timer->mEnabled != 0 && *time > due) {
            u16 mask = 0;
            switch (timer->mMaskKind) {
            case 0: {
                sNetMask others = mpSession->mpConnections->getOthers();
                mask = others.mBits;
                break;
            }
            case 1:
                mask |= 1;
                break;
            case 2:
                mask = timer->mMask;
                break;
            }
            if (mask != 0) {
                switch (timer->mSendKind) {
                case 1:
                    send1(timer->getMessage(), &mask);
                    break;
                case 0:
                    send0(timer->getMessage(), &mask);
                    break;
                }
                timer->mEnabled = 0;
                timer->mLast = *time;
            }
        }
    }
}

cNetTimer* netTimerListCurrent(cNetListT<cNetTimer*>& timers) {
    return *timers.current();
}

void cNetMessageDispatcher::notify(int a, int b, cBitStream* stream, int d, int e, int f) {
    dispatch(a, b, stream);
}

void cNetMessageDispatcher::setTable(const sNetHandler* table, u32 count) {
    mpHandlers = table;
    mHandlerCount = count;
}

sNetMask cNetMessageDispatcher::getTargets(int kind) {
    switch (kind) {
    case 0: {
        sNetMask mask;
        mask.mBits = mpSession->mpConnections->mPresentMask;
        return mask;
    }
    case 1:
        return mpSession->mpConnections->getOthers();
    case 2: {
        sNetMask mask;
        mask.mBits = 1 << mpSession->mpConnections->mHostIndex;
        return mask;
    }
    default: {
        sNetMask mask;
        mask.mBits = 0;
        return mask;
    }
    }
}

cNetMessageDispatcher::~cNetMessageDispatcher() {
}
