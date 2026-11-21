// KNET connection manager.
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

u32 gKnetJoinedFlags[2];

void cNetConnectionManager::init(cKNETSession* owner) {
    mpOwner = owner;
    mLocalIndex = 0x29A;
    mHostIndex = 0;
    mPresentMask = 0;
    mPendingMask = 0;
    mState = 0;
    mJoinState = 0;
    m120 = 8;
    m44 = 0;
    mJoinMask = 0;
    m54 = 0;
    m56 = 0;
    m58 = 0;
    memset(m5C, 0, 0x10);
    mJoinIndex = 0x29A;
    m4C = 0;
    mJoinDeadline = 0;
    memset(mPeers, 0, 0xA0);
    memset(&m10C, 0, 4);
    m12C = 0;
    gKnetJoinedFlags[0] = 0;
    m144 = 0;
}

void cNetConnectionManager::clearMasks() {
    mJoinMask = 0;
    mPresentMask = 0;
    mPendingMask = 0;
    m54 = 0;
    m56 = 0;
    m58 = 0;
}

void cNetConnectionManager::clientUpdate(const int* time) {
    bool fail = false;
    int failStatus = 10;
    switch (mState) {
    case 0:
        if (m120 != 0) {
            mDeadline = *time + 40000;
        } else if (*time > mDeadline) {
            fail = true;
            failStatus = 4;
        }
        mpOwner->pollHostConnection(mHostIndex);
        break;
    case 1:
        if (mpOwner->pollHostConnection(mHostIndex) == 0) {
            return;
        }
        {
            sNetPeer self;
            strcpy(self.mName, mpOwner->mName2);
            self.mId = mpOwner->getDefaultId();
            mpOwner->getLocalAddress(&self.mAddress);
            mState = 2;
            u16 mask = 1 << mHostIndex;
            fail = !sendMsg2(&self, mpOwner, &mask, &m124);
            failStatus = 4;
        }
        break;
    case 2:
        if (m120 == 1) {
            mDeadline = *time + 40000;
        } else if (*time > mDeadline) {
            fail = true;
            failStatus = 4;
        }
        if (mpOwner->mpObjects->getPending(m124).mBits == 0) {
            mState = 3;
            mDeadline = *time + 40000;
        }
        break;
    case 3:
        if (m120 == 2) {
            mDeadline = *time + 40000;
        } else if (*time > mDeadline) {
            fail = true;
            failStatus = 4;
        }
        break;
    case 4:
        if (m54 == 0) {
            memset(m5C, 0, 0x10);
            mState = 5;
        }
        break;
    case 5:
        if (m120 == 4) {
            mDeadline = *time + 33000;
        }
        if (m58 == 0) {
            mState = 6;
        } else if (*time > mDeadline) {
            fail = true;
            failStatus = 3;
        }
        break;
    case 6:
        if (m120 == 5) {
            mDeadline = *time + 40000;
        } else if (*time > mDeadline) {
            fail = true;
            failStatus = 4;
        }
        break;
    case 7:
        checkTimeouts();
        break;
    case 8:
    default:
        break;
    }
    if (fail) {
        mpOwner->setStatus(3, failStatus);
        mState = 8;
        removePeer(mHostIndex);
        mHostIndex = 0;
        for (u32 i = 0; i < 4; i++) {
            if (m5C[i] != 0) {
                mpOwner->mpObjects->takePending(m5C[i]);
            }
        }
        memset(m5C, 0, 0x10);
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onClosed();
        }
    }
}

void cNetConnectionManager::dropAll() {
    if (mState != 8) {
        for (u32 i = 0; i < 4; i++) {
            int bit = 1 << i;
            if ((mPresentMask & bit) && i != mLocalIndex) {
                u16 mask = bit;
                mpOwner->disconnectPeers(&mask);
                removePeer(i);
            }
        }
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onClosed();
        }
        mState = 8;
    }
}

void cNetConnectionManager::checkTimeouts() {
    u16 gone;
    int limit;
    int bit;
    u32 i;
    bool dropped;
    gone = 0;
    limit = mpOwner->m60 - 300000;
    dropped = false;
    if (mLocalIndex != mHostIndex && !(mPresentMask & (1 << mHostIndex))) {
        dropped = true;
    }
    for (i = 0; i < 4; i++) {
        if (i != mLocalIndex) {
            bit = 1 << i;
            if (mPresentMask & bit) {
                if (mpOwner->mpObjects->m140[i].mTime < limit) {
                    if (m10C.v[i] > 300000) {
                        if (mHostIndex != mLocalIndex && m10C.v[mHostIndex] < 60000) {
                            dropped = true;
                        } else {
                            gone |= bit;
                        }
                    }
                }
            }
        }
    }
    if (gone != 0 || dropped) {
        if (mLocalIndex != mHostIndex && (gone & (1 << mHostIndex))) {
            dropped = true;
        }
        if (dropped) {
            dropAll();
            mpOwner->setStatus(7, 6);
            return;
        }
        for (u32 i = 0; i < 4; i++) {
            bit = 1 << i;
            if (gone & bit) {
                u16 mask = bit;
                mpOwner->disconnectPeers(&mask);
                removePeer(i);
                removePeerCleanup(i);
            }
        }
    }
}

void cNetConnectionManager::kickPeer(int index) {
    u16 mask = 1 << index;
    mpOwner->disconnectPeers(&mask);
    removePeer(index);
    removePeerCleanup(index);
}

void cNetConnectionManager::connect(int index) {
    int id = 0;
    int bit = 1 << index;
    u16 mask = bit;
    u16 gone;
    sNetMsgEmpty msg;
    bool failed = !sendMsg13(&msg, mpOwner, &mask, &id);
    if (!failed) {
        m130 |= bit;
        m134[index] = id;
    } else {
        gone = bit;
        mpOwner->disconnectPeers(&gone);
        removePeer(index);
        removePeerCleanup(index);
    }
}

void cNetConnectionManager::hostUpdate(const int* time) {
    u16 others;
    u16 rest;
    int bit;
    bool fail = false;
    bool kick = false;
    int outId;
    checkTimeouts();
    if (mJoinMask != 0) {
        const int& now = *time;
        if (now - m144 > 1000) {
            m144 = *time;
            for (u32 i = 0; i < 4; i++) {
                int bit = 1 << i;
                if (mJoinMask & bit) {
                    sNetMsgEmpty msg;
                    u16 mask = bit;
                    sendMsg15(&msg, mpOwner, &mask, &outId);
                }
            }
        }
    }
    switch (mJoinState) {
    case 0:
        if (mJoinMask == 0) {
            return;
        }
        mJoinState = 1;
        m38 = 0;
        // fall through
    case 1:
        if (mpOwner->pollJoinerConnection(maskLowestBit(&mJoinMask)) == 0) {
            return;
        }
        {
            mJoinIndex = maskLowestBit(&mJoinMask);
            u8 index = mJoinIndex;
            u16 mask = 1 << mJoinIndex;
            bool sent = sendMsg1(&index, mpOwner, &mask, &m4C);
            mJoinState = 2;
            fail = !sent;
            mJoinDeadline = *time + 40000;
        }
        break;
    case 2: {
        sNetMask pending = mpOwner->mpObjects->getPending(m4C);
        if (pending.mBits == 0) {
            mJoinState = 3;
            mJoinDeadline = *time + 40000;
        } else if (*time > mJoinDeadline) {
            fail = true;
        }
        break;
    }
    case 3:
        if (m38 == 0) {
            if (*time > mJoinDeadline) {
                fail = true;
            }
        } else {
            strcpy(mPeers[mJoinIndex].mName, mJoiner.mName);
            mPeers[mJoinIndex].mId = mJoiner.mId;
            mPeers[mJoinIndex].mAddress.setFrom(&mJoiner.mAddress, (const u8*)mpOwner);
            mJoinState = 4;
            mPresentMask |= 1 << mJoinIndex;
        }
        break;
    case 4: {
        m54 = 0;
        m56 = 0;
        m58 = 0;
        sNetPeerSet set;
        int count = 0;
        for (u32 i = 0; i < 4; i++) {
            if (i != mHostIndex && i != mJoinIndex) {
                bit = 1 << i;
                if (mPresentMask & bit) {
                    set.mPeers[count].assign(mPeers[i]);
                    set.mIndex[count] = i;
                    mpOwner->getPeerData(i, set.mRaw[count], 12);
                    count++;
                    m54 |= bit;
                }
            }
        }
        set.mCount = count;
        u16 mask = 1 << mJoinIndex;
        bool sent = sendMsg3(&set, mpOwner, &mask, &m4C);
        mJoinState = 5;
        fail = !sent;
        mJoinDeadline = *time + 40000;
        break;
    }
    case 5: {
        sNetMask pending = mpOwner->mpObjects->getPending(m4C);
        if (pending.mBits == 0) {
            mJoinState = 6;
        }
        if (*time > mJoinDeadline) {
            fail = true;
        }
        break;
    }
    case 6: {
        sNetMsg5 msg;
        strcpy(msg.mPeer.mName, mPeers[mJoinIndex].mName);
        msg.mPeer.mAddress.assign(mPeers[mJoinIndex].mAddress);
        msg.mIndex = mJoinIndex;
        msg.mPeer.mId = mPeers[mJoinIndex].mId;
        mpOwner->getPeerData(mJoinIndex, msg.mRaw, 12);
        others = mPresentMask;
        others &= ~(1 << mJoinIndex);
        others &= ~(1 << mHostIndex);
        if (others != 0) {
            fail = !sendMsg5(&msg, mpOwner, &others, &outId);
        }
        mJoinState = 7;
        break;
    }
    case 7:
        if (m44 != 7) {
            mJoinDeadline = *time + 40000;
        }
        if (m54 == 0) {
            mJoinState = 8;
        }
        if (*time > mJoinDeadline) {
            fail = true;
            kick = true;
        }
        break;
    case 8:
        if (m44 != 8) {
            mJoinDeadline = *time + 33000;
        }
        if (m58 == 0) {
            char name[0x18];
            strcpy(name, mPeers[mHostIndex].mName);
            u16 mask = 1 << mJoinIndex;
            sendMsg4(name, mpOwner, &mask, &outId);
            rest = mPresentMask;
            rest &= ~(1 << mJoinIndex);
            rest &= ~(1 << mHostIndex);
            u8 index = mJoinIndex;
            if (rest != 0) {
                sendMsg6(&index, mpOwner, &rest, &outId);
            }
            mPendingMask |= 1 << mJoinIndex;
            if (mpOwner->mp8C) {
                mpOwner->mp8C->onPeerJoin(mJoinIndex);
            }
            mpOwner->notifyChanges(1, 0);
            mpOwner->mpPackets->requestPing(mJoinIndex);
            mJoinState = 0;
            mJoinMask &= ~(1 << mJoinIndex);
            mJoinIndex = 0x29A;
            m56 = 0;
            m58 = 0;
            m54 = 0;
        } else if (*time > mJoinDeadline) {
            fail = true;
            kick = true;
        }
        break;
    }
    if (fail) {
        if (kick) {
            kickPeer(mJoinIndex);
        } else {
            u16 mask = 1 << mJoinIndex;
            mpOwner->disconnectPeers(&mask);
            mPresentMask &= ~(1 << mJoinIndex);
            mPendingMask &= ~(1 << mJoinIndex);
            u16 dropMask = 1 << mJoinIndex;
            mpOwner->mpObjects->dropPeers(&dropMask);
        }
        mJoinState = 0;
        mJoinMask &= ~(1 << mJoinIndex);
        mJoinIndex = 0x29A;
        m56 = 0;
        m58 = 0;
        m54 = 0;
    }
}

sNetPeerSet::sNetPeerSet() {
}

void sNetPeer::assign(const sNetPeer& other) {
    *this = other;
}

void cNetAddress::assign(const cNetAddress& other) {
    mFirst[0] = other.mFirst[0];
    mFirst[1] = other.mFirst[1];
    mFirst[2] = other.mFirst[2];
    mFirst[3] = other.mFirst[3];
    mSecond[0] = other.mSecond[0];
    mSecond[1] = other.mSecond[1];
    mSecond[2] = other.mSecond[2];
    mSecond[3] = other.mSecond[3];
    mPort = other.mPort;
    mSlot = other.mSlot;
}

// types 9 / 10 forward all five arguments to the transport
int cNetConnectionManager::handleMessage(u32 type, int arg, int sender, cBitStream* stream, int length) {
    sNetPeer* peer;
    int outId;
    switch (type) {
    case 9:
    case 10:
        return mpOwner->handleExtraMessage(type, arg, sender, stream, length);
    case 5: {
        sNetMsg5 msg;
        readMsg5(&msg, stream, length);
        mPeers[msg.mIndex].mAddress.assign(msg.mPeer.mAddress);
        mPeers[msg.mIndex].mId = msg.mPeer.mId;
        strcpy(mPeers[msg.mIndex].mName, msg.mPeer.mName);
        mpOwner->setPeerData(msg.mIndex, msg.mRaw, 12);
        mpOwner->setPeerState(msg.mIndex, 2);
        if (mpOwner->acceptPeer(msg.mIndex, mPeers[msg.mIndex].mName) != 0) {
            mPresentMask |= 1 << msg.mIndex;
            mpOwner->notifyChanges(1, 0);
            mpOwner->mpPackets->requestPing(msg.mIndex);
        }
        return 1;
    }
    case 6: {
        u8 index;
        readMsg6(&index, stream, length);
        mPendingMask |= 1 << index;
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onPeerJoin(index);
        }
        return 1;
    }
    case 7: {
        sNetMsg7 msg;
        if (!readMsg7(&msg, stream, length)) {
            return 1;
        }
        bool known = false;
        bool absent = true;
        int index = msg.mIndex;
        const u8& at = msg.mIndex;      // the second mask test reloads it (a reference read is no common sub)
        if (strcmp(mPeers[index].mName, msg.mName) != 0 || !mPeers[index].mAddress.equals(&msg.mAddress)) {
            if (maskAnd(&mPresentMask, 1 << msg.mIndex)) {
                known = true;
            }
            if (!(mPresentMask & (1 << at))) {
                absent = false;
            }
        }
        if (mLocalIndex == mHostIndex) {
            if (absent) {
                if (known || msg.mIndex == mHostIndex) {
                    u16 mask = 1 << sender;
                    mpOwner->disconnectPeers(&mask);
                    removePeer(sender);
                    msg.mIndex = sender;
                    strcpy(msg.mName, mPeers[msg.mIndex].mName);
                    msg.mAddress.copy(&mPeers[msg.mIndex].mAddress);
                    sNetMask others = getOthers();
                    sendMsg7(&msg, mpOwner, &others.mBits, &outId);
                } else {
                    sNetMask others = getOthers();
                    sendMsg7(&msg, mpOwner, &others.mBits, &outId);
                    if (maskAnd(&m54, 1 << msg.mIndex)) {
                        m54 &= ~(1 << msg.mIndex);
                    }
                    if (maskAnd(&m58, 1 << msg.mIndex)) {
                        m58 &= ~(1 << msg.mIndex);
                    }
                    if (maskAnd(&m56, 1 << msg.mIndex)) {
                        m56 &= ~(1 << msg.mIndex);
                    }
                }
            }
        } else if (mHostIndex == sender) {
            if (known) {
                dropAll();
                mpOwner->setStatus(7, 7);
            } else {
                u16 mask = 1 << msg.mIndex;
                mpOwner->disconnectPeers(&mask);
                removePeer(msg.mIndex);
                if (maskAnd(&m54, 1 << msg.mIndex)) {
                    m54 &= ~(1 << msg.mIndex);
                }
                if (maskAnd(&m58, 1 << msg.mIndex)) {
                    m58 &= ~(1 << msg.mIndex);
                }
                if (maskAnd(&m56, 1 << msg.mIndex)) {
                    m56 &= ~(1 << msg.mIndex);
                }
            }
        }
        return 1;
    }
    case 11: {
        sNetMsg11 msg;
        readMsg11(&msg, stream, length);
        u32 index = msg.mIndex;
        if (index <= 4 && index == sender) {
            strcpy(mPeers[sender].mName, msg.mName);
        }
        return 1;
    }
    case 12: {
        char name[0x18];
        readMsg12(name, stream, length);
        if (sender == mHostIndex) {
            strncpy(mpOwner->mName, name, 0x18);
            mpOwner->mName[0x17] = 0;
        }
        return 1;
    }
    case 1:
        if (mState == 0) {
            u8 index;
            readMsg1(&index, stream, length);
            mLocalIndex = index;
            mState = 1;
            addHost(index);
            gKnetJoinedFlags[0] = 1;
        }
        return 1;
    case 15:
        if (mState == 0) {
            sNetMsgEmpty msg;
            readMsg15(&msg, stream, length);
            mDeadline = mpOwner->m60 + 40000;
        }
        return 1;
    case 4: {
        char name[0x18];
        readMsg4(name, stream, length);
        mState = 7;
        mPresentMask |= 1 << mHostIndex;
        mPendingMask |= 1 << mHostIndex;
        strcpy(mPeers[mHostIndex].mName, name);
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onPeerJoin(mHostIndex);
        }
        mpOwner->notifyChanges(1, 0);
        mpOwner->mpPackets->requestPing(mHostIndex);
        return 1;
    }
    case 3: {
        sNetPeerSet set;
        if ((u32)(mState - 2) <= 1) {
            m54 = 0;
            m56 = 0;
            m58 = 0;
            readMsg3(&set, stream, length);
            for (u32 i = 0; i < set.mCount; i++) {
                u8 index = set.mIndex[i];
                peer = &mPeers[index];
                peer->assign(set.mPeers[i]);
                int bit = 1 << index;
                mPresentMask |= bit;
                m54 |= bit;
                mpOwner->setPeerData(index, set.mRaw[i], 12);
                mpOwner->setPeerState(index, 2);
                mpOwner->onPeerNamed(index, peer->mName);
                mpOwner->notifyChanges(1, 0);
                mpOwner->mpPackets->requestPing(index);
            }
            mState = 4;
        }
        return 1;
    }
    case 14:
        if (mJoinState == 7) {
            sNetMsg14 msg;
            readMsg14(&msg, stream, length);
            int bit = 1 << msg.mIndex;
            if (maskAnd(&m54, bit)) {
                m54 &= ~bit;
                if (msg.mFlag != 0) {
                    m56 |= 1 << msg.mIndex;
                } else {
                    m58 |= 1 << msg.mIndex;
                }
            }
            int now;
            getTimeMs(&now);
            mJoinDeadline = now + 40000;
        }
        return 1;
    case 2:
        if ((u32)(mJoinState - 2) <= 1 && sender == mJoinIndex) {
            m38 = 1;
            readMsg2(&mJoiner, stream, length);
        }
        return 1;
    case 13: {
        sNetMsgEmpty msg;
        readMsg13(&msg, stream, length);
        return 1;
    }
    default:
        return 0;
    }
}

sNetMask cNetConnectionManager::getOthers() const {
    sNetMask mask;
    mask.mBits = mPresentMask;
    if (mask.mBits != 0) {
        mask.mBits &= ~(1 << mLocalIndex);
    }
    return mask;
}

void cNetConnectionManager::addHost(int index) {
    mPresentMask |= 1 << index;
    mPendingMask |= 1 << index;
    strcpy(mPeers[index].mName, mpOwner->mName2);
    mLocalIndex = index;
    mHostIndex = 0;
}

void cNetConnectionManager::removePeerCleanup(int index) {
    sNetMsg7 msg;
    int outId;
    int wasHost = mHostIndex == mLocalIndex;
    msg.mIndex = index;
    strcpy(msg.mName, mPeers[index].mName);
    msg.mAddress.copy(&mPeers[index].mAddress);
    if (wasHost) {
        u16 mask = mPresentMask;
        mask &= ~(1 << mHostIndex);
        mask &= ~(1 << index);
        if (mask != 0) {
            sendMsg7(&msg, mpOwner, &mask, &outId);
        }
        if (maskAnd(&m54, 1 << msg.mIndex)) {
            m54 &= ~(1 << msg.mIndex);
        }
        if (maskAnd(&m58, 1 << msg.mIndex)) {
            m58 &= ~(1 << msg.mIndex);
        }
        if (maskAnd(&m56, 1 << msg.mIndex)) {
            m56 &= ~(1 << msg.mIndex);
        }
        if (index != mHostIndex) {
            u16 gone = 1 << index;
            mpOwner->disconnectPeers(&gone);
            removePeer(index);
        }
    } else {
        u16 mask = 1 << mHostIndex;
        sendMsg7(&msg, mpOwner, &mask, &outId);
    }
}

void cNetConnectionManager::removePeer(int index) {
    int bit = 1 << index;
    int present = maskAnd(&mPresentMask, bit);
    mPresentMask &= ~bit;
    mPendingMask &= ~bit;
    if (present && !(mJoinMask & bit)) {
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onPeerLeave(index);
        }
        mpOwner->notifyChanges(1, 0);
    }
    u16 mask = bit;
    mpOwner->mpObjects->dropPeers(&mask);
    mpOwner->onPeerRemoved(index);
    mpOwner->mpPackets->dropPeer(index);
}

void cNetConnectionManager::update(const int* time) {
    int bit;
    int prevState = mState;
    int prevJoinState = mJoinState;
    const int& now = *time;
    int delta = now - m12C;
    if (m12C == 0) {
        delta = 1;
    }
    m12C = *time;
    for (int i = 0; i < 4; i++) {
        if (mPresentMask & (1 << i)) {
            m10C.v[i] += delta;
        } else {
            m10C.v[i] = 0;
        }
    }
    if (mLocalIndex == mHostIndex) {
        if (mpOwner->mState == 2) {
            hostUpdate(time);
        }
    } else if (mpOwner->mState == 5) {
        clientUpdate(time);
    }
    m120 = prevState;
    m44 = prevJoinState;
    if (m130 != 0) {
        for (u32 i = 0; i < 4; i++) {
            bit = 1 << i;
            if (maskAnd(&m130, bit)) {
                if (!(mPresentMask & bit)) {
                    m130 &= ~bit;
                } else {
                    sNetMask pending = mpOwner->mpObjects->getPending(m134[i]);
                    if (pending.mBits == 0) {
                        m130 &= ~bit;
                        u16 mask = bit;
                        mpOwner->disconnectPeers(&mask);
                        removePeer(i);
                        removePeerCleanup(i);
                    }
                }
            }
        }
    }
}

int cNetConnectionManager::getLocalIndex() const {
    if (hasLocalIndex()) {
        return mLocalIndex;
    }
    return 0;
}

bool cNetConnectionManager::hasLocalIndex() const {
    return (u32)mLocalIndex < 4;
}

void cNetConnectionManager::addPeer(int index, const char* name) {
    int bit = 1 << index;
    mPresentMask |= bit;
    mPendingMask |= bit;
    strncpy(mPeers[index].mName, name, 0x18);
    if (mpOwner->mp8C) {
        mpOwner->mp8C->onPeerJoin(index);
    }
    mpOwner->notifyChanges(1, 0);
    mpOwner->mpPackets->requestPing(index);
}

void cNetConnectionManager::addLocal(int index, const char* name) {
    addPeer(index, name);
    mLocalIndex = index;
}

void cNetConnectionManager::addPeer2(int index, const char* name) {
    addPeer(index, name);
}

void cNetConnectionManager::removePeer2(int index) {
    int bit = 1 << index;
    int present = maskAnd(&mPresentMask, bit);
    mPresentMask &= ~bit;
    mPendingMask &= ~bit;
    if (present && !(mJoinMask & bit)) {
        if (mpOwner->mp8C) {
            mpOwner->mp8C->onPeerLeave(index);
        }
        mpOwner->notifyChanges(1, 0);
    }
    u16 mask = bit;
    mpOwner->mpObjects->dropPeers(&mask);
    mpOwner->onPeerRemoved(index);
    mpOwner->mpPackets->dropPeer(index);
}
