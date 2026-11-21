// Multiplayer script glue (the wrappers the Lua commands call into the matcher and the profile list), the level
// statistics of a profile, and the effect emitter.
#include "game/net/cMpLevelStats.h"
#include "game/net/cEffectEmitter.h"
#include "game/net/cNandQueue.h"
#include "game/net/cWiiProfile.h"
#include "game/net/cNandFile.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/sdk_calls.h"
#include "game/net/cMatcher.h"
#include "game/cSceneRenderer.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"

// ---- level statistics of a profile ----

cMpLevelStats::cMpLevelStats() {
    reset();
}

void cMpLevelStats::adjust(int level, int category, int increment) {
    if (increment) {
        if (mCount[level][category] < 0xFFFE) {
            mCount[level][category]++;
        }
    } else {
        mCount[level][category]--;
    }
}

void cMpLevelStats::reset() {
    for (int level = MP_STAT_LEVELS; --level >= 0;) {
        for (int category = MP_STAT_CATEGORIES; --category >= 0;) {
            mCount[level][category] = 0;
        }
    }
}

u16 cMpLevelStats::get(int level, int category) const {
    return mCount[level][category];
}

u8 cMpLevelStats::calcRank() const {
    int finished = 0;
    int started = 0;
    for (int level = 0; level <= 9; level++) {
        started += get(level, 0);
        finished += get(level, 2) + get(level, 3) + get(level, 4) + get(level, 5);
    }
    for (int level = 10; level <= 19; level++) {
        started += get(level, 0);
        finished += get(level, 2) + get(level, 3) + get(level, 4) + get(level, 5);
    }
    return rankFromDiff(finished * 2 - started);
}

u8 rankFromDiff(int diff) {
    if (diff >= 200) {
        return 5;
    }
    if (diff >= 100) {
        return 4;
    }
    if (diff >= 50) {
        return 3;
    }
    if (diff >= 25) {
        return 2;
    }
    return diff >= 10;
}

// ---- wrappers the script commands call: matcher and profile list ----

void mpFormatFriendKey(s64 friendCode, void* text) {
    netFormatFriendCode(friendCode, (wchar_t*)text);
}

int mpGetMatchState() {
    return gMatcher.getState();
}

int mpIsOkToChangeFriends() {
    return DWC_CanChangeFriendList() != 0;
}

int mpGetPlayersExpected() {
    return gMatcher.getPlayersExpected();
}

int mpGetGameType(int player) {
    return gMatcher.getGameType(player);
}

int mpGetLevel(int player) {
    return gMatcher.getLevel(player);
}

int mpGetPreferredPlayer(int player) {
    return gMatcher.getPreferredPlayer(player);
}

int mpGetChosenLevel() {
    return gMatcher.getChosenLevel();
}

int mpGetSide() {
    return gMatcher.getSide();
}

int mpGetFriendIndex() {
    return gMatcher.getFriendIndex();
}

int mpGetCurrentProfile() {
    return gWiiProfileList.getCurrent();
}

s64 mpGetOwnFriendCode() {
    return gWiiProfileList.getId();
}

s64 mpGetFriendCode(int index) {
    return gWiiProfileList.getFriendId(index);
}

u8 mpGetFriendRank(int index) {
    return gWiiProfileList.getFriendFlag(index);
}

const wchar_t* mpGetFriendName(int index) {
    return gWiiProfileList.getFriendName(index);
}

u8 mpGetFriendStatusCode(int index) {
    return gWiiProfileList.getFriendStatus(index);
}

int mpGetLevelValue(int level) {
    return gWiiProfileList.getLevelValue(level);
}

f32 mpGetSkill() {
    return gWiiProfileList.getSkill();
}

f32 mpGetSkillUncertainty() {
    return gWiiProfileList.getUncertainty();
}

u8 mpNeedsLoading() {
    return gWiiProfileList.isLoaded();
}

u8 mpNeedsSaving() {
    return gWiiProfileList.mDirty;
}

u16 mpGetStatistic(int profile, int level, int category) {
    return gWiiProfileList.getStat(profile, level, category);
}

f32 mpDefaultSkill() {
    return gDefaultSkill;
}

f32 mpDefaultSkillUncertainty() {
    return gDefaultUncertainty;
}

void mpCreateProfileList() {
    gWiiProfileList.create();
}

void mpSetRecvBuffer(int index, void* buffer) {
    gMatcher.setRecvBuffer(index, buffer);
}

int mpStartMatch(int gameType, int level, int who, int friendIndex, const u8* lockedLevels, int preferredPlayer) {
    return gMatcher.start(gameType, level, who, friendIndex, lockedLevels, preferredPlayer);
}

void mpSetGameType(int value, int player) {
    gMatcher.setGameType(value, player);
}

void mpSetLevel(int value, int player) {
    gMatcher.setLevel(value, player);
}

void mpSetPreferredPlayer(int value, int player) {
    gMatcher.setPreferredPlayer(value, player);
}

void mpChooseLevelAndSide() {
    gMatcher.chooseLevelAndSide();
}

void mpCancelMatch() {
    gMatcher.cancel();
}

void mpSetOpponentSkill(f32 skill, f32 uncertainty) {
    gMatcher.setOpponentSkill(skill, uncertainty);
}

void mpUpdateSkill(int won) {
    gMatcher.updateSkill(won);
}

void mpAttachProfileList(cNetPlatform* platform) {
    gWiiProfileList.attach(platform);
}

int mpRequestLoad() {
    return gWiiProfileList.requestWrite();
}

int mpRequestCreate() {
    return gWiiProfileList.requestRead();
}

int mpRequestSave() {
    return gWiiProfileList.flush();
}

void mpDontSave() {
    gWiiProfileList.clearUserDataDirty();
}

int mpRequestDelete() {
    return gWiiProfileList.requestDelete();
}

void mpSetCurrentProfile(int profile) {
    gWiiProfileList.select(profile);
}

void mpClearProfile(int profile) {
    gWiiProfileList.resetProfile(profile);
}

void mpRemoveOwnStatusTag(const char* key) {
    gWiiProfileList.removeKey(key, 0);
}

void mpSetOwnStatusTag(const char* key, const char* value) {
    gWiiProfileList.setValue(key, value);
}

const char* mpGetFriendStatusTag(const char* key, int index, int* length) {
    return gWiiProfileList.findValue(key, index, length);
}

#if BUILD_VERSION >= BW2_EU
// EU: copies text to out with the Latin-1 accented letters and marks made plain ASCII (UnAccentString)
void mpUnAccentString(const char* text, char* out, int size) {
    u32 length = strlen(text);
    u8 j = 0;
    for (u32 i = 0; i < length; i++) {
        char c;
        switch ((u8)*text) {
        case 0xE0: case 0xE1: case 0xE2: case 0xE4: case 0xE6: c = 'a'; break;
        case 0xC0: case 0xC1: case 0xC2: case 0xC4: case 0xC6: c = 'A'; break;
        case 0xE7: c = 'c'; break;
        case 0xC7: c = 'C'; break;
        case 0xE8: case 0xE9: case 0xEA: case 0xEB: c = 'e'; break;
        case 0xC8: case 0xC9: case 0xCA: case 0xCB: c = 'E'; break;
        case 0xEE: case 0xEF: c = 'i'; break;
        case 0xCE: case 0xCF: c = 'I'; break;
        case 0x9C: case 0xF4: case 0xF6: c = 'o'; break;
        case 0x8C: case 0xD4: case 0xD6: c = 'O'; break;
        case 0xDF: c = 's'; break;
        case 0xF9: case 0xFB: case 0xFC: c = 'u'; break;
        case 0xD9: case 0xDB: case 0xDC: c = 'U'; break;
        case 0x84: case 0x93: case 0x94: c = '"'; break;
        case 0xBA: c = 'o'; break;
        case 0xAA: c = 'a'; break;
        case 0xAB: c = '<'; break;
        case 0xBB: c = '>'; break;
        case 0xBF: c = '?'; break;
        case 0xA1: c = '!'; break;
        case 0x82: c = ','; break;
        case 0x91: c = '\''; break;
        default: c = *text; break;
        }
        text++;
        out[j++] = c;
    }
    out[j] = 0;
}
#endif

int mpAddFriend(s64 friendCode) {
    return gWiiProfileList.addFriend(friendCode);
}

#if BUILD_VERSION >= BW2_EU
// EU: RequestNetworkClose forgets the friends' statuses
void mpClearFriendStatuses() {
    gWiiProfileList.clearFriendStatuses();
}
#endif

void mpSetFriendName(int index, const wchar_t* name) {
    gWiiProfileList.setFriendName(index, name);
}

void mpSetFriendRank(int index, u8 rank) {
    gWiiProfileList.setFriendFlag(index, rank);
}

void mpDeleteFriend(int index) {
    gWiiProfileList.removeFriend(index);
}

void mpSetProfileLevelValue(int arg0, int arg1) {
    gWiiProfileList.setLevelValue(arg0, arg1);
}

void mpUpdateStatistics(int arg0, int arg1, int arg2, int arg3) {
    gWiiProfileList.addStat(arg0, arg1, arg2, arg3);
}

int mpPickLevel(u32 low, u32 high, const u8* locked) {
    return gWiiProfileList.pickLevel(low, high, locked);
}

void mpSetSkill(f32 skill) {
    gWiiProfileList.setSkill(skill);
}

void mpSetSkillUncertainty(f32 uncertainty) {
    gWiiProfileList.setUncertainty(uncertainty);
}

u8 mpGetOwnRank() {
    return gWiiProfileList.mFlag4152;
}

void mpSaveProfileToUndoBuffer() {
    memcpy(gWiiProfileList.mpScratch, &gWiiProfileList.mpProfiles->mProfile[gWiiProfileList.mCurrent], sizeof(cWiiProfile));
}

void mpRestoreProfileFromUndoBuffer() {
    gWiiProfileList.mDirty = 0;
    memcpy(&gWiiProfileList.mpProfiles->mProfile[gWiiProfileList.mCurrent], gWiiProfileList.mpScratch, sizeof(cWiiProfile));
}

// ---- effect emitter ----

cEffectEmitter::cEffectEmitter() {
    mpEffect = 0;
    mFlagA = 0;
    mWanted = 0;
    mStarted = 0;
    mFlagB = 0;
    mReserved = 0;
    mPosition.set(gOrigin);
}

cEffectEmitter::~cEffectEmitter() {
}

void cEffectEmitter::setActive(int active) {
    if (mpEffect) {
        if (active) {
            if (!mWanted && !mStarted) {
                gEffectManager->start(mpEffect, this, (const sVector3*)&mPosition, mFlagA, 0);
                mWanted = active;
                mStarted = 1;
            }
        } else {
            if (!mFlagB && mWanted && mStarted) {
                stop(0);
                mWanted = active;
                mStarted = 0;
            }
        }
    }
}

void cEffectEmitter::setActiveInRange(const void* owner, const sVector4* position, f32 range) {
    setActive(isSphereInFrustum(0, position, 0, range));
}

void cEffectEmitter::init(const cEffectDef* effect, const sVector4* position, int flagA, int flagB) {
    mpEffect = effect;
    if (position) {
        psCopyVec4(&mPosition, position);
    } else {
        psCopyVec4(&mPosition, &gOrigin);
    }
    mFlagA = flagA;
    mWanted = 0;
    mStarted = 0;
    mFlagB = flagB;
}

void cEffectEmitter::setAttach(const cAttachPoint* attach) {
    setAttachPoint(attach);
}

void cEffectEmitter::clear() {
    if (mStarted) {
        stop(0);
    }
    mpEffect = 0;
    mWanted = 0;
    mStarted = 0;
}
