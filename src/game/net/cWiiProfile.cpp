// cWiiProfileList and cWiiProfile (the Wii multiplayer profile, its friend list and NAND save), plus the matcher's
// candidate evaluation (netEvaluateCandidate, cMatcher::addSkillKeys) and the match key names.
#include "game/net/mp_wrappers.h"
#include "game/net/cMatcher.h"
#include "game/net/cGame.h"
#include "game/net/cWiiProfile.h"
#include "game/net/net_calls.h"
#include "game/net/sdk_calls.h"
#include "game/version.h"
#include "game/cCubicCurve.h"
#include "game/cGUISoundWidget.h"
#include "game/cLog.h"
#include "game/fxMath.h"

cWiiProfileList gWiiProfileList;

static const int kProfileBlockSize = 0x135E0;

// Rating of a player without one (the named defaults of cMatcher.h are read by other units)
static const f32 kUnratedSkill = 10.0f;
static const f32 kUnratedUncertainty = 8.333333f;

// read by name by cMatcher.cpp's netUpdateRating
const f32 kSkillTauSquared = 0.0069444436f;

static inline bool isFriendIndex(int index) {
    return index >= 0 && index <= 63;
}

static inline bool isLevelIndex(int level) {
    return level >= 0 && level <= 29;
}

// DWC candidate evaluation callback (passed by cMatcher::connect); higher scores are matched first
int netEvaluateCandidate(int index, void* param) {
    if (gMatcher.mThreadRunning) {
        OSLockMutex(&gMatcher.mMutex);
    }
    f32 skill = mpGetSkill();
    f32 uncertainty = mpGetSkillUncertainty();
    f32 oppSkill = parseFloatText(DWC_GetMatchStringValue(index, gMatchKeySkill, "0.0"));
    f32 oppUncertainty = parseFloatText(DWC_GetMatchStringValue(index, gMatchKeyUncertainty, "0.0"));
    if (oppSkill == 0.0f || oppUncertainty == 0.0f) {
        oppSkill = kUnratedSkill;
        oppUncertainty = kUnratedUncertainty;
    }
    const char* startedText = DWC_GetMatchStringValue(index, gMatchKeyStarted, "0");
    const char* finishedText = DWC_GetMatchStringValue(index, gMatchKeyFinished, "0");
    f32 oppStarted = parseFloatText(startedText);
    f32 oppFinished = parseFloatText(finishedText);
    int theirPick = DWC_GetMatchIntValue(index, gMatchKeyPlayer, -1);
    int score = netScoreCandidate(theirPick, gMatcher.mPreferredPlayer[0], 5.0f, skill, uncertainty, oppSkill,
                               oppUncertainty, 2048.0f, oppStarted, oppFinished, 256.0f);
    if (gMatcher.mThreadRunning) {
        OSUnlockMutex(&gMatcher.mMutex);
    }
    return score;
}

// read by name by cMatcher.cpp's netCdfLookup
const f32 kCdfTableSize = 401.0f;

// adds the SKILL, UNCERTAINTY, STARTED and FINISHED match keys (rating text and played/finished totals)
int cMatcher::addSkillKeys() {
    f32 skill = mpGetSkill();
    f32 uncertainty = mpGetSkillUncertainty();
    if (skill == 0.0f || uncertainty == 0.0f) {
        skill = kUnratedSkill;
        uncertainty = kUnratedUncertainty;
        mpSetSkill(skill);
        mpSetSkillUncertainty(uncertainty);
    }
    sprintf(mSkillText, "%.10f", skill);
    DWC_AddMatchKeyString(mKeyCount++, gMatchKeySkill, mSkillText);
    sprintf(mUncertaintyText, "%.10f", uncertainty);
    DWC_AddMatchKeyString(mKeyCount++, gMatchKeyUncertainty, mUncertaintyText);
    u32 started = 0;
    u32 finished = 0;
    int level = 30;
    while (--level >= 0) {
        started += mpGetStatistic(-1, level, 0);
        finished += mpGetStatistic(-1, level, 5) + mpGetStatistic(-1, level, 4) + mpGetStatistic(-1, level, 3) +
                    mpGetStatistic(-1, level, 2) + mpGetStatistic(-1, level, 1);
    }
    sprintf(mStartedText, "%d", started);
    DWC_AddMatchKeyString(mKeyCount++, gMatchKeyStarted, mStartedText);
    sprintf(mFinishedText, "%d", finished);
    return (u8)DWC_AddMatchKeyString(mKeyCount++, gMatchKeyFinished, mFinishedText) != 0;
}

cWiiProfile::cWiiProfile() {
    reset();
}

void cWiiProfile::reset() {
    mOwnStats.reset();
    int i = 30;
    while (--i >= 0) {
        mLevelValue[i] = 0;
    }
    memset(this, 0, 0x40);
    memset(mFriendKey, 0, 0x300);
    mSkill = mpDefaultSkill();
    mUncertainty = mpDefaultSkillUncertainty();
    mField6728 = -1;
    i = 64;
    while (--i >= 0) {
        wiiFriendClear(&mFriend[i]);
    }
}

// adds a friend by id; 0 on success, -1 invalid id, -2 already a friend, -3 list full, -4 own id
int cWiiProfile::addFriend(u64 id) {
    if (id == getId()) {
        return -4;
    }
    if (!DWC_CheckFriendKey(this, id)) {
        return -1;
    }
    cWiiFriendKey key;
    DWC_CreateFriendKeyToken(&key, id);
    int i = 64;
    while (--i >= 0) {
        if (DWC_IsEqualFriendData(&mFriendKey[i], &key) == 1 || (DWC_IsValidFriendData(&mFriendKey[i]) && mFriend[i].mId == id)) {
            return -2;
        }
    }
    int j = 64;
    while (--j >= 0) {
        if (!DWC_IsValidFriendData(&mFriendKey[j])) {
            mFriendKey[j] = key;
            wchar_t name[16];
            mpFormatFriendKey(id, name);
            wiiFriendSetIdAndName(&mFriend[j], id, name);
            return 0;
        }
    }
    return -3;
}

void cWiiProfile::setFriendName(int index, const wchar_t* name) {
    wiiFriendSetName(&mFriend[index], name);
}

void cWiiProfile::setFriendFlag(int index, u8 flag) {
    mFriend[index].mFlag = flag;
}

void cWiiProfile::removeFriend(int index) {
    DWC_DeleteBuddyFriendData(&mFriendKey[index]);
    wiiFriendClear(&mFriend[index]);
}

void cWiiProfile::setLevelValue(int level, u32 value) {
    mLevelValue[level] = value;
}

// bumps a statistic of a friend (when the index is a friend) and of the profile itself
void cWiiProfile::addStat(int friendIndex, int level, int category, int increment) {
    if (isFriendIndex(friendIndex)) {
        wiiFriendAdjustStat(&mFriend[friendIndex], level, category, increment);
    }
    mOwnStats.adjust(level, category, increment);
}

u64 cWiiProfile::getId() {
    return DWC_CreateFriendKey(this);
}

u64 cWiiProfile::getFriendId(int index) {
    return mFriend[index].mId;
}

u8 cWiiProfile::getFriendFlag(int index) {
    if (DWC_IsValidFriendData(&mFriendKey[index])) {
        return mFriend[index].mFlag;
    }
    return 0;
}

const wchar_t* cWiiProfile::getFriendName(int index) {
    if (DWC_IsValidFriendData(&mFriendKey[index])) {
        return mFriend[index].mName;
    }
    return L"";
}

u32 cWiiProfile::getLevelValue(int level) {
    if (isLevelIndex(level)) {
        return mLevelValue[level];
    }
    return 0;
}

// statistic of a friend, or of the profile itself when the index is not a friend
u16 cWiiProfile::getStat(int friendIndex, int level, int category) {
    if (isFriendIndex(friendIndex)) {
        cWiiFriend* entry = &mFriend[friendIndex];
        if (entry->mId == 0) {
            return 0;
        }
        return wiiFriendGetStat(entry, level, category);
    }
    return mOwnStats.get(level, category);
}

// picks a level in [first, last] among the allowed ones, favouring those played least
int cWiiProfile::pickLevel(int first, int last, const u8* allowed) {
    u16 played[30];
    u16 weight[30];
    int candidate[30];
    u16 minPlayed = 0xFFFF;
    u16 maxPlayed = 0;
    u16 count = 0;
    for (u16 level = first; level <= last; level++) {
        if (allowed[level]) {
            candidate[count++] = level;
            played[level] = getStat(-1, level, 0);
            u16 times = played[level];
            maxPlayed = maxPlayed > times ? maxPlayed : times;
            minPlayed = minPlayed < times ? minPlayed : times;
        }
    }
    int total = 0;
    u16 range = maxPlayed - minPlayed;
    u16 quarter = range >> 2;
    int step = quarter < 1 ? 1 : quarter;
    for (u16 i = 0; i < count; i++) {
        int level = candidate[i];
        u16 value = range - (played[level] - minPlayed);
        weight[level] = value > (u16)step ? value : step;
        total += weight[level];
    }
    int roll = (u16)randomU16Below((u16)total) + 1;
    u16 position = 0;
    int chosen = 0;
    while (roll > 0) {
        chosen = candidate[position];
        roll -= weight[chosen];
        position = (position + 1) % count;
    }
    return chosen;
}

// The save file names.
static const char* const kNoCopyFile = "/nocopy";
static const char* const kSaveFile = "BWiiMP.dat";

// id as "ddd ddd ddd ddd" (12 digits, zero padded, in groups of three)
void netFormatFriendCode(u64 id, wchar_t* out) {
    wchar_t digits[16];
    wideStringFromInteger(id, digits, 10);
    int length = wideStrlen(digits);
    wideStrncpy(digits, L"000000000000", 16);
    wideStringFromInteger(id, digits + 12 - length, 10);
    wchar_t* end = digits + 12;
    wchar_t* dst = out + 16;
    int group = 4;
    while (end -= 3, dst -= 4, --group >= 0) {     // steps both pointers in the loop test
        dst[0] = end[0];
        dst[1] = end[1];
        dst[2] = end[2];
        dst[3] = L' ';
    }
    out[15] = 0;
}

cWiiProfileList::cWiiProfileList() {
    mpNet = 0;
    mCurrent = 0;
    mpProfiles = 0;
    mpScratch = 0;
    mLoaded = 1;
    mDirty = 0;
    mFlag4152 = 0;
    mOwnStatus[0] = 0;
}

// allocates the three profiles (32 byte aligned, count in the array header) and a scratch profile
// the block built by placement new: its member array is constructed by the inline loop (no null test per profile)
void cWiiProfileList::create() {
    heapAlignTop(0x20, 0, 4);
    void* memory = heapAlloc(kProfileBlockSize, 0, 4);
    cWiiProfileBlock* block = new (memory) cWiiProfileBlock;
    mpProfiles = block;
    block->mCount = 3;
    heapAlignTop(0x20, 0, 4);
    mpScratch = (cWiiProfile*)heapAlloc(sizeof(cWiiProfile), 0, 4);
}

static void netOnFriendStatus(int index, int status, const char* statusText);
static void netOnUserDataChanged(void);
static void netOnFriendListChanged(void);

// connects the profile list to the DWC friends-match object
void cWiiProfileList::attach(cNetPlatform* net) {
    int i = 0x40;
    while (--i >= 0) {
        mStatus[i] = 0;
        mStatusText[i][0] = 0;
    }
    mpNet = net;
    cWiiProfile* profile = &current();
    wchar_t* gameInfo = gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mName;  // the save profile's wide name
    net->configure(profile, gameInfo, profile->mFriendKey, 0x40, onUpdate, netOnFriendStatus, netOnUserDataChanged,
                   netOnFriendListChanged);
}

void cWiiProfileList::select(int index) {
    mCurrent = index;
    mFlag4152 = mpProfiles->mProfile[index].mOwnStats.calcRank();
}

void cWiiProfileList::resetProfile(int index) {
    mpProfiles->mProfile[index].reset();
    mDirty = 1;
}

// removes "~key=value" from the own status string; publishes it unless quiet
void cWiiProfileList::removeKey(const char* key, int quiet) {
    if (strlen(key) != 0) {
        char pattern[0x100];
        sprintf(pattern, "~%s", key);
        char* entry = strstr(mOwnStatus, pattern);
        if (entry) {
            char* next = entry + 1;
            while (*next != 0 && *next != '~') {
                next++;
            }
            strcpy(entry, next);
            if (quiet == 0) {
                DWC_SetOwnStatusString(mOwnStatus);
            }
        }
    }
}

// sets key=value in the own status string (dropping the oldest numbered keys when it grows past 0x100)
void cWiiProfileList::setValue(const char* key, const char* value) {
    if (strlen(key) == 0 || strlen(value) == 0) {
        return;
    }
    removeKey(key, 1);
    char status[0x100];
    sprintf(status, "%s~%s=%s", mOwnStatus, key, value);
    while (strlen(status) + strlen(mOwnStatus) + 1 >= 0x100) {
        char* entry = strchr(mOwnStatus, '~');
        while (entry) {
            if (entry[1] >= '0' && entry[1] <= '9') {
                char* end = entry + 2;
                while (*end != 0 && *end != '=') {
                    end++;
                }
                if (end - (entry + 1) == 15) {
                    char oldest[16];
                    strncpy(oldest, entry + 1, 16);
                    oldest[15] = 0;
                    removeKey(oldest, 1);
                    break;
                }
            }
            entry = strchr(entry + 1, '~');
        }
    }
    strcpy(mOwnStatus, status);
    DWC_SetOwnStatusString(mOwnStatus);
}

// value of "~key=value" in a friend's status string; its length goes to *length (-1 when absent)
const char* cWiiProfileList::findValue(const char* key, int index, int* length) {
    if (strlen(key) == 0) {
        return 0;
    }
    *length = -1;
    char pattern[0x100];
    sprintf(pattern, "~%s", key);
    const char* text = mStatusText[index];
    if (text == 0 || text[0] == 0) {
        return 0;
    }
    const char* entry = strstr(text, pattern);
    if (entry == 0) {
        return 0;
    }
    const char* value = entry + 1;
    while (*value != 0 && *value != '=') {
        value++;
    }
    value++;
    const char* end = value;
    while (*end != 0 && *end != '~') {
        end++;
    }
    *length = end - value;
    return value;
}

int cWiiProfileList::addFriend(u64 id) {
    int result = current().addFriend(id);
    if (result == 0) {
        if (mpNet && mpNet->mState == NETSTATE_UP) {
            mpNet->updateServers();
        }
        mDirty = 1;
    }
    return result;
}

#if BUILD_VERSION >= BW2_EU
// EU: forgets every friend's status (RequestNetworkClose, through mpClearFriendStatuses)
void cWiiProfileList::clearFriendStatuses() {
    int i = 0x40;
    while (--i >= 0) {
        mStatus[i] = 0;
        mStatusText[i][0] = 0;
    }
}
#endif

void cWiiProfileList::setFriendName(int index, const wchar_t* name) {
    cWiiProfile* profile = &current();
    if (wideStrcmp(profile->getFriendName(index), name)) {
        mDirty = 1;
    }
    profile->setFriendName(index, name);
}

void cWiiProfileList::setFriendFlag(int index, u8 flag) {
    cWiiProfile* profile = &current();
    if (flag != profile->getFriendFlag(index)) {
        mDirty = 1;
    }
    profile->setFriendFlag(index, flag);
}

void cWiiProfileList::setLevelValue(int level, u32 value) {
    current().setLevelValue(level, value);
    mDirty = 1;
}

void cWiiProfileList::addStat(int friendIndex, int level, int category, int increment) {
    current().addStat(friendIndex, level, category, increment);
    mDirty = 1;
    mFlag4152 = current().mOwnStats.calcRank();
}

void cWiiProfileList::removeFriend(int index) {
    current().removeFriend(index);
    mDirty = 1;
#if BUILD_VERSION >= BW2_EU
    // EU: forgets the removed friend's status
    mStatus[index] = 0;
    mStatusText[index][0] = 0;
#endif
    if (mpNet && mpNet->mState == NETSTATE_UP) {
        mpNet->updateServers();
    }
}

void cWiiProfileList::setSkill(f32 skill) {
    current().mSkill = skill;
    mDirty = 1;
}

void cWiiProfileList::setUncertainty(f32 uncertainty) {
    current().mUncertainty = uncertainty;
    mDirty = 1;
}

int cWiiProfileList::getCurrent() const {
    return mCurrent;
}

u64 cWiiProfileList::getId() {
    return current().getId();
}

u64 cWiiProfileList::getFriendId(int index) {
    return current().getFriendId(index);
}

u8 cWiiProfileList::getFriendFlag(int index) {
    return current().getFriendFlag(index);
}

const wchar_t* cWiiProfileList::getFriendName(int index) {
    return current().getFriendName(index);
}

u8 cWiiProfileList::getFriendStatus(int index) const {
    return mStatus[index];
}

u32 cWiiProfileList::getLevelValue(int level) {
    return current().getLevelValue(level);
}

f32 cWiiProfileList::getSkill() {
    return current().mSkill;
}

f32 cWiiProfileList::getUncertainty() {
    return current().mUncertainty;
}

u8 cWiiProfileList::isLoaded() const {
    return mLoaded;
}

u16 cWiiProfileList::getStat(int friendIndex, int level, int category) {
    return current().getStat(friendIndex, level, category);
}

int cWiiProfileList::pickLevel(int first, int last, const u8* allowed) {
    return current().pickLevel(first, last, allowed);
}

// DWC update callback
void cWiiProfileList::onUpdate(int error, int changed) {
    if (error) {
        DWC_Printf(2, "error in cWiiProfileList::onUpdate\n");
    }
    if (changed) {
        gWiiProfileList.mDirty = 1;
    }
}

// DWC friend status callback; a friend that posted "Play?" for us gets "No!" back
static void netOnFriendStatus(int index, int status, const char* statusText) {
    gWiiProfileList.mStatus[index] = status;
    strncpy(gWiiProfileList.mStatusText[index], statusText, 0x100);
    if (gGame.mbFrontend == 0 || gGame.mState != 2) {
        int length = 0;
        char code[16];
        wchar_t wideCode[16];
        netFormatFriendCode(gWiiProfileList.getId(), wideCode);
        stringCopyWideToNarrow(code, wideCode);
        const char* reply = gWiiProfileList.findValue(code, index, &length);
        if (length > 0 && strncmp(reply, "Play?", 5) == 0) {
            netFormatFriendCode(gWiiProfileList.getFriendId(index), wideCode);
            stringCopyWideToNarrow(code, wideCode);
            gWiiProfileList.setValue(code, "No!");
        }
    }
}

static void netOnUserDataChanged(void) {
    gWiiProfileList.mDirty = 1;
}

static void netOnFriendListChanged(void) {
    gWiiProfileList.mDirty = 1;
}

// queues the profile block for writing to the save file
int cWiiProfileList::requestWrite() {
    mLoaded = 0;
    if (gNandQueue.postRead(kSaveFile, mpProfiles, kProfileBlockSize)) {
        return gNandQueue.postPath6(kNoCopyFile);
    }
    return 0;
}

// queues a read of the save file into the profile block
int cWiiProfileList::requestRead() {
    if (gNandQueue.postCreate(kSaveFile, mpProfiles, kProfileBlockSize)) {
        const char* noCopy = kNoCopyFile;
        if (gNandQueue.postPath6(noCopy)) {
            return gNandQueue.postPath5(noCopy);
        }
    }
    return 0;
}

// saves the profile block when anything changed; 1 when there was nothing to save
int cWiiProfileList::flush() {
    cWiiProfile* profile = &current();
    if (mDirty || (profile->getId() != 0 && DWC_CheckDirtyFlag(profile))) {
        mDirty = 0;
        if (profile->getId() != 0) {
            DWC_ClearDirtyFlag(profile);
        }
        if (gNandQueue.postWrite(kSaveFile, mpProfiles, kProfileBlockSize)) {
            return gNandQueue.postPath6(kNoCopyFile);
        }
        return 0;
    }
    return 1;
}

void cWiiProfileList::clearUserDataDirty() {
    DWC_ClearDirtyFlag(&current());
    mDirty = 1;
}

// queues deletion of the save file
int cWiiProfileList::requestDelete() {
    if (gNandQueue.postDelete(kSaveFile)) {
        return gNandQueue.postPath6(kNoCopyFile);
    }
    return 0;
}
