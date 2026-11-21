// cMatcher (part 1): construction, match setup (keys and filter string), connect, worker thread, skill update.
// Matcher states (mState): 1 ready; start/connect -> 3 (job queued) or 4 (searching) or 2 (failed to start);
// netMatchedHandler: success -> 1, failure -> 2; pump: step done -> 4, step timed out -> 5.
#include "game/net/mp_wrappers.h"
#include "game/net/cMatcher.h"
#include "game/net/cGame.h"
#include "game/net/net_calls.h"
#include "game/net/sdk_calls.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"

// Level key names for the match keys: levels 0-9, 10-19, 20-29, then the three game-type keys
static const char* const sLevelKeys[30] = {
    "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10",
    "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9", "A10",
    "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "C10",
};

// Game-type keys, right behind the level keys
static const char* const sTypeKeys[3] = { "S", "A", "C" };

// Match key names (DWC match keys; the matcher advertises the values below)
const char* const gMatchKeyPlayer = "PLAYER";
const char* const gMatchKeySkill = "SKILL";
const char* const gMatchKeyUncertainty = "UNCERTAINTY";
const char* const gMatchVersionKey[2] = { "VERSION_4", 0 };
const char* const gMatchKeyStarted = "STARTED";
const char* const gMatchKeyFinished = "FINISHED";
const f32 gDefaultSkill = 10.0f;                 // read by mpScript mpDefaultSkill
const f32 gDefaultUncertainty = 8.333333f;       // read by mpScript mpDefaultSkillUncertainty
const int gMatchKeyValue = 1;

// Standard normal CDF at x = 0.00, 0.01 ... 4.00, read by netCdfLookup
const f32 gCdfTable[401] = {
#include "game/net/matcher_cdf.h"
};

static void netMatchedHandler(int success);
static void netMatchedCallback(int error, int cancel, int self, int isServer, int index, void* param);
static void* netConnectJob(void* param);
static void* netPollThread(void* param);

cMatcher gMatcher;

// Skill model: a TrueSkill-style rating (skill, uncertainty) with a table-driven normal CDF.
extern "C" double exp(double);      // exp (MSL; hint)

struct ConnectJob {
  u8 numEntry;
  const char* filter;
  DWCMatchedCallback matched;
  void* matchedParam;
  DWCEvalPlayerCallback eval;
  void* evalParam;
};

// Defined below: each caller before its helpers.
static f32 netCdfLookup(f32 x);
static f32 netNormalCdf(f32 x, f32 mean, f32 deviation);
static f32 netVFunction(f32 t, f32 e);
static f32 netWFunction(f32 t, f32 e);
static void netUpdateRating(int won, f32* outSkill, f32* outUncertainty, f32 skill, f32 uncertainty, f32 oppSkill,
                            f32 oppUncertainty);
static f32 netMatchQuality(f32 skillA, f32 uncertaintyA, f32 skillB, f32 uncertaintyB);

cMatcher::cMatcher() {
    mCallbackPending = 0;
    mSideChosen = 0;
    mChosenLevel = -1;
    mSide = -1;
    mState = MATCHER_READY;
    mKeyCount = 0;
    mOpponentSkill = 0.0f;
    mOpponentUncertainty = 1.0f;
    mError = 0;
    mGameType[0] = -1;
    mGameType[1] = -1;
    mLevel[0] = -1;
    mLevel[1] = -1;
    mPreferredPlayer[0] = -1;
    mPreferredPlayer[1] = -1;
    mThreadRunning = 0;
    mCallbackSuccess = 0;
    mFilter[0] = 0;
}

cMatcher::~cMatcher() {
}

void cMatcher::setRecvBuffer(int index, void* buffer) {
    mpRecvBuffer[index] = buffer;
}

// the arguments are StartMatchMaking's: game type, level, who (1 = friend), friend, locked, preferred player
int cMatcher::start(int gameType, int level, int who, int friendIndex, const u8* lockedLevels, int preferredPlayer) {
    setGameType(gameType, 0);
    setLevel(level, 0);
    setPreferredPlayer(preferredPlayer, 0);
    setGameType(-1, 1);
    setLevel(-1, 1);
    setPreferredPlayer(-1, 1);
    mSideChosen = 0;
    mKeyCount = 0;
    int i = 30;
    while (--i >= 0) {
        mLockedLevels[i] = lockedLevels[i];
    }
    if (who == 1) {
        return connect(who, friendIndex);
    }
    const char* version = gMatchVersionKey[0];
    DWC_AddMatchKeyInt(mKeyCount++, version, &gMatchKeyValue);
    if (level >= 0) {
        const char* levelKey = sLevelKeys[level];
        sprintf(mFilter, "%s = 1 and %s = 1", version, levelKey);
        DWC_AddMatchKeyInt(mKeyCount++, levelKey, &gMatchKeyValue);
        DWC_AddMatchKeyInt(mKeyCount++, sTypeKeys[gameType], &gMatchKeyValue);
    } else {
        setLevel(-1, 0);
        setPreferredPlayer(-1, 0);
        if (gameType == -1) {
            sprintf(mFilter, "%s = 1", version);
            DWC_AddMatchKeyInt(mKeyCount++, sTypeKeys[0], &gMatchKeyValue);
            DWC_AddMatchKeyInt(mKeyCount++, sTypeKeys[1], &gMatchKeyValue);
            DWC_AddMatchKeyInt(mKeyCount++, sTypeKeys[2], &gMatchKeyValue);
        } else {
            const char* typeKey = sTypeKeys[gameType];
            sprintf(mFilter, "%s = 1 and %s = 1", version, typeKey);
            DWC_AddMatchKeyInt(mKeyCount++, typeKey, &gMatchKeyValue);
        }
        switch (gameType) {
        case -1:
            addLevelKeys(0, 30);
            break;
        case 0:
            addLevelKeys(10, 10);
            break;
        case 1:
            addLevelKeys(0, 10);
            break;
        case 2:
            addLevelKeys(20, 10);
            break;
        }
    }
    if (addSkillKeys()) {
        return connect(who, -1);
    }
    return 0;
}

void cMatcher::setGameType(int value, int player) {
    mGameType[player] = value;
}

void cMatcher::setLevel(int value, int player) {
    mLevel[player] = value;
}

void cMatcher::setPreferredPlayer(int value, int player) {
    mPreferredPlayer[player] = value;
}

int cMatcher::getState() const {
    return mState;
}

int cMatcher::getPlayersExpected() const {
    return 2;       // 2 players
}

int cMatcher::getGameType(int player) const {
    return mGameType[player];
}

int cMatcher::getLevel(int player) const {
    return mLevel[player];
}

int cMatcher::getPreferredPlayer(int player) const {
    return mPreferredPlayer[player];
}

int cMatcher::getChosenLevel() const {
    return mChosenLevel;
}

int cMatcher::getSide() const {
    return mSide;
}

int cMatcher::getFriendIndex() const {
    return mFriendIndex;
}

void cMatcher::cancel() {
    switch (mState) {
    case MATCHER_SEARCHING:
        stopPollThread();
    case MATCHER_IDLE:
        DWC_CancelMatching();
        break;
    case MATCHER_READY:
        gGame.mpSession->closeKnet();
        gGame.clearNetworkGame();
        break;
    case MATCHER_TIMED_OUT:
        break;
    }
}

void cMatcher::setOpponentSkill(f32 skill, f32 uncertainty) {
    mOpponentSkill = skill;
    mOpponentUncertainty = uncertainty;
}

// applies the result of a game to the current profile's skill
void cMatcher::updateSkill(int won) {
    f32 skill = mpGetSkill();
    f32 uncertainty = mpGetSkillUncertainty();
    netUpdateRating(won, &skill, &uncertainty, skill, uncertainty, mOpponentSkill, mOpponentUncertainty);
    mpSetSkill(skill);
    mpSetSkillUncertainty(uncertainty);
}

// once both consoles' choices are in: the level (random among the allowed when neither picked one) and the side
void cMatcher::chooseLevelAndSide() {
    if (mSideChosen) {
        mSide = 1 - mpGetLevelValue(mChosenLevel);
    } else {
        int level = mLevel[0] > mLevel[1] ? mLevel[0] : mLevel[1];
        mChosenLevel = level;
        if (level == -1) {
            int type = mGameType[0] > mGameType[1] ? mGameType[0] : mGameType[1];
            int low;
            int count;
            switch (type) {
            case -1:
                low = 0;
                count = 30;
                break;
            case 0:
                low = 10;
                count = 10;
                break;
            case 1:
                low = 0;
                count = 10;
                break;
            case 2:
                low = 20;
                count = 10;
                break;
            }
            mChosenLevel = mpPickLevel(low, low + count - 1, mLockedLevels);
        }
        int theirs = mPreferredPlayer[1];
        if (mPreferredPlayer[0] == theirs) {
            mSide = 1 - mpGetLevelValue(mChosenLevel);
        } else if (mPreferredPlayer[0] != -1) {
            mSide = mPreferredPlayer[0];
        } else {
            mSide = 1 - theirs;
        }
    }
    mSideChosen = 1;
}

// DWC's matched callback; runs the handler here, or defers it to pump() when the worker thread is running
static void netMatchedCallback(int error, int cancel, int self, int isServer, int index, void* param) {
    int success = 0;
    if (error == 0 && cancel == 0) {
        success = 1;
    }
    gMatcher.mError = error;
    if (!gMatcher.mThreadRunning) {
        netMatchedHandler(success);
    } else {
        OSLockMutex(&gMatcher.mMutex);
        gMatcher.mCallbackPending = 1;
        gMatcher.mCallbackSuccess = success;
        OSUnlockMutex(&gMatcher.mMutex);
    }
}

// the match finished (success) or failed; success hands every remote peer a receive buffer and starts the session
static void netMatchedHandler(int success) {
    if (success) {
        gMatcher.mState = MATCHER_READY;
        int next = 0;
        for (int aid = 0; aid < DWC_GetNumConnectionHost(); aid++) {
            if (aid != DWC_GetMyAID()) {
                DWC_SetRecvBuffer(aid, gMatcher.mpRecvBuffer[next++], 0x1000);
            }
        }
        u8 myAid = DWC_GetMyAID();
        u8 other = myAid == 0 ? 1 : 0;      // 2 players: the other console's AID
        gGame.mpSession->setupRoles(myAid, other);
    } else {
        gMatcher.mState = MATCHER_FAILED;
        gGame.clearNetworkGame();
    }
}

// skill/uncertainty after a game against an opponent (win or loss)
static void netUpdateRating(int won, f32* outSkill, f32* outUncertainty, f32 skill, f32 uncertainty, f32 oppSkill,
                         f32 oppUncertainty) {
    f32 delta = won ? skill - oppSkill : oppSkill - skill;
    f32 c = (f32)sqrt(8.680555f + (uncertainty * uncertainty + oppUncertainty * oppUncertainty));
    f32 v = netVFunction(delta / c, 0.0f);
    f32 w = netWFunction(delta / c, 0.0f);
    f32 shift = v * (uncertainty * uncertainty) / c;
    shift = won ? shift : -shift;
    f32 ratio = uncertainty / c;
    *outSkill = skill + shift;
    *outUncertainty = (f32)sqrt(uncertainty * uncertainty * (1.0f - w * (ratio * ratio)) + kSkillTauSquared);
    *outSkill = clampInPlace(*outSkill, 1.0f, 25.0f);
}

// score of a candidate opponent (higher is better): rating match, plus how often they finish games
int netScoreCandidate(int theirPick, int myPick, f32 pickPenalty, f32 skill, f32 uncertainty, f32 oppSkill,
                          f32 oppUncertainty, f32 matchScale, f32 oppStarted, f32 oppFinished, f32 finishScale) {
    bool samePick = false;
    if (theirPick != -1 && theirPick == myPick) {
        samePick = true;
    }
    if (samePick) {
        if (skill < oppSkill) {
            skill -= pickPenalty;
        } else {
            skill += pickPenalty;
        }
    }
    f32 quality = netMatchQuality(skill, uncertainty, oppSkill, oppUncertainty);
    int matchPart = (int)(quality * matchScale);
    f32 finishRatio = oppStarted == 0.0f ? 1.0f : oppFinished / oppStarted;
    int finishPart = (int)(finishScale * finishRatio);
    return matchPart + finishPart + 1;
}

// how evenly two ratings match (0..1)
static f32 netMatchQuality(f32 skillA, f32 uncertaintyA, f32 skillB, f32 uncertaintyB) {
    f32 diff = skillB - skillA >= 0.0f ? skillB - skillA : skillA - skillB;
    f32 c = (f32)sqrt(8.680555f + (uncertaintyA * uncertaintyA + uncertaintyB * uncertaintyB));
    f32 inner = netNormalCdf(0.5f, diff, c);
    f32 outer = netNormalCdf(-0.5f, diff, c);
    f32 quality = 5.0f * (inner - outer);
    if (quality <= 1.0f) {
        return quality;
    }
    return 1.0f;
}

// CDF of a normal distribution (mean, deviation) at x
static f32 netNormalCdf(f32 x, f32 mean, f32 deviation) {
    f32 t = (x - mean) / deviation;
    if (t < 0.0f) {
        return 1.0f - netCdfLookup(-t);
    }
    return netCdfLookup(t);
}

// table lookup of the standard normal CDF for x >= 0
static f32 netCdfLookup(f32 x) {
    if (x > 4.0f) {
        return gCdfTable[400];
    }
    f32 scaled = x / 4.0f;
    return gCdfTable[(int)(kCdfTableSize * scaled)];
}

// v(t, e) = pdf(t - e) / cdf(t - e)
static f32 netVFunction(f32 t, f32 e) {
    f32 sqrtTwoPi = (f32)sqrt(6.2831855f);
    f32 pdf = (f32)exp(-((t - e) * (t - e)) / 2.0f);
    return pdf / sqrtTwoPi / netNormalCdf(t - e, 0.0f, 1.0f);
}

static f32 netWFunction(f32 t, f32 e) {
    return netVFunction(t, e) * (t + netVFunction(t, e) - e);
}

// advertises levels base .. base + count - 1
void cMatcher::addLevelKeys(int base, int count) {
    int i = base + count;
    while (--i >= base) {
        DWC_AddMatchKeyInt(mKeyCount++, sLevelKeys[i], &gMatchKeyValue);
    }
}
static ConnectJob sConnectJob;

// runs DWC_ConnectToAnybodyAsync on the worker thread
int cMatcher::queueConnectJob(u8 numEntry, const char* filter, DWCMatchedCallback matched, void* matchedParam,
                              DWCEvalPlayerCallback eval, void* evalParam) {
    sConnectJob.numEntry = numEntry;
    sConnectJob.filter = filter;
    sConnectJob.matched = matched;
    sConnectJob.matchedParam = matchedParam;
    sConnectJob.eval = eval;
    sConnectJob.evalParam = evalParam;
    return gNetPlatform->startThread(netConnectJob, &sConnectJob, 1);
}

// worker thread that steps DWC (netPollThread); created suspended
void cMatcher::startPollThread() {
    OSInitSemaphore(&mSemaphore, 0);
    OSInitMutex(&mMutex);
    OSLockMutex(&mMutex);
    mStopThread = 0;
    gNetPlatform->startThread(netPollThread, this, 0);
}

void cMatcher::stopPollThread() {
    mStopThread = 1;
    gNetPlatform->resumeThread();
    int result;
    while (!gNetPlatform->joinThread(&result)) {
        OSYieldThread();
    }
    mThreadRunning = 0;
}

// joins the connect job: 0 while it runs, 1 when DWC accepted the request (state 4; a match that already arrived
// went through netMatchedHandler), -1 when DWC refused it (state 2)
int cMatcher::pollConnect() {
    int result = 0;
    if (gNetPlatform->joinThread(&result)) {
        int success = result != 0;
        if (mCallbackPending) {
            netMatchedHandler(mCallbackSuccess);
            success = mCallbackSuccess;
        }
        if (success) {
            if (!mCallbackPending) {
                mState = MATCHER_SEARCHING;
            }
            gGame.setNetworkGame();
            if (!mCallbackPending) {
                startPollThread();
            }
            return 1;
        }
        mState = MATCHER_FAILED;
        return -1;
    }
    return 0;
}

// lets the worker run one DWC step and waits for it (1000 ms, 12 ms after a time-out)
int cMatcher::pump() {
    OSUnlockMutex(&mMutex);
    gNetPlatform->resumeThread();
    u32 timeout = 1000;
    if (mState == MATCHER_TIMED_OUT) {
        timeout = 12;
    }
    s32 signalled = OSTryWaitSemaphore(&mSemaphore);
    if (signalled <= 0) {
        u32 waited = 0;
        while (waited < timeout) {
            u32 start = OSGetTick();
            u32 left = timeout - waited;
            OSSleepTicks(OSMillisecondsToTicks(left > 3 ? 3 : left));
            waited += (OSGetTick() - start) / (OS_TIMER_CLOCK / 1000);
            signalled = OSTryWaitSemaphore(&mSemaphore);
            if (signalled > 0) {
                break;
            }
        }
    }
    OSLockMutex(&mMutex);
    if (signalled > 0) {
        if (mCallbackPending) {
            stopPollThread();
            netMatchedHandler(mCallbackSuccess);
            if (!mCallbackSuccess && mError) {
                DWC_ShutdownFriendsMatch();
                mError = 0;
            }
        } else {
            mState = MATCHER_SEARCHING;
        }
    } else {
        mState = MATCHER_TIMED_OUT;
        gNetPlatform->suspendThread();
    }
    return signalled > 0;
}

// worker job; returns its parameter when DWC accepted the request
static void* netConnectJob(void* param) {
    ConnectJob* job = (ConnectJob*)param;
    bool ok = DWC_ConnectToAnybodyAsync(job->numEntry, job->filter, job->matched, job->matchedParam, job->eval, job->evalParam);
    return ok ? job : 0;
}

// worker thread body (netPollThread): one DWC step per resume
static void* netPollThread(void* param) {
    cMatcher* matcher = (cMatcher*)param;
    while (!matcher->mStopThread) {
        matcher->mThreadRunning = 1;
        DWC_ProcessFriendsMatch();
        OSSignalSemaphore(&matcher->mSemaphore);
        OSSuspendThread(OSGetCurrentThread());
    }
    return 0;
}

// starts the DWC request (2 players: numEntry 2) as the worker job (anybody) or directly (friends)
int cMatcher::connect(int who, int friendIndex) {
    int ok = 0;
    mFriendIndex = friendIndex;
    switch (who) {
    case 0: {
        mCallbackPending = 0;
        mCallbackSuccess = 0;
        const char* filter = mFilter[0] == 0 ? 0 : mFilter;
        ok = queueConnectJob(2, filter, netMatchedCallback, this, netEvaluateCandidate, this);   // 2 players
        if (ok) {
            mState = MATCHER_CONNECT_QUEUED;
            return 1;
        }
        break;
    }
    case 1:
        if (friendIndex == -1) {
            ok = DWC_ConnectToFriendsAsync(0, 0, 2, 1, netMatchedCallback, this, netEvaluateCandidate, this) != 0;   // 2 players
        } else {
            u8 friendId = friendIndex;
            ok = DWC_ConnectToFriendsAsync(&friendId, 1, 2, 1, netMatchedCallback, this, netEvaluateCandidate, this) != 0;   // 2 players
        }
        break;
    }
    if (ok) {
        mState = MATCHER_SEARCHING;
        gGame.setNetworkGame();
        mCallbackPending = 0;
        mCallbackSuccess = 0;
        startPollThread();
    } else {
        mState = MATCHER_FAILED;
    }
    return ok;
}
