// The Wii network platform glue (SO/DWC start-up, the network heap, player <-> AID mapping).
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/cNetPlatform.h"
#include "game/net/cKNETWiiSession.h"
#include "game/net/cNetAddress.h"
#include "game/net/sNetPeer.h"
#include "game/net/netheap.h"
#include <dwc/dwc_init_fwd.h> // DWC_Init, DWC_AuthServer, DWCAllocEx (dwc_init.c)
#include <dwc/dwc_nastime_fwd.h> // DWC_GetIngamesnCheckResult (dwc_nastime.c)
#include "game/net/cMatcher.h"
#include "game/net/cNetTransport.h"
#include "game/net/cNetConnectionManager.h"
#include "game/net/libc.h"
#include "game/net/sdk_calls.h"
#include "game/cLog.h"
#include "game/sHeapArena.h"

// ---- network platform -------------------------------------------------------------------------------------------

cNetPlatform* gNetPlatform;

cNetPlatform::cNetPlatform() {
    mError = 0;
    mUserData = 0;
    mFriendList = 0;
    mFriendCount = 0;
    mOnReady = 0;
    mOnFriendStatus = 0;
    mOnDelete = 0;
    mOnStore = 0;
    mLoggedIn = 0;
    mServersUpdated = 0;
    mState = 0;
    mGame = 0;
    mSwapPlayers = 0;
    mThreadStack = 0;
    gNetPlatform = this;
}

// closes the connections of the players in the mask (DWC_CloseConnectionHardBitmap takes it as an AID mask); on a client the two players' bits trade places (2 players)
void cNetPlatform::closeConnections(const u16* playerMask) {
    u32 mask = *playerMask;
    if (mSwapPlayers == 1) {
        if (mask == 2) {
            mask = 1;
        } else if (mask == 1) {
            mask = 2;
        }
    }
    DWC_CloseConnectionHardBitmap(&mask);
}

// on a client the AID is 1 - player (2 players)
int cNetPlatform::send(int player, const void* data, u32 size) {
    int aid = player;
    if (mSwapPlayers == 1) {
        aid = 1 - player;
    }
    return DWC_SendUnreliable(aid, data, size);
}

void cNetPlatform::setConnectionHook(u32 timeout) {
    if (timeout) {
        DWC_SetUserRecvTimeoutCallback(onPeerDropped);
    } else {
        DWC_SetUserRecvTimeoutCallback(0);
    }
    for (int aid = 0; aid < DWC_GetNumConnectionHost(); aid++) {
        if (aid != DWC_GetMyAID()) {
            DWC_SetRecvTimeoutTime(aid, timeout);
        }
    }
}

// ---- network heap ------------------------------------------------------------------------------------------------

extern const char* const gGameName = "batwars2wii";                     // GameSpy game name
extern const char* const gSecretKey = "XvB2pu";                         // GameSpy secret key
int gNetHeapSize = 0x5C800;

static cFxMemoryHeapDougLea sNetHeap;
static OSMutex sNetMutex;

extern cLog* gActiveLog;                                      // active log

// the heap lives in a scoped allocation keyed by the heap object's physical address
void cNetPlatform::initHeap() {
    void* buffer = arenaPushBlock((u32)&sNetHeap & 0x7FFFFFFF, gNetHeapSize, 4);
    sNetHeap.initFromBuffer("Network Heap", buffer, gNetHeapSize);
}

void cNetPlatform::shutdownHeap() {
    sNetHeap.shutdown();
    arenaPopBlock((u32)&sNetHeap & 0x7FFFFFFF, 4);
}

int cNetPlatform::isHeapUp() {
    return sNetHeap.mInitialised != 0;
}

// maps an SO error code to its name and text
const char* getSOErrorName(int code) {
    if (code >= 0) {
        return "No error..";
    }
    switch (code) {
    case SO_E2BIG:
        return "SO_E2BIG";
    case SO_EACCES:
        return "SO_EACCES";
    case SO_EADDRINUSE:
        return "SO_EADDRINUSE - Address is already in use";
    case SO_EADDRNOTAVAIL:
        return "SO_EADDRNOTAVAIL";
    case SO_EAFNOSUPPORT:
        return "SO_EAFNOSUPPORT - Non-supported address family";
    case SO_EAGAIN:
        return "SO_EAGAIN - Posix.1";
    case SO_EALREADY:
        return "SO_EALREADY - Already in progress";
    case SO_EBADF:
        return "SO_EBADF - Bad socket descriptor";
    case SO_EBADMSG:
        return "SO_EBADMSG";
    case SO_EBUSY:
        return "SO_EBUSY";
    case SO_ECANCELED:
        return "SO_ECANCELED";
    case SO_ECHILD:
        return "SO_ECHILD";
    case SO_ECONNABORTED:
        return "SO_ECONNABORTED - Connection aborted";
    case SO_ECONNREFUSED:
        return "SO_ECONNREFUSED - Connection refused";
    case SO_ECONNRESET:
        return "SO_ECONNRESET - Connection reset";
    case SO_EDEADLK:
        return "SO_EDEADLK";
    case SO_EDESTADDRREQ:
        return "SO_EDESTADDRREQ - Not bound to a local address";
    case SO_EDOM:
        return "SO_EDOM";
    case SO_EDQUOT:
        return "SO_EDQUOT";
    case SO_EEXIST:
        return "SO_EEXIST";
    case SO_EFAULT:
        return "SO_EFAULT";
    case SO_EFBIG:
        return "SO_EFBIG";
    case SO_EHOSTUNREACH:
        return "SO_EHOSTUNREACH";
    case SO_EIDRM:
        return "SO_EIDRM";
    case SO_EILSEQ:
        return "SO_EILSEQ";
    case SO_EINPROGRESS:
        return "SO_EINPROGRESS";
    case SO_EINTR:
        return "SO_EINTR - Canceled";
    case SO_EINVAL:
        return "SO_EINVAL - Invalid operation";
    case SO_EIO:
        return "SO_EIO - I/O error";
    case SO_EISCONN:
        return "SO_EISCONN - Socket is already connected";
    case SO_EISDIR:
        return "SO_EISDIR";
    case SO_ELOOP:
        return "SO_ELOOP";
    case SO_EMFILE:
        return "SO_EMFILE - No more socket descriptors";
    case SO_EMLINK:
        return "SO_EMLINK";
    case SO_EMSGSIZE:
        return "SO_EMSGSIZE - Too large to be sent";
    case SO_EMULTIHOP:
        return "SO_EMULTIHOP";
    case SO_ENAMETOOLONG:
        return "SO_ENAMETOOLONG";
    case SO_ENETDOWN:
        return "SO_ENETDOWN";
    case SO_ENETRESET:
        return "SO_ENETRESET";
    case SO_ENETUNREACH:
        return "SO_ENETUNREACH - Unreachable";
    case SO_ENFILE:
        return "SO_ENFILE";
    case SO_ENOBUFS:
        return "SO_ENOBUFS - Insufficient resources";
    case SO_ENODATA:
        return "SO_ENODATA";
    case SO_ENODEV:
        return "SO_ENODEV";
    case SO_ENOENT:
        return "SO_ENOENT";
    case SO_ENOEXEC:
        return "SO_ENOEXEC";
    case SO_ENOLCK:
        return "SO_ENOLCK";
    case SO_ENOLINK:
        return "SO_ENOLINK";
    case SO_ENOMEM:
        return "SO_ENOMEM - Insufficient memory";
    case SO_ENOMSG:
        return "SO_ENOMSG";
    case SO_ENOPROTOOPT:
        return "SO_ENOPROTOOPT - Non-supported option";
    case SO_ENOSPC:
        return "SO_ENOSPC";
    case SO_ENOSR:
        return "SO_ENOSR";
    case SO_ENOSTR:
        return "SO_ENOSTR";
    case SO_ENOSYS:
        return "SO_ENOSYS";
    case SO_ENOTCONN:
        return "SO_ENOTCONN - Not connected";
    case SO_ENOTDIR:
        return "SO_ENOTDIR";
    case SO_ENOTEMPTY:
        return "SO_ENOTEMPTY";
    case SO_ENOTSOCK:
        return "SO_ENOTSOCK - Not a socket";
    case SO_ENOTSUP:
        return "SO_ENOTSUP";
    case SO_ENOTTY:
        return "SO_ENOTTY";
    case SO_ENXIO:
        return "SO_ENXIO";
    case SO_EOPNOTSUPP:
        return "SO_EOPNOTSUPP - Non-supported operation";
    case SO_EOVERFLOW:
        return "SO_EOVERFLOW";
    case SO_EPERM:
        return "SO_EPERM";
    case SO_EPIPE:
        return "SO_EPIPE";
    case SO_EPROTO:
        return "SO_EPROTO";
    case SO_EPROTONOSUPPORT:
        return "SO_EPROTONOSUPPORT - Non-supported protocol";
    case SO_EPROTOTYPE:
        return "SO_EPROTOTYPE - Non-supported socket type";
    case SO_ERANGE:
        return "SO_ERANGE";
    case SO_EROFS:
        return "SO_EROFS";
    case SO_ESPIPE:
        return "SO_ESPIPE";
    case SO_ESRCH:
        return "SO_ESRCH";
    case SO_ESTALE:
        return "SO_ESTALE";
    case SO_ETIME:
        return "SO_ETIME";
    case SO_ETIMEDOUT:
        return "SO_ETIMEDOUT - Timed out";
    case SO_ETXTBSY:
        return "SO_ETXTBSY";
    case SO_EXDEV:
        return "SO_EXDEV";
    default:
        return "Unknown error code";
    }
}

void netLock() {
    OSLockMutex(&sNetMutex);
}

void netUnlock() {
    OSUnlockMutex(&sNetMutex);
}

// allocator handed to SOInit
void* netAlloc32(u32 name, s32 size) {
    return netAlloc(name, size, 32);
}

// blocks are aligned; the heap's own pointer sits just below
void* netAlloc(u32 name, u32 size, u32 align) {
    OSLockMutex(&sNetMutex);
    void* block = sNetHeap.alloc(size + align + 4);
    if (!block) {
        gActiveLog->print("Out of network memory");
        OSUnlockMutex(&sNetMutex);
        return 0;
    }
    u32 aligned = ((u32)block + align + 4) & (u32)~(align - 1);
    ((void**)aligned)[-1] = block;
    OSUnlockMutex(&sNetMutex);
    return (void*)aligned;
}

// free handler handed to SOInit
void netFree(u32 name, void* block, s32 size) {
    netFreeBlock(name, block, size);
}

void netFreeBlock(u32 name, void* block, u32 size) {
    if (block) {
        OSLockMutex(&sNetMutex);
        sNetHeap.free(((void**)block)[-1], 0);
        OSUnlockMutex(&sNetMutex);
    }
}

// one step of the start-up state machine
int cNetPlatform::step() {
    volatile int result;
    switch (mState) {
    case NETSTATE_START:
        mError = 0;
        mState = NETSTATE_INIT_SO;
        break;
    case NETSTATE_INIT_SO:
        initSockets();
        break;
    case NETSTATE_SO_READY:
        mState = NETSTATE_STARTUP_SO;
        break;
    case NETSTATE_STARTUP_SO:
        startSockets();
        break;
    case NETSTATE_DWC_FRIENDS:
        if (pollThread(initFriendsThread, &result, NETSTATE_FAILED_DWC)) {
            mState = NETSTATE_LOGIN;
        }
        break;
    case NETSTATE_INIT_DWC:
        startDwc();
        break;
    case NETSTATE_LOGIN:
        waitLogin();
        break;
    case NETSTATE_UPDATE_SERVERS:
        waitAddress();
        break;
    case NETSTATE_UP:                                                   // idle from here on
    case NETSTATE_STOPPED_EARLY:
    case NETSTATE_FAILED_SO:
    case NETSTATE_FAILED_DWC:
    case NETSTATE_CLOSED:
        break;
    }
    return mState;
}

int cNetPlatform::getState() const {
    return mState;
}

// stops the thread and the libraries; the new state records how far the start-up had got
void cNetPlatform::shutdown(int reset) {
    if (mThreadStack) {
        killThread();
    }
    DWC_ShutdownFriendsMatch();
    DWC_Shutdown();
    SOCleanup();
    SOFinish();
    if (reset) {
        mState = NETSTATE_START;
    } else {
        switch (mState) {
        case NETSTATE_INIT_SO:
        case NETSTATE_SO_READY:
            mState = NETSTATE_STOPPED_EARLY;
            break;
        case NETSTATE_STARTUP_SO:
        case NETSTATE_DWC_FRIENDS:
            mState = NETSTATE_FAILED_SO;
            break;
        case NETSTATE_INIT_DWC:
        case NETSTATE_LOGIN:
            mState = NETSTATE_FAILED_DWC;
            break;
        case NETSTATE_UPDATE_SERVERS:
        case NETSTATE_UP: {
            mState = NETSTATE_CLOSED;
            u8 other = 1 - DWC_GetMyAID();                               // 1 - own AID: the other peer with 2 players
            gNetPlatform->mGame->refreshOpenState(0);
            gNetPlatform->playerLeft(other);
            DWC_CloseConnectionHard(other);
            break;
        }
        }
    }
    mLoggedIn = 0;
    mServersUpdated = 0;
}

void cNetPlatform::hookReceive() {
    DWC_SetUserRecvCallback(onReceive);
}

void cNetPlatform::unhookReceive() {
    DWC_SetUserRecvCallback(0);
}

void cNetPlatform::setPlayerSwap(int swap) {
    mSwapPlayers = swap;
}

void cNetPlatform::onLogin(int error, int profileId, void* self) {
    if (error == 0) {
        gNetPlatform->mLoggedIn = 1;
        DWC_SetConnectionClosedCallback(onConnectionClosed, self);
        DWC_SetUserSendCallback(onIdle);
    } else {
        ((cNetPlatform*)self)->mState = NETSTATE_FAILED_DWC;
    }
}

void cNetPlatform::onUpdateServers(int error, int changed, void* self) {
    cNetPlatform* platform = (cNetPlatform*)self;
    if (error) {
        platform->mState = NETSTATE_FAILED_DWC;
    }
    if (platform->mOnReady) {
        platform->mOnReady(error, changed);
    }
    gNetPlatform->mServersUpdated = 1;
}

void cNetPlatform::onIdle() {
}

// packets from DWC go to KNET under the player number
void cNetPlatform::onReceive(int aid, const void* data, u32 size) {
    cNetPlatform* platform = gNetPlatform;
    if (platform->mSwapPlayers == 1) {
        aid = (u8)(1 - aid);
    }
    if (platform->mGame) {
        platform->mGame->mpObjects->receive(aid, const_cast<void*>(data), size);
    }
}

void cNetPlatform::onConnectionClosed(int error, int isLocal, int isServer, int aid, int index, void* self) {
    gNetPlatform->playerLeft(aid);
    if (error) {
        ((cNetPlatform*)self)->mState = NETSTATE_FAILED_DWC;
    }
}

void cNetPlatform::onPeerDropped(int aid) {
    gNetPlatform->mGame->refreshOpenState(0);
    gNetPlatform->playerLeft(aid);
    DWC_CloseConnectionHard(aid);
}

void cNetPlatform::playerLeft(int aid) {
    mGame->mpConnections->removePeer(toPlayer(aid));
}

int cNetPlatform::toPlayer(int aid) const {
    if (mSwapPlayers == 1) {
        aid = 1 - aid;
    }
    return aid;
}

// on a client the AID is 1 - player (2 players)
u8 cNetPlatform::toAid(int player) const {
    u8 aid = player;
    if (mSwapPlayers == 1) {
        aid = 1 - aid;
    }
    return aid;
}

// starts the thread, or collects its result once it has finished; failState is the state if it cannot start
int cNetPlatform::pollThread(OSThreadFunc entry, volatile int* result, int failState) {
    if (mThreadStack == 0) {
        if (!startThread(entry, this, 1)) {
            mState = failState;
        }
        return 0;
    }
    return joinThread(result);
}

int cNetPlatform::startThread(OSThreadFunc entry, void* arg, int resume) {
    mThreadStack = netAlloc(0, 0x4000, 0x20);
    int priority = OSGetThreadPriority(OSGetCurrentThread());
    int created = OSCreateThread(&mThread, entry, arg, (u8*)mThreadStack + 0x4000, 0x4000, priority, 0) != 0;
    if (!created) {
        netFreeBlock(0, mThreadStack, 0x4000);
        mThreadStack = 0;
    } else if (resume) {
        OSResumeThread(&mThread);
    }
    return created;
}

int cNetPlatform::joinThread(volatile int* result) {
    bool terminated = OSIsThreadTerminated(&mThread);
    if (terminated) {
        OSJoinThread(&mThread, (void*)result);
        netFreeBlock(0, mThreadStack, 0x4000);
        mThreadStack = 0;
        return 1;
    }
    return 0;
}

int cNetPlatform::resumeThread() {
    if (mThreadStack) {
        OSResumeThread(&mThread);
    }
    return 1;
}

int cNetPlatform::suspendThread() {
    if (mThreadStack) {
        OSSuspendThread(&mThread);
    }
    return 1;
}

int cNetPlatform::killThread() {
    if (mThreadStack) {
        bool terminated = OSIsThreadTerminated(&mThread);
        if (terminated) {
            int value;
            OSJoinThread(&mThread, &value);
        } else {
            OSCancelThread(&mThread);
        }
        netFreeBlock(0, mThreadStack, 0x4000);
        mThreadStack = 0;
    }
    return 1;
}

static inline cMatcher* getMatcher() {
    return &gMatcher;
}

// per-frame DWC work; the matcher (while it searches) does its own
void cNetPlatform::update() {
    cMatcher* matcher = getMatcher();
    int pump = 1;
    if (matcher) {
        if (matcher->getState() == 3) {
            if (!matcher->pollConnect()) {
                return;
            }
            pump = 0;
        } else if (matcher->getState() == 4 || matcher->getState() == 5) {
            pump = 0;
            if (!getMatcher()->pump()) {
                return;
            }
        }
    }
    if (pump) {
        DWC_ProcessFriendsMatch();
        matcher = getMatcher();
        if (matcher && matcher->getState() == 2 && matcher->mError) {   // a failed match: stop the connect
            DWC_ShutdownFriendsMatch();
            matcher->mError = 0;
        }
    }
    if (DWC_GetLastErrorEx(0, 0)) {
        checkError();
    }
}

void cNetPlatform::checkError() {
    int code;
    int type;
    DWC_GetLastErrorEx(&code, &type);
    mError = -code;
    DWC_ClearError();
    int fatal = 0;
    switch (type) {
    case 1:                                                             // error types 1, 2 (DWC_GetLastErrorEx: errors 10-13, 18 / 16, 20): no action
    case 2:
        break;
    case 3:
    case 6:
        fatal = 1;
        break;
    case 7:
        for (;;) {                                                      // spins here
        }
    }
    if (fatal) {
        shutdown(0);
    }
}

void cNetPlatform::initSockets() {
    OSInitMutex(&sNetMutex);
    SOLibraryConfig config;
    config.alloc = netAlloc32;
    config.free = netFree;
    SOInit(&config);
    mState = NETSTATE_SO_READY;
}

void cNetPlatform::startSockets() {
    volatile int result;                                                // the thread's result (pollThread's volatile int*)
    if (pollThread(startSocketsThread, &result, NETSTATE_FAILED_SO)) {
        if (result != 0) {
            getSOErrorName(result);
            mError = -NETGetStartupErrorCode(result);
            mState = NETSTATE_FAILED_SO;
        } else {
            mState = NETSTATE_INIT_DWC;
        }
    }
}

// thread entry
void* cNetPlatform::startSocketsThread(void*) {
    return (void*)SOStartup();
}

// thread entry: DWC friends-match set-up and the login
void* cNetPlatform::initFriendsThread(void* arg) {
    cNetPlatform* self = (cNetPlatform*)arg;
    DWC_SetReportLevel(-1);
    if (!DWC_CheckUserData(self->mUserData)) {
        DWC_CreateUserData(self->mUserData);
    }
    DWC_ClearDirtyFlag(self->mUserData);
    DWC_ReportUserData(self->mUserData);
    memset(&self->mMatch, 0, 4);
    DWC_InitFriendsMatch(&self->mMatch, self->mUserData, 0x2ABC, gGameName, gSecretKey, 0x400, 0x400, self->mFriendList,
                self->mFriendCount);
    self->mIngamesnCheck = 0;
    return (void*)DWC_LoginAsync(self->mInGameName, 0, onLogin, self);
}

void cNetPlatform::startDwc() {
    volatile int result;
    if (pollThread(initDwcThread, &result, NETSTATE_FAILED_DWC)) {
        mState = NETSTATE_DWC_FRIENDS;
    }
}

// thread entry: 0x52425745 is the game code 'RBWE'
void* cNetPlatform::initDwcThread(void*) {
    return (void*)DWC_Init(DWC_SVR_RELEASE, gGameName, 0x52425745, (DWCAllocEx)netAlloc, (DWCFreeEx)netFreeBlock);
}

void cNetPlatform::waitLogin() {
    update();
    if (mLoggedIn) {
        mState = NETSTATE_UPDATE_SERVERS;
        updateServers();
    }
}

void cNetPlatform::waitAddress() {
    update();
    if (mIngamesnCheck == 0) {
        mIngamesnCheck = DWC_GetIngamesnCheckResult();
    }
    if (mServersUpdated && mIngamesnCheck) {
        mState = NETSTATE_UP;
    }
}

void cNetPlatform::updateServers() {
    DWC_SetBuddyFriendCallback(mOnStore, this);
    DWC_UpdateServersAsync(0, onUpdateServers, this, mOnFriendStatus, this, mOnDelete, this);
}

void cNetPlatform::configure(void* userData, void* inGameName, void* friendList, int friendCount, cNetReadyCallback onReady,
                             void* onFriendStatus, void* onDelete, void* onStore) {
    mUserData = userData;
    mInGameName = inGameName;
    mFriendList = friendList;
    mFriendCount = friendCount;
    mOnReady = onReady;
    mOnFriendStatus = onFriendStatus;
    mOnDelete = onDelete;
    mOnStore = onStore;
}

// true for a connected AID and for the local one
int cNetPlatform::isPlayerConnected(int player) {
    u8 aid = toAid(player);
    int valid = DWC_IsValidAID(aid) != 0;
    int local = DWC_GetMyAID() == aid;
    int connected = 0;
    if (valid || local) {
        connected = 1;
    }
    return connected;
}
