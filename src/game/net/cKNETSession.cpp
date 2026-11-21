// KNET, the network layer of Battalion Wars 2: peer address, pool setup and the session object.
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
#include "game/net/cNetMessageDispatcher.h"
#include "game/kuju_ps.h"
#include "game/sLockedCache.h"
#include "game/cViewer.h"
#include "revolution/OS.h"

cNetPool* gKnetObjectPool;
cNetPool* gKnetPacketPool;
cNetPool* gKnetGuaranteedPool;
cNetPool* gKnetGuaranteedOrderedPool;
u8 gKnetPoolsReady;
cNetAllocator* gKnetAllocator;

cNetAddress::cNetAddress() {
}

const u8* cNetAddress::getFirst() const {
    return mFirst;
}

const u8* cNetAddress::getSecond() const {
    return mSecond;
}

void cNetAddress::setFirst(const u8* src) {
    memcpy(mFirst, src, 4);
}

void cNetAddress::setSecond(const u8* src) {
    memcpy(mSecond, src, 4);
}

u16 cNetAddress::getPort() const {
    return mPort;
}

void cNetAddress::setPort(u16 port) {
    mPort = port;
}

u16 cNetAddress::getSlot() const {
    return mSlot;
}

void cNetAddress::setSlot(u16 slot) {
    mSlot = slot;
}

void cNetAddress::setFrom(const cNetAddress* src, const u8* owner) {
    if (memcmp(this, src, 4) != 0) {
        mPort = 0;
    }
    mSlot = *(const u16*)(owner + 0x42);
    memcpy(this, src, 4);
    memcpy(mSecond, src->mSecond, 4);
}

bool cNetAddress::equals(const cNetAddress* other) const {
    bool same = false;
    if (memcmp(other, this, 4) == 0 && memcmp(other->mSecond, mSecond, 4) == 0 && other->mPort == mPort &&
        other->mSlot == mSlot) {
        same = true;
    }
    return same;
}

void cNetAddress::copy(const cNetAddress* src) {
    memcpy(mFirst, src->mFirst, 4);
    memcpy(mSecond, src->mSecond, 4);
    mPort = src->mPort;
    mSlot = src->mSlot;
}

cNetPool* getObjectPool() {
    return gKnetObjectPool;
}

cNetPool* getPacketPool() {
    return gKnetPacketPool;
}

cNetPool* getGuaranteedPool() {
    return gKnetGuaranteedPool;
}

cNetPool* getGuaranteedOrderedPool() {
    return gKnetGuaranteedOrderedPool;
}

void createPools(cNetAllocator* allocator) {
    gKnetAllocator = allocator;
    gKnetObjectPool = new (gKnetAllocator) cNetPool(0x10000, "KNETObjectPool", gKnetAllocator);
    gKnetPacketPool = new (gKnetAllocator) cNetPool(0xC000, "KNETPacketPool", gKnetAllocator);
    gKnetGuaranteedPool = new (gKnetAllocator) cNetPool(0x10000, "KNETGuaranteedPool", gKnetAllocator);
    gKnetGuaranteedOrderedPool = new (gKnetAllocator) cNetPool(0x19000, "KNETGuaranteedOrderedPool", gKnetAllocator);
    gKnetAllocator->alloc(0x10);
    gKnetPoolsReady = 1;
}

void destroyPools() {
    gKnetObjectPool->~cNetPool();
    gKnetAllocator->free(gKnetObjectPool, 0x10);
    gKnetObjectPool = 0;
    gKnetPacketPool->~cNetPool();
    gKnetAllocator->free(gKnetPacketPool, 0x10);
    gKnetPacketPool = 0;
    gKnetGuaranteedPool->~cNetPool();
    gKnetAllocator->free(gKnetGuaranteedPool, 0x10);
    gKnetGuaranteedPool = 0;
    gKnetGuaranteedOrderedPool->~cNetPool();
    gKnetAllocator->free(gKnetGuaranteedOrderedPool, 0x10);
    gKnetGuaranteedOrderedPool = 0;
    gKnetAllocator = 0;
    gKnetPoolsReady = 0;
}

cKNETSession::cKNETSession(cNetAllocator* allocator) : m60(0), mA4(0), mA8(0) {
    mpAllocator = allocator;
    createPools(allocator);
    mState = 0;
    m10 = 0;
    mpObjects = new cNetTransport;
    mpConnections = new cNetConnectionManager;
    mpPackets = new cNetPingTracker;
    mp88 = 0;
    mp8C = 0;
    m9C = 0;
    mA4 = 0;
    mA8 = 0;
    mAC = 1;
    mNotClosed = 1;
    mA0 = 0;
    memset(&m1C, 0, 0x30);
    mName2[0] = 0;
    mState = 0;
    m10 = 0;
    mStatus = 0;
}

cKNETSession::~cKNETSession() {
    delete mpObjects;
    netPoolRelease(mpConnections);
    delete mpPackets;
    destroyPools();
}

void cKNETSession::reset(int mode) {
    mA0 = 0;
    memset(&m1C, 0, 0x30);
    mName2[0] = 0;
    mState = 0;
    m10 = 0;
    mStatus = 0;
    mpConnections->init(this);
    mpObjects->reset(this);
    mpPackets->reset(this);
    mStatus = 0;
    mStatusArg = 0;
}

void cKNETSession::shutdownAndReset() {
    shutdown();
    reset(0);
}

void cKNETSession::shutdown() {
    if ((unsigned)(mState - 1) <= 1) {
        mState = 3;
        int time;
        getTimeMs(&time);
        update(&time);
    }
    onShutdown();
    mpObjects->shutdown();
    mpConnections->clearMasks();
    mpPackets->shutdown();
}

void cKNETSession::onShutdown() {
}

void cKNETSession::begin(const sNetHostInfo* info) {
    m1C = 0x30;
    mAddress.copy(&info->mAddress);
    strcpy(mName, info->mpName);
    strcpy(mName2, info->mpName2);
    m44 = info->m4;
    m48 = info->m18;
    m49 = info->m19;
    m4A = info->m1A;
    mState = 1;
    m10 = 0;
    m9C = 1;
}

void cKNETSession::stop() {
    mState = 3;
    m10 = 0;
    m9C = 0;
}

void cKNETSession::setInfo(const sNetHostInfo* info, const sNetHostExtra* extra) {
    m44 = info->m4;
    if (extra) {
        m4C = *extra;
    } else {
        m4C.mFlags[1] = 0xFF;
        m4C.mFlags[0] = 0xFF;
        m4C.mFlags[2] = 0xFF;
        m4C.mName[0] = 0;
    }
}

void cKNETSession::join(const sNetHostInfo* info, const sNetJoinInfo* __restrict peer) {
    mAddress.copy(&peer->mAddress);
    m44 = info->m4;
    m49 = peer->m2A;
    m48 = peer->m29;
    m4A = peer->m2B;
    strcpy(mName, peer->mName);
    m1C = 0x30;
    mAddress2.copy(&info->mAddress);
    strcpy(mName2, info->mpName2);
    mState = 4;
    m10 = 0;
    m9C = 0;
}

void cKNETSession::setFlags(u8 a, u8 b) {
    m49 = b;
    m48 = a;
    notifyChanges(0, 1);
}

void cKNETSession::notifyChanges(int a, int b) {
}

void cKNETSession::update(const int* time) {
    if (mStatus == 0) {
        m60 = *time;
        if (mState == 2) {
            mpConnections->update(time);
        } else if (mState == 5) {
            mpConnections->update(time);
        }
        mpPackets->tick();
        mpObjects->tick(time);
        mPrevState = mState;
    }
}

void cKNETSession::connectPeer(int index) {
    mpConnections->connect(index);
}

int cKNETSession::sendMode2(const u16* target, cBitStream* stream, int bits) {
    int time;
    getTimeMs(&time);
    if (*target == 0) {
        return 0;
    }
    return mpObjects->queue(target, stream, bits, &time, 2);
}

int cKNETSession::sendMode1(const u16* target, cBitStream* stream, int bits) {
    int time;
    getTimeMs(&time);
    if (*target == 0) {
        return 0;
    }
    return mpObjects->queue(target, stream, bits, &time, 1);
}

int cKNETSession::sendMode3(const u16* target, cBitStream* stream, int bits) {
    int time;
    getTimeMs(&time);
    if (*target == 0) {
        return 0;
    }
    return mpObjects->queue(target, stream, bits, &time, 3);
}

int cKNETSession::sendMode0(const u16* target, cBitStream* stream, int bits) {
    int time;
    getTimeMs(&time);
    if (*target == 0) {
        return 0;
    }
    return mpObjects->queue(target, stream, bits, &time, 0);
}

void cKNETSession::forward1(int a, int b, cBitStream* c, int d) {
    if (mp88) {
        mp88->notify(a, b, c, d, 1, 1);
    }
}

void cKNETSession::forward0(int a, int b, cBitStream* c, int d) {
    if (mp88) {
        mp88->notify(a, b, c, d, 0, 0);
    }
}

// the packet handlers get the message first, then the connection manager
int cKNETSession::dispatch(int a, int sender, cBitStream* stream, int length) {
    int position = stream->mPosition;
    int type = stream->readRangeU(0, 16);
    stream->mPosition = position;
    u32 handled = mpPackets->handle(type, a, sender, stream, length);
    if (handled != 1) {
        handled = mpConnections->handleMessage(type, a, sender, stream, length);
        return handled == 1 ? (int)handled : handled;
    }
    return handled;
}

void cKNETSession::setStatus(int status, int arg) {
    mStatus = status;
    mStatusArg = arg;
}

void cKNETSession::onLeave() {
    mpConnections->dropAll();
    mStatus = 6;
    mStatusArg = 10;
}

void getTimeMs(int* out) {
    long long time = OSGetTime();
    long long ticksPerMs = OS_BUS_CLOCK_SPEED / 4 / 1000;
    *out = (int)(time / ticksPerMs) & 0x7FFFFFFF;
}

void cKNETSession::stopAndDestroy() {
    mpConnections->dropAll();
    shutdown();
    reset(0);
}

int cKNETSession::getDefaultId() {
    return 0x29A;
}

void cKNETSession::onPeerNamed(int index, const char* name) {
}

int cKNETSession::isShutdownComplete() {
    return 1;
}

bool cKNETSession::isHost() const {
    return m44 == 0;
}
