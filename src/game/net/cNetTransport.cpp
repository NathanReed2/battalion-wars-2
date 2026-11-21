// KNET transport and packet signatures.
#include "game/gtypes.h"
#include "game/net/libc.h"
#include "revolution/OS.h"
#include "game/net/knet_pools.h"
#include "game/net/cNetAddress.h"
#include "game/net/cKNETSession.h"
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

static u32 gKnetCrcTable[256];
// The u8* overload, used by buildFrame and the scratch stream.
inline cBitStream::cBitStream(u8* data, int sizeInBits) {
    mData = data;
    mPosition = 0;
    mSizeInBits = sizeInBits;
}
cNetTransport::cNetTransport()
    : mPackets(getPacketPool()), mGuaranteed(getGuaranteedPool()), mAcks(getPacketPool()), mpFrameBlock(0), mpFrame(0), m150(0),
      m164(0), m168(0), m188(0), m18C(0), m190(0), m194(0), m198(0), m1A0(0), m1A4(0), m270(0) {
    for (int i = 4; --i >= 0;) {
        mpOrderedA[i] = 0;
    }
}

cNetTransport::~cNetTransport() {
}

void cNetTransport::reset(cKNETSession* session) {
    m278 = session;
    m26C = 0;
    m90 = 1;
    m94 = 2;
    m98 = 4;
    m9C = 1;
    mpFrameBlock = (u8*)getObjectPool()->alloc(0x4C0);
    mpFrame = (u8*)(((u32)mpFrameBlock & ~0x1F) + 0x20);
    for (u32 i = 0; i < 4; i++) {
        cNetOrderedList* listA = new cNetOrderedList(getGuaranteedOrderedPool());
        mpOrderedA[i] = listA;
        mOrderedA[i] = -1;
        cNetPeerGapList* listB = new cNetPeerGapList(getGuaranteedOrderedPool());
        mpOrderedB[i] = listB;
        mOrderedB[i] = -1;
        mpBufA[i] = (cNetUnreliableEntry**)getObjectPool()->alloc(0x190);
        mpBufB[i] = (cNetGuaranteedEntry**)getObjectPool()->alloc(0x190);
        mpBufC[i] = (cKNETAckRecord**)getObjectPool()->alloc(0xC8);
        int now;
        getTimeMs(&now);
        mPeerTime[i].mTime = now;
    }
    memset(&m154, 0, 0x118);
    memset(m110, 0, 0x10);
    memset(m120, 0, 0x10);
}

cNetGapList::~cNetGapList() {
    destroyAll();
    mList.freeNodes();
}

void cNetGapList::destroyAll() {
    for (first(); mList.hasCursor(); next()) {
    }
    mList.clear();
}

void cNetTransport::shutdown() {
    dropPeers(sNetMask(0));
    mPackets.mList.freeNodes();
    mGuaranteed.mList.freeNodes();
    mAcks.mList.freeNodes();
    netPoolRelease(mpFrameBlock);
    mpFrame = 0;
    mpFrameBlock = 0;
    for (int i = 4; --i >= 0;) {
        if (mpOrderedA[i]) {
            releasePeer(i);
        }
    }
}

void cNetTransport::releasePeer(int peer) {
    cNetHeldMessageEntry* held = mpOrderedA[peer]->first();
    u32 count = mpOrderedA[peer]->mList.getCount();
    while (count--) {
        held->release();
        held = mpOrderedA[peer]->eraseCurrent();
    }
    mpOrderedA[peer]->mList.freeNodes();
    mpOrderedB[peer]->destroyAll();
    mpOrderedB[peer]->mList.freeNodes();
    netPoolRelease(mpBufA[peer]);
    mpBufA[peer] = 0;
    netPoolRelease(mpBufB[peer]);
    mpBufB[peer] = 0;
    netPoolRelease(mpBufC[peer]);
    mpBufC[peer] = 0;
    delete mpOrderedA[peer];
    mpOrderedA[peer] = 0;
    mOrderedA[peer] = 0;
    delete mpOrderedB[peer];
    mpOrderedB[peer] = 0;
    mOrderedB[peer] = 0;
}

// the peers of mask taken off each queued item; an item left with no peer is released and erased
template <class T>
static inline void dropPeersFrom(cNetList<T>& list, const u16* mask) {
    u32 count = list.mList.getCount();
    if (count) {
        T* item = list.first();
        while (count--) {
            u16 bits = item->mMask;
            u16 drop = *mask;
            if (bits & drop) {
                u16 remaining = bits & ~drop;
                if (remaining == 0) {
                    item->release();
                    item = list.eraseCurrent();
                    continue;
                }
                item->mMask = remaining;
                item->mLowest = maskLowestBit(&item->mMask);
                item->mHighest = maskHighestBit(&item->mMask);
            }
            item = list.next();
        }
    }
}

void cNetTransport::dropPeers(const u16* mask) {
    u32 held;
    dropPeersFrom(mPackets, mask);
    dropPeersFrom(mGuaranteed, mask);
    u32 acks = mAcks.mList.getCount();
    if (acks) {
        cKNETAckRecord* ack = mAcks.first();
        while (acks--) {
            u16 bits = ack->mMask;
            if (bits & *mask) {
                u16 remaining = bits & ~*mask;
                if (remaining == 0) {
                    ack = mAcks.eraseCurrent();
                    continue;
                }
                ack->mMask = remaining;
            }
            ack = mAcks.next();
        }
    }
    m270 = m270 & ~*mask;
    int first = maskLowestBit(mask);
    int last = maskHighestBit(mask);
    for (u32 i = first; i <= last; i++) {
        cNetList<cNetHeldMessageEntry>* heldList = mpOrderedA[i];
        if ((*mask & (1 << i)) && heldList) {
            m140[i].mTime = 0;
            int now;
            getTimeMs(&now);
            mPeerTime[i].mTime = now;
            held = heldList->mList.getCount();
            if (held) {
                cNetHeldMessageEntry* message = heldList->first();
                while (held--) {
                    message->release();
                    message = heldList->eraseCurrent();
                }
            }
            mOrderedA[i] = -1;
            mpOrderedB[i]->destroyAll();
            mOrderedB[i] = -1;
            m110[i] = 0;
            m120[i] = 0;
            m1AC[i] = 0;
            m22C[i] = 0;
            m1EC[i] = 0;
            m21C[i] = 0;
            m1DC[i] = 0;
            m20C[i] = 0;
            m1CC[i] = 0;
            m23C[i] = 0;
            m1FC[i] = 0;
        }
    }
}

// each queued item under every peer bit of its mask, up to limit per peer
template <class T>
static inline void collectByPeer(cNetList<T>& list, T** buffers[4], int* outCounts, u32 limit) {
    u32 counts[4];
    u32 count = list.mList.getCount();
    memset(counts, 0, sizeof(counts));
    if (count != 0) {
        T* item = list.first();
        for (u32 n = 0; n < count; n++) {
            if (item) {
                u32 highest = item->mHighest;
                for (u32 peer = item->mLowest; peer <= highest; peer++) {
                    u32 slot = counts[peer];
                    if (slot != limit && (item->mMask & (1 << peer))) {
                        buffers[peer][counts[peer]++] = item;
                    }
                }
            }
            item = list.next();
        }
    }
    for (int i = 0; i < 4; i++) {
        outCounts[i] = counts[i];
    }
}

void cNetTransport::collectPending() {
    collectByPeer(mPackets, mpBufA, mCountA, 100);
    collectByPeer(mGuaranteed, mpBufB, mCountB, 100);
    collectByPeer(mAcks, mpBufC, mCountC, 50);
}

int cNetTransport::queue(const u16* target, cBitStream* stream, int bits, const int* time, int mode) {
    cNetUnreliableEntry packet;
    cNetGuaranteedEntry guaranteed;
    if (*target == 0) {
        return 0;
    }
    cKNETPendingMessage* entry = mode == 0 ? (cKNETPendingMessage*)&packet : (cKNETPendingMessage*)&guaranteed;
    if (!entry->allocate(stream->mData, bits)) {
        m26C = 1;
        return 0;
    }
    entry->mBits = bits;
    entry->mTime = *time;
    entry->mMask = *target;
    entry->mHighest = maskHighestBit(target);
    entry->mLowest = maskLowestBit(target);
    if (mode == 0) {
        entry->mId = m9C;
        if (!mPackets.append(packet)) {
            entry->release();
            m26C = 1;
            return 0;
        }
        m9C++;
    } else {
        int now = *time;
        if (mode == 1) {
            entry->mId = m90;
            guaranteed.mOrdered = 0;
        } else if (mode == 3) {
            entry->mId = m98;
            guaranteed.mOrdered = 0;
        } else {
            entry->mId = m94;
            guaranteed.mOrdered = 1;
        }
        entry->mTime = now;
        m90 += 4;
        m98 += 4;
        m94 += 4;
        for (u32 peer = entry->mLowest; peer <= entry->mHighest; peer++) {
            if (*target & (1 << peer)) {
                guaranteed.mSendTime[peer].mTime = now;
                if (mode == 3) {
                    guaranteed.mNext[peer] = m120[peer];
                    m120[peer] = entry->mId;
                } else {
                    guaranteed.mNext[peer] = m110[peer];
                    m110[peer] = entry->mId;
                }
            }
        }
        if (!mGuaranteed.append(guaranteed)) {
            entry->release();
            m26C = 1;
            return 0;
        }
    }
    return entry->mId;
}

cKNETPendingMessage::cKNETPendingMessage() {
    mMask = 0;
    mTime = 0;
    mpData = 0;
}

cKNETPendingMessage::cKNETPendingMessage(const cKNETPendingMessage& other)
    : mId(other.mId), mMask(other.mMask), mHighest(other.mHighest), mLowest(other.mLowest), mTime(other.mTime),
      mpData(other.mpData), mBits(other.mBits) {
}

cBitStream::cBitStream(void* data, int sizeInBits) {
    u8* bytes = (u8*)data;
    mData = bytes;
    mPosition = 0;
    mSizeInBits = sizeInBits;
}

sNetMask cNetTransport::getPending(u32 id) {
    sNetMask result;
    u32 count = mGuaranteed.mList.getCount();
    if (count == 0) {
        result.mBits = 0;
        return result;
    }
    mGuaranteed.first();
    for (u32 i = 0; i < count - 1; i++) {
        mGuaranteed.next();
    }
    if (id > ((cNetGuaranteedEntry*)mGuaranteed.mList.last())->mId) {
        result.mBits = 0;
        return result;
    }
    cNetGuaranteedEntry* entry = mGuaranteed.first();
    if (id < entry->mId) {
        result.mBits = 0;
        return result;
    }
    while (count--) {
        if (entry->mId == id) {
            result.mBits = entry->mMask;
            return result;
        }
        entry = mGuaranteed.next();
    }
    result.mBits = 0;
    return result;
}

sNetMask cNetTransport::takePending(u32 id) {
    sNetMask result;
    result.mBits = 0;
    u32 count = mGuaranteed.mList.getCount();
    if (count == 0) {
        return result;
    }
    mGuaranteed.first();
    for (u32 i = 0; i < count - 1; i++) {
        mGuaranteed.next();
    }
    if (id > ((cNetGuaranteedEntry*)mGuaranteed.mList.last())->mId) {
        return result;
    }
    cNetGuaranteedEntry* entry = mGuaranteed.first();
    if (id < entry->mId) {
        return result;
    }
    while (count--) {
        if (entry->mId == id) {
            result.mBits = entry->mMask;
            entry->release();
            mGuaranteed.eraseCurrent();
            return result;
        }
        entry = mGuaranteed.next();
    }
    return result;
}

cKNETAckRecord* cNetTransport::findAck(u32 id, int peer) {
    u32 count = mAcks.mList.getCount();
    if (count == 0) {
        return 0;
    }
    cKNETAckRecord* ack = mAcks.first();
    while (count--) {
        if (ack && ack->mId == id && (ack->mMask & (1 << peer))) {
            return ack;
        }
        ack = mAcks.next();
    }
    return 0;
}

void cNetTransport::acknowledge(u32 id, int peer) {
    u32 bit;
    u32 count = mGuaranteed.mList.getCount();
    if (count == 0) {
        return;
    }
    mGuaranteed.first();
    for (u32 i = 0; i < count - 1; i++) {
        mGuaranteed.next();
    }
    if (id > ((cNetGuaranteedEntry*)mGuaranteed.mList.last())->mId) {
        return;
    }
    cNetGuaranteedEntry* entry = mGuaranteed.first();
    if (id < entry->mId) {
        return;
    }
    bit = 1 << peer;
    while (count--) {
        if (entry->mId == id && maskAnd(&entry->mMask, bit)) {
            entry->mMask &= ~bit;
            if (entry->mMask == 0) {
                entry->release();
                mGuaranteed.eraseCurrent();
            }
            return;
        }
        entry = mGuaranteed.next();
    }
}

void cNetTransport::sendFrame(int peer, const int* time) {
    cNetGuaranteedEntry* due[100];
    int needPackets = 0;
    int needGuaranteed = 0;
    int needAcks = 0;
    int dueCount = 0;
    static int sFirstFrame = m270 & (1 << peer);
    if (!sFirstFrame) {
        if (*time - mPeerTime[peer].mTime < 50) {
            return;
        }
    }
    if (mCountA[peer] != 0) {
        cNetUnreliableEntry** end = mpBufA[peer] + mCountA[peer];
        if (*time > end[-1]->mTime) {
            needPackets = 1;
        }
    }
    u32 countB = mCountB[peer];
    if (countB != 0) {
        cNetGuaranteedEntry** listB = mpBufB[peer];
        for (u32 i = 0; i < countB; i++) {
            cNetGuaranteedEntry* entry = listB[i];
            if (entry->mSendTime[peer].mTime - *time < 0) {
                due[dueCount++] = entry;
            }
        }
        if (dueCount != 0) {
            needGuaranteed = 1;
            if (mCountA[peer] != 0) {
                needPackets = 1;
            }
        }
    }
    u32 countC = mCountC[peer];
    if (countC != 0) {
        cKNETAckRecord** listC = mpBufC[peer];
        if (needPackets || needGuaranteed) {
            needAcks = 1;
        } else {
            for (u32 i = 0; i < countC; i++) {
                if (listC[i]->mTime < *time) {
                    needAcks = 1;
                    break;
                }
            }
        }
    }
    if (!sFirstFrame && needPackets && !needGuaranteed && !needAcks) {
        if (*time - mPeerTime[peer].mTime < 83) {
            return;
        }
    }
    if (needPackets || needGuaranteed || needAcks) {
        buildFrame(peer, needPackets, mpBufA[peer], mCountA[peer], needGuaranteed, due, dueCount, needAcks,
                   mpBufC[peer], mCountC[peer], time);
        mPeerTime[peer].mTime = *time;
        if (sFirstFrame) {
            m270 = m270 & ~(1 << peer);
        }
    }
}

// the stream's cursor, in bits
static inline int positionOf(const cBitStream& stream) {
    return stream.mPosition;
}

void cNetTransport::buildFrame(int peer, int unusedA, cNetUnreliableEntry** packets, u32 packetCount, int unusedB,
                              cNetGuaranteedEntry** guaranteed, u32 guaranteedCount, int unusedC, cKNETAckRecord** acks,
                              u32 ackCount, const int* time) {
    int mark;
    u32 i;
    int sigPos = -1;
    bool firstEntry;
    int lastIdG;
    int lastNext;
    int headerBytes;
    cBitStream stream(mpFrame, 0x2400);
    int useSig = m278->usesSignature();
    if (m1AC[peer] == 0) {
        m1AC[peer] = 1;
        m1BC[peer].mTime = *time;
    }
    stream.writeBit(0);
    stream.writeBits(0, 6);
    headerBytes = 1;
    if (useSig) {
        sigPos = stream.mPosition;
        sNetSig placeholder;
        stream.writeBitArray(&placeholder, 0x48);
        headerBytes = 10;
    }
    m258 += stream.mPosition;
    mark = positionOf(stream);

    // acknowledgements
    int lastId = 0;
    for (i = 0; i < ackCount; i++) {
        if (i == 0) {
            lastId = acks[0]->mId;
        }
        if (stream.mPosition + 0x66 > 0x2400) {
            break;
        }
        stream.writeBit(1);
        if (i == 0) {
            stream.writeVarUInt(lastId);
        } else {
            stream.writeVarSInt(acks[i]->mId - lastId);
            lastId = acks[i]->mId;
        }
        if (*time >= acks[i]->mExpire) {
            mAcks.mList.mCursor = (sListNode*)((u8*)acks[i] - 8);
            mAcks.eraseCurrent();
        } else {
            acks[i]->mTime = *time + 100;
        }
    }
    stream.writeBit(0);
    m1EC[peer] += stream.mPosition - mark;
    m254 += stream.mPosition - mark;
    mark = positionOf(stream);

    // guaranteed messages
    firstEntry = true;
    lastIdG = 0;
    lastNext = 0;
    for (i = 0; i < guaranteedCount; i++) {
        if (stream.mPosition + guaranteed[i]->mBits + 0xAF > 0x2400) {
            break;
        }
        stream.writeBit(1);
        if (firstEntry) {
            stream.writeVarUInt(guaranteed[i]->mId);
            stream.writeVarSInt(guaranteed[i]->mNext[peer] - guaranteed[i]->mId);
            firstEntry = false;
            lastIdG = guaranteed[i]->mId;
            lastNext = guaranteed[i]->mNext[peer];
        } else {
            stream.writeVarSInt(guaranteed[i]->mId - lastIdG);
            lastIdG = guaranteed[i]->mId;
            stream.writeVarSInt(guaranteed[i]->mNext[peer] - lastNext);
            lastNext = guaranteed[i]->mNext[peer];
        }
        stream.writeBit(0);
        stream.writeBit(1);
        stream.writeVarUInt(guaranteed[i]->mBits - 1);
        stream.writeBitArray(guaranteed[i]->mpData, guaranteed[i]->mBits);
        m1DC[peer] += guaranteed[i]->mBits;
        int late = *time - guaranteed[i]->mSendTime[peer].mTime;
        if (late < 0) {
            late = 0;
        }
        guaranteed[i]->mSendTime[peer].mTime = (*time - late) + 250;
    }
    stream.writeBit(0);
    m250 += stream.mPosition - mark;
    mark = positionOf(stream);

    // packets
    int peerBit = 1 << peer;
    for (i = 0; i < packetCount; i++) {
        if (stream.mPosition + packets[i]->mBits + 0x8A > 0x2400) {
            break;
        }
        stream.writeBit(1);
        if (i == 0) {
            stream.writeVarUInt(packets[0]->mId);
        }
        stream.writeBit(1);
        stream.writeBit(0);
        stream.writeVarUInt(packets[i]->mBits - 1);
        stream.writeBitArray(packets[i]->mpData, packets[i]->mBits);
        m1CC[peer] += packets[i]->mBits;
        packets[i]->mMask &= ~peerBit;
        if (packets[i]->mMask == 0) {
            packets[i]->release();
            mPackets.mList.mCursor = (sListNode*)((u8*)packets[i] - 8);
            mPackets.eraseCurrent();
        }
    }
    stream.writeBit(0);
    m24C += stream.mPosition - mark;
    stream.writeBit(1);
    stream.writeBit(0);
    stream.writeBit(1);
    u32 bytes = (stream.mPosition + 7) >> 3;
    if (useSig) {
        stream.writeBits(0, 7);
        sNetSig sig;
        sig.compute(mpFrame + headerBytes, bytes - headerBytes);
        stream.mPosition = sigPos;
        stream.writeBitArray(&sig, 0x48);
    }
    if (m278->isPacketLogged(peer)) {
        m278->logSentPacket(mpFrame + headerBytes, bytes - headerBytes);
    }
    int total = m154 + bytes;
    m154 = total;
    m15C = bytes + m15C + 0x1C;
    m180 += bytes;
    m1FC[peer] += 0xE0;
    m278->send(peer, mpFrame, bytes, total);
}

sNetSig::sNetSig() {
    for (int i = 0; i < 9; i++) {
        mBytes[i] = 0;
    }
}

int cNetTransport::receive(int peer, void* data, u32 length) {
    cBitStream stream(data, 0x2400);
    int useSig = m278->usesSignature();
    int now = m278->m60;
    m140[peer].mTime = now;
    m158 += length;
    m160 += length + 0x1C;
    m184 += length + 0x1C;
    if (stream.readBit() != 0) {
        m178++;
        return 0;
    }
    if (stream.readBits(6) != 0) {
        m178++;
        return 0;
    }
    u32 headerBytes = 1;
    sNetSig expected;
    if (useSig) {
        stream.readBitArray(&expected, 0x48);
        headerBytes = 10;
    }
    int rejected;
    if (m278->checkPeerPacket(peer, rejected) == 1) {     // rejected is unset here

        int valid = 1;
        if (useSig) {
            sNetSig actual;
            actual.compute((u8*)data + headerBytes, length - headerBytes);
            if (length <= headerBytes || actual != expected) {
                valid = 0;
            }
        }
        if (!valid) {
            m278->setPeerState(peer, 2);
        }
    }
    if (m278->isPacketLogged(peer)) {
        m278->logReceivedPacket(peer, (u8*)data + headerBytes, length - headerBytes);
    }
    if (useSig) {
        sNetSig actual;
        actual.compute((u8*)data + headerBytes, length - headerBytes);
        if (length <= headerBytes || actual != expected) {
            rejected = m178++;
            if (m278->checkPeerPacket(peer, rejected) == 2) {
                m17C++;
            }
            return 0;
        }
    }

    // acknowledgements
    int index = 0;
    int id = 0;
    while (stream.readBit() != 0) {
        if (index == 0) {
            id = stream.readVarUInt();
        } else {
            id += stream.readVarSInt();
        }
        index++;
        acknowledge(id, peer);
    }

    // guaranteed messages
    bool first = true;
    int msgId = 0;
    int msgAfter = 0;
    while (stream.readBit() != 0) {
        if (first) {
            first = false;
            msgId = stream.readVarUInt();
            msgAfter = msgId + stream.readVarSInt();
        } else {
            msgId += stream.readVarSInt();
            msgAfter += stream.readVarSInt();
        }
        stream.readBit();
        stream.readBit();
        int bits = stream.readVarUInt() + 1;
        int next = bits + stream.mPosition;
        if (!(msgId & 3)) {
            receiveUnordered(msgId, msgAfter, peer, &stream, bits);
        } else {
            receiveOrdered(msgId, msgAfter, peer, &stream, bits);
        }
        m21C[peer] += bits;
        cKNETAckRecord* ack = findAck(msgId, peer);
        if (ack == 0) {
            cKNETAckRecord record;
            record.mExpire = now + 0xA6;
            record.mTime = now;
            record.mHighest = peer;
            record.mLowest = peer;
            record.mMask = 1 << peer;
            record.mId = msgId;
            if (!mAcks.append(record)) {
                m26C = 1;
            }
        } else {
            ack->mExpire = now + 0xA6;
            ack->mTime = now;
        }
        stream.mPosition = next;
    }

    // packets
    int count = 0;
    int packetId = 0;
    while (stream.readBit() != 0) {
        if (count == 0) {
            packetId = stream.readVarUInt();
        }
        stream.readBit();
        stream.readBit();
        int bits = stream.readVarUInt() + 1;
        int next = bits + stream.mPosition;
        m278->forward0(packetId, peer, &stream, bits);
        count++;
        m20C[peer] += bits;
        stream.mPosition = next;
    }
    stream.readBit();
    stream.readBit();
    stream.readBit();
    m174++;
    m23C[peer] += 0xE0;
    return 1;
}

void cNetTransport::tick(const int* time) {
    const int& now = *time;
    if (now >= m168 + 1000) {
        if (m164 == 0) {
            m164 = *time;
            m168 = *time + 1;
        }
        m168 += 1000;
        m16C = 0.9f * m16C + 0.1f * (f32)m180;
        m170 = 0.9f * m170 + 0.1f * (f32)m184;
        m184 = 0;
        m180 = 0;
        m25C = 0.9f * m25C + 0.1f * (f32)m24C / 8.0f;
        m260 = 0.9f * m260 + 0.1f * (f32)m250 / 8.0f;
        m264 = 0.9f * m264 + 0.1f * (f32)m254 / 8.0f;
        m268 = 0.9f * m268 + 0.1f * (f32)m258 / 8.0f;
        m24C = 0;
        m250 = 0;
        m254 = 0;
        m258 = 0;
    }
    collectPending();
    for (u32 peer = 0; peer < 4; peer++) {
        sendFrame(peer, time);
    }
    if (m26C) {
        m278->onLeave();
    }
}

static u32 reverseBits(u32 value, u32 bits) {
    u32 result = 0;
    for (u32 i = 0; i < bits; i++) {
        result = (result << 1) | (value & 1);
        value >>= 1;
    }
    return result;
}

void cNetTransport::receiveOrdered(u32 id, u32 after, int peer, cBitStream* stream, int bits) {
    if (mOrderedA[peer] == -1) {
        mOrderedA[peer] = after;
    }
    if (id > mOrderedA[peer]) {
        if (after != mOrderedA[peer]) {
            u32 count = mpOrderedA[peer]->mList.getCount();
            cNetHeldMessageEntry* held = mpOrderedA[peer]->first();
            while (count--) {
                if (held->mId == id) {
                    return;
                }
                held = mpOrderedA[peer]->next();
            }
            u8 data[0x40C];     // a whole message, as sScratchStream's buffer (the frame needs > 0x404)
            stream->readBitArray(data, bits);
            cNetHeldMessageEntry message;
            message.mId = id;
            message.mAfter = after;
            message.mpData = 0;
            if (!message.allocate(data, bits)) {
                m26C = 1;
                return;
            }
            if (!mpOrderedA[peer]->append(message)) {
                message.release();
                m26C = 1;
            }
        } else {
            if (id & 1) {
                m278->forward1(id, peer, stream, bits);
            } else {
                m278->dispatch(id, peer, stream, bits);
            }
            mOrderedA[peer] = id;
            for (;;) {
                u32 count = mpOrderedA[peer]->mList.getCount();
                if (count == 0) {
                    break;
                }
                cNetHeldMessageEntry* held = mpOrderedA[peer]->first();
                bool found = false;
                while (count--) {
                    if (held->mAfter == id) {
                        cBitStream replay(held->mpData, held->mBits + 64);
                        id = held->mId;
                        mpOrderedA[peer]->eraseCurrent();
                        mOrderedA[peer] = id;
                        if (id & 1) {
                            m278->forward1(id, peer, &replay, held->mBits);
                        } else {
                            m278->dispatch(id, peer, &replay, held->mBits);
                        }
                        held->release();
                        found = true;
                        break;
                    }
                    held = mpOrderedA[peer]->next();
                }
                if (!found) {
                    break;
                }
            }
        }
    }
}

void cNetTransport::receiveUnordered(u32 id, u32 after, int peer, cBitStream* stream, int bits) {
    bool done = false;
    if (mOrderedB[peer] == -1) {
        mOrderedB[peer] = after;
    }
    if (id <= mOrderedB[peer]) {
        done = true;
    } else if (after != mOrderedB[peer]) {
        u32 count = mpOrderedB[peer]->mList.getCount();
        sNetSeqGap* gap = mpOrderedB[peer]->first();
        while (count--) {
            if (gap->mId == id) {
                done = true;
                break;
            }
            gap = mpOrderedB[peer]->next();
        }
        if (!done) {
            sNetSeqGap record;
            record.mId = id;
            record.mAfter = after;
            if (!mpOrderedB[peer]->append(record)) {
                m26C = 1;
                return;
            }
        }
    } else {
        mOrderedB[peer] = id;
        for (;;) {
            bool found;
            u32 count = mpOrderedB[peer]->mList.getCount();
            if (count == 0) {
                break;
            }
            sNetSeqGap* gap = mpOrderedB[peer]->first();
            found = false;
            while (count--) {
                if (gap->mAfter == id) {
                    id = gap->mId;
                    mpOrderedB[peer]->eraseCurrent();
                    mOrderedB[peer] = id;
                    found = true;
                    break;
                }
                gap = mpOrderedB[peer]->next();
            }
            if (!found) {
                break;
            }
        }
    }
    if (!done) {
        m278->forward1(id, peer, stream, bits);
    }
}

void sNetSig::compute(const u8* data, int length) {
    static int sTableStale = 1;
    if (sTableStale) {
        for (u32 i = 0; i <= 255; i++) {
            u32 r = reverseBits(i, 8) << 24;
            for (int k = 0; k < 8; k++) {
                r = (r << 1) ^ ((r >> 31) ? 0x04C11DB7 : 0);
            }
            gKnetCrcTable[i] = reverseBits(r, 32);
        }
        sTableStale = 0;
    }
    u32 crc = 0;
    for (int n = length; n != 0; n--) {
        crc = (crc >> 8) ^ gKnetCrcTable[(crc & 0xFF) ^ *data++];
    }
    *(u32*)mBytes = crc;
    for (int i = 4; i < 9; i++) {
        mBytes[i] = 0;
    }
}

bool sNetSig::operator==(const sNetSig& other) const {
    for (int i = 0; i < 9; i++) {
        if (mBytes[i] != other.mBytes[i]) {
            return false;
        }
    }
    return true;
}

