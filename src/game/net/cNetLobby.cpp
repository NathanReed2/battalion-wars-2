// Lobby of an online match (cNetLobby) and the listener/environment object it talks to (cNetLobbyLink).
#include "game/net/mp_wrappers.h"
#include "game/version.h"
#include "game/net/cNetLobby.h"
#include "game/cCharacter.h"
#include "game/cTroop.h"
#include "game/cBuilding.h"
#include "game/net/cNetLobbyLink.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cSaveData.h"
#include "game/net/cGame.h"
#include "game/net/cNetConnectionManager.h"
#include "game/net/cNetTransport.h"
#include "game/net/lobby_calls.h"
#include "game/net/cNetMessageDispatcher.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/event_ids.h"
#include "game/net/event_calls.h"
#include "game/net/cDefeatLamentOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/net/cEnterVehicleOrder.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/cBraceOrder.h"
#include "game/cCowerOrder.h"
#include "game/cIdleOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cCarrierAttackOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cLandOrderMessage.h"
#include "game/net/cBeachOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cUnloadPassengersOrderMessage.h"
#include "game/net/cGuardPositionOrderMessage.h"
#include "game/net/cGuardPositionOrder.h"
#include "game/net/cFollowLeaderOrder.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/cFollowLeaderOrderMessage.h"
#include "game/net/cVictoryDanceOrderMessage.h"
#include "game/net/cDefeatLamentOrderMessage.h"
#include "game/net/cBraceOrderMessage.h"
#include "game/net/cCowerOrderMessage.h"
#include "game/net/cVictoryDanceOrder.h"
#include "game/net/cIdleOrderMessage.h"
#include "game/net/cEnterCapturePointOrder.h"
#include "game/net/cUnloadPassengersOrder.h"
#include "game/scriptBindings.h"

cNetLobby::cNetLobby(cNetLobbyListener* listener, cNetLobbyEnvInterface* env)
    : mQuitRequested(0), mSyncCounter(0), mTimeSent(0.0f), mpListener(listener), mpEnv(env), mReadyTime(0), mSwapTime(0),
      mMission(-1), mSidePicked(0) {
    for (int i = 0; i < 4; i++) {
        mState[i] = 0;
    }
    mLocal = 4;
    mPlayers[0].mValid = 0;
    mPlayers[1].mValid = 0;
}

// loads both operands from the same field, so the result is always 0 (both timers are cleared)
static inline void subtractTime(s32& time, const s32& other) {
    time = time - other;
}

void cNetLobby::onSessionStart() {
    mLocal = mpEnv->getLocalPlayer();
    for (int i = 0; i < 4; i++) {
        if (mpEnv->isPlayerPresent(i)) {
            mState[i] = LOBBY_JOINED;
        }
    }
    mPlayers[0].mValid = 0;
    mPlayers[1].mValid = 0;
    mMission = -1;
    mSidePicked = 0;
    subtractTime(mReadyTime, mReadyTime);
    subtractTime(mSwapTime, mSwapTime);
}

void cNetLobby::shutdown() {
    if (mLocal < 4 && mMission != -1) {
        handleGameOver();
    }
    mLocal = 4;
    for (int i = 0; i < 4; i++) {
        mState[i] = 0;
    }
}

bool cNetLobby::isReady() const {
    return stateOf(mLocal) == LOBBY_READY;
}

void cNetLobby::setReady(bool ready) {
    if (ready) {
        setLocalState(LOBBY_READY, 1);
    } else {
        setLocalState(LOBBY_JOINED, 0);
    }
}

void cNetLobby::toggleReady() {
    if (stateOf(mLocal) == LOBBY_JOINED) {
        setReady(true);
    } else {
        setReady(false);
    }
}

void cNetLobby::onMissionEnd() {
    if (mLocal < 4) {
        switch (stateOf(mLocal)) {
        case LOBBY_LEVEL: {
            cNetObjectTable* messages = gGame.mpSession->mpMessages;
            messages->sendSkill(mpGetSkill(), mpGetSkillUncertainty());
            setLocalState(LOBBY_GAME_END, 0);
            break;
        }
        case LOBBY_STATE_8:
            setLocalState(LOBBY_JOINED, 0);
            break;
        case LOBBY_NONE:
        case LOBBY_JOINED:
        case LOBBY_READY:
        case LOBBY_SWAPPING:
        case LOBBY_GAME_END:
        case LOBBY_POST_GAME:
        case LOBBY_QUIT:
        case LOBBY_STATE_9:
            break;
        }
    }
}

void cNetLobby::requestQuit() {
    mQuitRequested = 1;
    if (mpEnv->isHost()) {
        broadcast(LOBBY_QUIT, 0);
    }
}

void cNetLobby::onLeave() {
    if (!mQuitRequested) {
        gGame.mpSession->mQuitLocal = 1;
        if (mpEnv->isHost()) {
            handleGameOver();
        } else {
            mpListener->sendLeaving(mpEnv->getRemotePlayers());
        }
    }
}

bool cNetLobby::isGameEnd() const {
    if (mLocal < 4) {
        return stateOf(mLocal) == LOBBY_GAME_END;
    }
    return false;
}

void cNetLobby::handleGameOver() {
    printf("handleGameOver\n");
    if (!gMissionComplete) {
        gameOverLobbyCallback();
    }
    mMission = -1;
    mSidePicked = 0;
    requestQuit();
}

void cNetLobby::markJoined(int player) {
    mState[player] = LOBBY_JOINED;
}

void cNetLobby::handlePlayerRemove(int player) {
    if (stateOf(mLocal) == LOBBY_SWAPPING || stateOf(mLocal) == LOBBY_STATE_9) {
        return;
    }
    if (!isLocal(player)) {
        mState[player] = 0;
    }
    printf("handlePlayerRemove\n");
    if (mLocal < 4) {
        switch (stateOf(mLocal)) {
        case LOBBY_NONE:
        case LOBBY_JOINED:
        case LOBBY_READY:
        case LOBBY_SWAPPING:
            break;
        case LOBBY_LEVEL:
        case LOBBY_GAME_END:
        case LOBBY_POST_GAME:
            // 2 players: any player leaving ends the match for everyone
            printf("!!!Player has left the game - quit now!!!\n");
            handleGameOver();
            break;
        case LOBBY_QUIT:
        case LOBBY_STATE_8:
        case LOBBY_STATE_9:
            break;
        }
    }
}

void cNetLobby::handleSessionEnd() {
    printf("handleSessionEnd\n");
    if (mLocal < 4) {
        switch (stateOf(mLocal)) {
        case LOBBY_NONE:
        case LOBBY_JOINED:
        case LOBBY_READY:
            break;
        case LOBBY_SWAPPING:
        case LOBBY_LEVEL:
        case LOBBY_GAME_END:
        case LOBBY_POST_GAME:
            printf("!!!Session has ended - quit now!!!\n");
            handleGameOver();
            break;
        case LOBBY_QUIT:
        case LOBBY_STATE_8:
        case LOBBY_STATE_9:
            break;
        }
    }
}

void cNetLobby::update(const int* now) {
    if (mLocal < 4) {
        switch (stateOf(mLocal)) {
        case LOBBY_NONE:
        case LOBBY_JOINED:
        case LOBBY_LEVEL:
        case LOBBY_STATE_8:
        case LOBBY_STATE_9:
            break;
        case LOBBY_READY:
            tickReady();
            break;
        case LOBBY_SWAPPING:
            tickSwapping(now);
            break;
        case LOBBY_GAME_END:
            tickGameEnd();
            // fall through
        case LOBBY_POST_GAME:
            tickPostGame();
            break;
        case LOBBY_QUIT:
            tickQuit();
            break;
        }
    }
}

void cNetLobby::onStateMessage(int player, const cNetLobbyStateMessage& msg) {
    mState[player] = msg.mState;
    if (msg.mState == LOBBY_QUIT) {
        if (stateOf(mLocal) == LOBBY_LEVEL || stateOf(mLocal) == LOBBY_GAME_END || stateOf(mLocal) == LOBBY_POST_GAME) {
            handleGameOver();
        }
    } else if (msg.mState == LOBBY_READY) {
        if (mpEnv->isHost()) {
            if (stateOf(mLocal) != LOBBY_LEVEL && stateOf(mLocal) != LOBBY_SWAPPING) {
                // 2 players: the choices of whichever player sent them go to slot 1, slots 2 and 3 stay empty
                mpEnv->setChoice1(msg.mChoice1, 1);
                mpEnv->setChoice2(msg.mChoice2, 1);
                mpEnv->setChoice3(msg.mChoice3, 1);
                if (!mSidePicked) {
                    mpEnv->pickSide();
                    mSidePicked = 1;
                }
            }
        }
    }
}

// the second switch lists only the game-over states (its dead `b` gone)
void cNetLobby::onMessage(int player, const cNetLobbyEventMessage& msg) {
    switch (msg.mType) {
    case LOBBY_NONE:
    case LOBBY_JOINED:
    case LOBBY_READY:
    case LOBBY_STATE_9:
    default:
        break;
    case LOBBY_LEVEL:
        if (stateOf(mLocal) == LOBBY_NONE) {
            break;
        }
        if (stateOf(mLocal) == LOBBY_JOINED || stateOf(mLocal) == LOBBY_READY) {
            startLevel(msg.mArg);
        } else {
            return;
        }
        break;
    case LOBBY_SWAPPING:
        mMap = msg.mArg;
        break;
    case LOBBY_POST_GAME:
        stateOf(mLocal);
        break;
    case LOBBY_STATE_8:
        if (stateOf(mLocal) == LOBBY_POST_GAME || stateOf(mLocal) == LOBBY_GAME_END || stateOf(mLocal) == LOBBY_QUIT) {
            mpListener->requestExit();
        }
        break;
    }
    if (msg.mType == LOBBY_QUIT) {
        if (!mpEnv->isHost()) {
            // 2 players: the host sends its flags mirrored, local and remote swap here
            cNetGame* game = gGame.mpSession;
            game->mQuitLocal = msg.mQuitRemote;
            game->mQuitRemote = msg.mQuitLocal;
        }
        switch (stateOf(mLocal)) {
        case LOBBY_LEVEL:
        case LOBBY_GAME_END:
        case LOBBY_POST_GAME:
            handleGameOver();
            break;
        }
    } else {
        setLocalState(msg.mType, 0);
    }
}

void cNetLobby::onPlayerInfoMessage(int player, const cNetLobbyPlayerInfoMessage& msg) {
    if (msg.mInfo.mValid) {
#if BUILD_VERSION >= BW2_EU
        // EU: the name is "<plain name>\0NAME:<full name>"; the full one is kept when it is there
        sNetPlayerInfo info = msg.mInfo;
        u32 len = wcslen(info.mName);
        const wchar_t* name = info.mName;
#if BUILD_VERSION == BW2_EU   // JP keeps the plain name (the copy below stays)
        wchar_t* tag = &info.mName[len + 1];
        if (wcsstr(tag, L"NAME:") == tag) {
            name = &info.mName[len + 6];
        }
#endif
        for (u32 i = 0; i <= len; i++) {
            info.mName[i] = name[i];
        }
        mPlayers[1] = info;
#else
        mPlayers[1] = msg.mInfo;
#endif
    }
}

void cNetLobby::onRemoteQuit(int player, const cNetLobbyLeaveMessage& msg) {
    if (mpEnv->isHost()) {
        // 2 players: any remote quitting sets the one remote-quit flag and ends the match
        cNetGame* game = gGame.mpSession;
        game->mQuitLocal = 0;
        game->mQuitRemote = 1;
        handleGameOver();
    }
}

// A mask with one player in it (the lobby's sends to the host).
static inline sNetMask playerMask(int player) {
    sNetMask mask;
    u16 bits = 0;
    bits |= 1 << player;
    mask.mBits = bits;
    return mask;
}

void cNetLobby::sendLocalState() {
    if (!mpEnv->isHost()) {
        sNetMask mask = playerMask(0);  // to the host, player 0
        if (stateOf(mLocal) == LOBBY_READY) {
            mpListener->sendState(stateOf(mLocal), mpEnv->getChoice1(0), mpEnv->getChoice2(0), mpEnv->getChoice3(0),
                                  mask);
        } else {
            mpListener->sendState(stateOf(mLocal), 0, 0, 0, mask);
        }
    }
}

void cNetLobby::broadcast(int type, int arg) {
    mpListener->sendEvent(type, arg, mpEnv->getRemotePlayers());
}

bool cNetLobby::allPresentInState(int state) {
    int present = 0;
    int match = 0;
    for (int i = 0; i < 4; i++) {
        if (mpEnv->isPlayerPresent(i)) {
            present++;
            if (state == mState[i]) {
                match++;
            }
        }
    }
    return present == match;
}

void cNetLobby::setAllStates(int state) {
    for (int i = 0; i < 4; i++) {
        if (mpEnv->isPlayerPresent(i) || i == mLocal) {
            mState[i] = state;
        }
    }
    if (state == LOBBY_QUIT) {
        mQuitRequested = 0;
    }
}

void cNetLobby::startLevel(int map) {
    gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mMap = map;
    gSaveData.getRecord(map);
    cNetGame* game = gGame.mpSession;
    mpSetProfileLevelValue(map - 0x20, game->getLocalPlayer());
    game->sendProfile();
    mMission = map - 0x20;
    mpUpdateStatistics(mpGetFriendIndex(), mMission, 0, 1);
    gGame.setNetworkGame();
    gSaveData.mStatus = (gSaveData.mStatus & 0xF0000000) | 0x1000;     // MPPLAY
    game->mQuitLocal = 0;
    game->mQuitRemote = 0;
    setAllStates(LOBBY_LEVEL);
}

// the timer's double goes straight into the message (stfs) and the time is read back from it; the difference in a local
void cNetLobby::sendTimeSync() {
    if (gShowTimer && mpEnv->isHost()) {
        cNetTimerSyncMessage msg;
        msg.mTime = timerRemaining(0);
        f32 diff = mTimeSent - msg.mTime;
        f32 delta = __fabs(diff);
        if (delta >= 1.0f) {
            mTimeSent = msg.mTime;
            cNetMessageDispatcher* sender = gGame.mpSession->mpPool;
            sNetMask mask = sender->getTargets(1);
            sender->send0(&msg, mask);
        }
    }
}

void cNetLobby::tickReady() {
    if (mpEnv->isHost()) {
        if (mpEnv->getPlayersPresent() == mpEnv->getPlayersExpected()) {      // 2 players,
            if (allPresentInState(LOBBY_READY)) {
                if (!mSidePicked) {
                    mpEnv->pickSide();
                    mSidePicked = 1;
                }
                cNetGame* game = gGame.mpSession;
                int map = mpEnv->getChosenMap();
                if (game->isSwapDone(map)) {
                    broadcast(LOBBY_LEVEL, map);
                    startLevel(map);
                } else {
                    mMap = map;
                    broadcast(LOBBY_SWAPPING, map);
                    setAllStates(LOBBY_SWAPPING);
                }
            }
        }
    }
}

void cNetLobby::tickSwapping(const int* now) {
    cNetGame* game = gGame.mpSession;
    if (mSwapTime != 0) {
        if (mSwapTime < *now) {
            if (game->swapSides()) {
                setAllStates(LOBBY_LEVEL);
                startLevel(mMap);
            } else {
                handleGameOver();
            }
        }
    } else if (mReadyTime == 0) {
        mReadyTime = *now + 2000;
    } else if (mReadyTime < *now) {
        setAllStates(LOBBY_SWAPPING);
        game->dropRemoteSlot();
        mSwapTime = *now + 2000;
    }
}

void cNetLobby::tickGameEnd() {
    bool complete = mpEnv->getPlayersPresent() == mpEnv->getPlayersExpected();
    if (!complete) {
        handleGameOver();
    } else if (mpEnv->isHost()) {
        if (allPresentInState(LOBBY_GAME_END)) {
            broadcast(LOBBY_POST_GAME, 0);
            setAllStates(LOBBY_POST_GAME);
        }
    }
}

void cNetLobby::tickPostGame() {
    if (mQuitRequested) {
        setLocalState(LOBBY_QUIT, 0);
        mQuitRequested = 0;
    } else {
        sendTimeSync();
    }
}

void cNetLobby::tickQuit() {
    setLocalState(LOBBY_STATE_8, 0);
    mpListener->requestExit();
}

sNetPlayerInfo* cNetLobby::getPlayerInfo(int index) {
    return &mPlayers[index];
}

void cNetLobby::setPlayerInfo(int index, sNetPlayerInfo* info) {
    mPlayers[index] = *info;
    if (index == 0) {
        mpListener->sendPlayerInfo(mpEnv->getRemotePlayers());
    }
}

s32 cNetLobby::getState(int player) const {
    return mState[player];
}

void cNetLobby::setLocalState(int state, int notify) {
    mState[mLocal] = state;
    if (state == LOBBY_JOINED || state == LOBBY_READY) {
        gGame.mpSession->sendProfile();
    }
    if (!mpEnv->isHost()) {
        sendLocalState();
    } else if (notify) {
        mpListener->sendState(state, 0, 0, 0, mpEnv->getRemotePlayers());
    }
}

bool cNetLobby::isPostGame() const {
    if (stateOf(mLocal) == LOBBY_POST_GAME || stateOf(mLocal) == LOBBY_GAME_END) {
        return true;
    }
    return false;
}

static inline bool isCoopMission(int mission) {
    return mission >= 20 && mission <= 29;
}

void cNetLobby::gameOverLobbyCallback() {
    if (mMission != -1) {
        cNetGame* game = gGame.mpSession;
        if (isCoopMission(mMission)) {
            printf("Quit/Lost connection (coop match) - forget we started match\n");
            mpUpdateStatistics(mpGetFriendIndex(), mMission, 0, 0);
        } else if (game->mQuitLocal) {
            printf("This player quit (assault/skirmish match) - already lost match\n");
        } else if (game->mQuitRemote) {         // 2 players: one remote-quit flag, the remaining player wins
            printf("Other player quit (assault/skirmish match) - auto win match\n");
            mpUpdateStatistics(mpGetFriendIndex(), mMission, 2, 1);
        } else {
            printf("Lost connection - forget we started match\n");
            mpUpdateStatistics(mpGetFriendIndex(), mMission, 0, 0);
        }
        game->sendProfile();
    } else {
        printf("gameOverLobbyCallback repeat call - mission statistic not updated\n");
    }
    gSaveData.mStatus = (gSaveData.mStatus & 0xF0000000) | 0x2000;     // MPLOBBY
}

void cNetLobbyLink::selectMap(u8 map) {
    gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mMap = map;
    gSaveData.getRecord(map);
    gGame.beginLoad(map);
}

void cNetLobbyLink::requestExit() {
    renderParamsSetEnabled((cRenderParams*)gRenderParams, 1);
    gFrameCopyEnabled = 1;
    gGame.beginLoad(0);
}

void cNetLobbyLink::sendState(int state, char a, char b, char c, sNetMask mask) {
    cNetLobbyStateMessage msg;
    msg.mState = state;
    msg.mChoice1 = a;
    msg.mChoice2 = b;
    msg.mChoice3 = c;
    mpPool->send1(&msg, mask);
}

void cNetLobbyLink::sendEvent(int type, int arg, sNetMask mask) {
    cNetLobbyEventMessage msg;
    cNetGame* game = gGame.mpSession;
    msg.mType = type;
    msg.mArg = arg;
    msg.mQuitLocal = 0;
    msg.mQuitRemote = 0;
    if (type == LOBBY_QUIT && isHost()) {
        // 2 players: local and remote flags are mirrored for the other console
        msg.mQuitLocal = game->mQuitLocal;
        msg.mQuitRemote = game->mQuitRemote;
    }
    mpPool->send1(&msg, mask);
}

void cNetLobbyLink::sendPlayerInfo(sNetMask mask) {
    cNetLobbyPlayerInfoMessage msg;
    msg.mInfo = *gGame.mpSession->mpLobby->getPlayerInfo(0);
#if BUILD_VERSION >= BW2_EU
    // EU: sends the name without accents, then the full name as "NAME:<name>" after its terminator
    u32 len = wcslen(msg.mInfo.mName);
    char name[12];
    char plain[12];
    u8 text[24];
    for (u32 i = 0; i <= len; i++) {
        name[i] = msg.mInfo.mName[i];
    }
    mpUnAccentString(name, plain, 9);
    u32 n = 0;
    for (u32 i = 0; i < len; i++) {
        text[n++] = plain[i];
    }
    text[n++] = 0;
    text[n++] = 'N';
    text[n++] = 'A';
    text[n++] = 'M';
    text[n++] = 'E';
    text[n++] = ':';
    for (u32 i = 0; i < len; i++) {
        text[n++] = name[i];
    }
    text[n++] = 0;
    for (u32 i = 0; i < n; i++) {
        msg.mInfo.mName[i] = text[i];
    }
#endif
    mpPool->send1(&msg, mask);
}

void cNetLobbyLink::sendLeaving(sNetMask mask) {
    cNetLobbyLeaveMessage msg;
    mpPool->send1(&msg, mask);
}

void cNetLobbyLink::pickSide() {
    mpChooseLevelAndSide();
}

u32 cNetLobbyLink::getPlayersPresent() {
    sNetMask mask;
    mask.mBits = mpKnet->mpConnections->mPresentMask;
    return maskCount(&mask.mBits);
}

u32 cNetLobbyLink::getPlayersExpected() {
    return mpGetPlayersExpected();
}

bool cNetLobbyLink::isPlayerPresent(int player) {
    return (mpKnet->mpConnections->mPresentMask & (1 << player)) != 0;
}

int cNetLobbyLink::getLocalPlayer() {
    return mpKnet->mpConnections->getLocalIndex();
}

bool cNetLobbyLink::isHost() {
    int host = mpKnet->mpConnections->mHostIndex;
    int local = getLocalPlayer();
    return local == host;
}

sNetMask cNetLobbyLink::getRemotePlayers() {
    sNetMask result;
    cNetConnectionManager* players = mpKnet->mpConnections;
    u16 mask = players->mPresentMask;
    result.mBits = mask;
    if (mask) {
        result.mBits = mask & ~(1 << players->mLocalIndex);
    }
    return result;
}

u8 cNetLobbyLink::getChosenMap() {
    return mpGetChosenLevel() + 0x20;
}

void cNetLobbyLink::setChoice1(s8 value, int player) {
    mpSetGameType(value, player);
}

void cNetLobbyLink::setChoice2(s8 value, int player) {
    mpSetLevel(value, player);
}

void cNetLobbyLink::setChoice3(s8 value, int player) {
    mpSetPreferredPlayer(value, player);
}

char cNetLobbyLink::getChoice1(int player) {
    return mpGetGameType(player);
}

char cNetLobbyLink::getChoice2(int player) {
    return mpGetLevel(player);
}

char cNetLobbyLink::getChoice3(int player) {
    return mpGetPreferredPlayer(player);
}

sNetMask cNetLobbyLink::getPending(u32 id) {
    return mpKnet->mpObjects->getPending(id);
}
