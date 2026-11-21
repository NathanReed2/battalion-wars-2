// Mission score board, screen images, the load screen and its progress scope.
#include "game/net/mp_wrappers.h"
#include "game/version.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/sProbeQuery.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetConnectionManager.h"
#include "game/net/cGame.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cSaveData.h"
#include "game/cProfileCounterManager.h"
#include "game/cProfileCounter.h"
#include "game/net/net_calls.h"
#include "game/net/netheap.h"
#include "game/net/cNetLobbyLink.h"
#include "game/net/cNetSlotVacateMessageBase.h"
#include "game/net/cNetSlotOccupantMessageBase.h"
#include "game/net/cNetSlotRequestMessageBase.h"
#include "game/net/cNetSkillMessageBase.h"
#include "game/net/cNetSkirmishScoreMessageBase.h"
#include "game/net/cNetMissionCompleteMessageBase.h"
#include "game/net/cNetDestroyableKillMessageBase.h"
#include "game/net/cNetPickupRemoveMessageBase.h"
#include "game/net/cNetPickupDropMessageBase.h"
#include "game/net/cNetScatterShotMessageBase.h"
#include "game/net/cNetProjectileShotMessageBase.h"
#include "game/net/cNetDamageMessageBase.h"
#include "game/net/cNetBuildingStateMessageBase.h"
#include "game/net/cNetAirVehicleStateMessageBase.h"
#include "game/net/cNetCharacterStateMessageBase.h"
#include "game/net/cNetPathingMessageBase.h"
#include "game/net/cNetAirVehicleMotionMessageBase.h"
#include "game/net/cNetMotionMessageBase.h"
#include "game/net/cNetCoopMarkerAnswerMessageBase.h"
#include "game/net/cNetCoopMarkerPositionMessageBase.h"
#include "game/net/cNetCoopMarkerPlaceMessageBase.h"
#include "game/net/cNetCoopMarkerClearMessageBase.h"
#include "game/net/cNetThrowUnitMessageBase.h"
#include "game/net/cNetCutsceneSkipMessageBase.h"
#include "game/net/cNetCarrierReviveMessage.h"
#include "game/net/cNetLocalControlGrantMessage.h"
#include "game/net/cNetLocalControlRequestMessage.h"
#include "game/net/cNetUnitReviveMessage.h"
#include "game/net/cNetUnitDeactivateMessage.h"
#include "game/net/cNetUnitSpawnMessage.h"
#include "game/net/cNetKillBonusMessage.h"
#include "game/net/cNetLobbyLeaveMessage.h"
#include "game/net/cNetLobbyPlayerInfoMessage.h"
#include "game/net/cNetLobbyEventMessage.h"
#include "game/net/cNetLobbyStateMessage.h"
#include "game/net/cNetVariableNumberMessage.h"
#include "game/net/cNetVariableBoolMessage.h"
#include "game/net/cNetTimerSyncMessage.h"
#include "game/net/cNetInstallationArmyMessage.h"
#include "game/net/cNetCoopMarkerAnswerMessage.h"
#include "game/net/cNetCoopMarkerPositionMessage.h"
#include "game/net/cNetCoopMarkerPlaceMessage.h"
#include "game/net/cNetCoopMarkerClearMessage.h"
#include "game/net/cNetThrowUnitMessage.h"
#include "game/net/cNetCutsceneSkipMessage.h"
#include "game/net/cNetSlotVacateMessage.h"
#include "game/net/cNetSlotOccupantMessage.h"
#include "game/net/cNetSlotRequestMessage.h"
#include "game/net/cNetSkillMessage.h"
#include "game/net/cNetSkirmishScoreMessage.h"
#include "game/net/cNetMissionCompleteMessage.h"
#include "game/net/cNetDestroyableKillMessage.h"
#include "game/net/cNetPickupRemoveMessage.h"
#include "game/net/cNetPickupDropMessage.h"
#include "game/net/cNetScatterShotMessage.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cNetPathingMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cNetObjectMessage.h"
#include "game/net/cLoadProgressScope.h"
#include "game/engine_unit_calls.h"
#include "game/net/cLoadingScreen.h"
#include "game/cFontTable.h"
#include "game/net/cNetDamageBatchMessage.h"
#include "game/net/cNetUnitKilledMessage.h"
#include "game/net/cNetPlayerUnitMessage.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/cMemTag.h"
#include "game/net/settings_calls.h"
#include "game/collision_tests.h"
#include "game/net/cControlBindingList.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/sTreeNode.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/net/sProbe.h"
#include "game/cUnit.h"
#include "game/cWaterVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cGroundVehicle.h"
#include "game/cCharacter.h"
#include "game/net/cNetObject.h"
#include "game/cReflect.h"
#include "game/gamefile_calls.h"
#include "game/cStreamPlayer.h"
#include "game/gameLoop_calls.h"
#include "game/msl_math_calls.h"
#include "game/engine_core_calls.h"
#include "game/net/gcnConsoleReset.h"
#include "game/cStreamPlayer.h"
#include "game/cCheatCodeReaderBase.h"
#include "game/sSprite.h"
#include "game/drawState.h"
#include "game/cShoreGrids.h"
#include "game/homeButton.h"
#include "game/cFont.h"
#include "game/cLog.h"
#include "game/sStringTable.h"
#include "game/engineConstants.h"
#include "game/cHUDMessageBox.h"
#include "game/cArmyAllegiance.h"
#include "game/textureLayer.h"

// milliseconds as seconds
static inline f32 secondsOf(int ms) { return (f32)ms * 0.001f; }

// time stamp in the units of getTimeMs
struct sTimeStamp {
    sTimeStamp() : mTime(0) {}
    int mTime;
};

// ---- game data: string tables and the mission score board ----

cMissionData::cMissionData() {
    clear();
}

cMissionData::~cMissionData() {}

void cMissionData::clear() {
    memset(mScores, 0, sizeof(mScores));
    memset(mKills, 0, sizeof(mKills));
    memset(mEnabled, 0, sizeof(mEnabled));
    mbCaptureBonusAwarded = 0;
    mbScoreLocked = 0;
}

void cMissionData::load(const char* nameA, const char* nameB) {
    stringTableLoad(&mTableA, "data/strings", nameA, 0);
    stringTableLoad(&mTableB, "data/strings", nameB, 0);
}

int cMissionData::classify(cReflect* entity) {
    int unitClass = 4;
    if (entity->isKindOf(&cWaterVehicle::sClass)) {
        unitClass = 3;
    } else if (entity->isKindOf(&cAirVehicle::sClass)) {
        unitClass = 2;
    } else if (entity->isKindOf(&cGroundVehicle::sClass)) {
        unitClass = 1;
    } else if (entity->isKindOf(&cCharacter::sClass)) {
        unitClass = 0;
    }
    return unitClass;
}

void cMissionData::transfer(cNetObject* entity, int newOwner) {
    if (entity->mFlags & 8) {
        return;
    }
    int oldOwner = entity->mOwner;
    u16 points = entity->part88().getMaxHealth();
    u16 cost = entity->getInfo()->mScore;
    int unitClass = classify(entity);
    if (oldOwner == -1) {
        oldOwner = entity->getInfo()->mArmy;
    }
    if (oldOwner == newOwner) {
        return;
    }
    if (oldOwner != -1) {
        mScores[oldOwner].mCur[0] -= points;
        mScores[oldOwner].mCur[2] -= cost;
        if (unitClass < 4) {
            mKills[oldOwner].mType[unitClass].mCur[0]--;
        }
    }
    if (newOwner != -1) {
        mScores[newOwner].mCur[0] += points;
        mScores[newOwner].mCur[2] += cost;
        if (unitClass < 4) {
            mKills[newOwner].mType[unitClass].mCur[0]++;
        }
    }
}

int cMissionData::bonus(int side, int otherSide) {
    sHud* hud;
    int points = 0;
    if (mbScoreLocked == 0 && gLevelSettings->mMode == 3) {
        points = gLevelSettings->mPointsBonus;
        cPlayerControllerView* mode = gPlayerControllers->mpPlayer[0];
        if (mode) {
            hud = mode->mpHud;
            if (hud && hud->mpPanel) {
                hudPanelPostScoreEvent(hud->mpPanel, armyIsHostile(mode->mLocalSide, otherSide), 4);
            }
        }
        mScores[side].mCur[3] += points;
        publish();
    }
    return points;
}

int cMissionData::captureBonus(cNetObject* entity, cNetObject* other) {
    if (mbScoreLocked == 0 && mbCaptureBonusAwarded == 0) {
        int points = gLevelSettings->mPointsCapture;
        mScores[entity->mOwner].mCur[3] += points;
        cPlayerControllerView* mode = gPlayerControllers->mpPlayer[0];
        if (mode) {
            sHud* hud = mode->mpHud;
            if (hud && hud->mpPanel) {
                hudPanelPostScoreEvent(hud->mpPanel, unitOwnersAreAllied(mode->mpLocalUnit, entity), 1);
            }
        }
        mbCaptureBonusAwarded = 1;
        publish();
        return points;
    }
    return 0;
}

// the first local player and its HUD as getters
static inline cPlayerControllerView* localPlayerOf(cPlayerControllers* players) { return players->mpPlayer[0]; }
static inline sHud* hudOf(cPlayerControllerView* player) { return player->mpHud; }

int cMissionData::kill(cNetObject* victim, cReflect* killer) {
    cPlayerControllerView* mode;
    sHud* hud;
    if ((victim->mFlags & 8) == 0 && mbScoreLocked == 0 && gGame.mVictoryArmy == -1 && gGame.mVictoryDanceArmy == -1 &&
        gGame.mDefeatLamentArmy == -1) {
        int owner = victim->mOwner;
        int points = victim->getInfo()->mScore;
        mode = localPlayerOf(gPlayerControllers);
        if (gLevelSettings->mMode == 3) {
            cNetObject* attacker = 0;  // the killer scores only when it is a unit
            if (killer && killer->isKindOf(&cUnit::sClass) && victim != killer) {
                attacker = static_cast<cNetObject*>(killer);
            }
            if (unitIsCommandedByLocalPlayer(gPlayerControllers, victim) || gGame.mpSession->mpPlayerUnits->isPlayerObject(victim)) {
                if (attacker &&
                    (unitIsCommandedByLocalPlayer(gPlayerControllers, attacker) || gGame.mpSession->mpPlayerUnits->isPlayerObject(attacker))) {
                    points += gLevelSettings->mPointsKill;
                    if (mode) {
                        hud = hudOf(mode);
                        if (hud && hud->mpPanel) {
                            hudPanelPostScoreEvent(hud->mpPanel, unitOwnersAreAlliedCopy(mode->mpLocalUnit, victim), 2);
                        }
                    }
                }
            }
            if (attacker && unitOwnersAreHostile(attacker, victim) && mbCaptureBonusAwarded == 0) {
                if (gGame.isLocalPlayerFirst()) {
                    gGame.mpSession->mpMessages->sendKillBonus(victim, attacker);
                }
            }
        }
        mScores[owner].mCur[1] += victim->part88().getMaxHealth();
        mScores[owner].mCur[3] += points;
        int unitClass = classify(victim);
        if (unitClass < 4) {
            mKills[owner].mType[unitClass].mCur[1]++;
        }
        publish();
        return points;
    }
    return 0;
}

void cMissionData::add(cNetObject* entity) {
    if (entity->mFlags & 8) {
        return;
    }
    int owner = entity->getInfo()->mArmy;
    mScores[owner].mCur[0] += entity->part88().getMaxHealth();
    mScores[owner].mCur[2] += entity->getInfo()->mScore;
    int unitClass = classify(entity);
    if (unitClass < 4) {
        mKills[owner].mType[unitClass].mCur[0]++;
    }
}

void cMissionData::revert(bool clearFlag) {
    for (int i = 0; i < 7; i++) {
        mScores[i].mCur[0] -= mScores[i].mCur[1];
        mScores[i].mCur[2] -= mScores[i].mCur[3];
        mScores[i].mCur[3] = 0;
        mScores[i].mCur[1] = 0;
        for (int t = 0; t < 4; t++) {
            mKills[i].mType[t].mCur[0] -= mKills[i].mType[t].mCur[1];
            mKills[i].mType[t].mCur[1] = 0;
        }
    }
    cPlayerControllerView* mode = gPlayerControllers->mpPlayer[0];
    if (mode) {
        if (clearFlag) {
            mbCaptureBonusAwarded = 0;
        }
        if (mode->mpHud && mode->mpHud->mpPanel) {
            hudPanelClearScoreEvents(mode->mpHud->mpPanel);
        }
    }
    gSaveData.mMissionResults.mOpponentScore = 0;
    gSaveData.mMissionResults.mOwnScore = 0;
}

void cMissionData::snapshot() {
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 4; k++) {
            mScores[i].mPrev[k] = mScores[i].mCur[k];
        }
        for (int t = 0; t < 4; t++) {
            mKills[i].mType[t].mPrev[0] = mKills[i].mType[t].mCur[0];
            mKills[i].mType[t].mPrev[1] = mKills[i].mType[t].mCur[1];
        }
    }
}

void cMissionData::accumulate() {
    for (int i = 0; i < 7; i++) {
        for (int k = 0; k < 4; k++) {
            mScores[i].mCur[k] += mScores[i].mPrev[k];
        }
        for (int t = 0; t < 4; t++) {
            mKills[i].mType[t].mCur[0] += mKills[i].mType[t].mPrev[0];
            mKills[i].mType[t].mCur[1] += mKills[i].mType[t].mPrev[1];
        }
    }
    publish();
}

void cMissionData::publish() {
    cPlayerControllerView* mode = gPlayerControllers->mpPlayer[0];
    cLevelSettingsView* rules = gLevelSettings;
    s32 own = mode->mLocalSide;
    gSaveData.mMissionResults.mOwnSide = own;
    s32 other;
    if (own == rules->mArmy[0]) {
        other = rules->mArmy[1];
        gSaveData.mMissionResults.mOpponentSide = other;
    } else {
        other = rules->mArmy[0];
        gSaveData.mMissionResults.mOpponentSide = other;
    }
    gSaveData.mMissionResults.mOpponentScore = mScores[other].mCur[3];
    gSaveData.mMissionResults.mOwnScore = mScores[own].mCur[3];
}

u32 cMissionData::getTextCount() const {
    return mTableA.mCount;
}

const wchar_t* cMissionData::getText(u32 index) {
    if (index >= mTableA.mCount) {
        return stringTableGetEntryText(&mTableB, index - mTableA.mCount);
    }
    return stringTableGetEntryText(&mTableA, index);
}

const sTextEntry* cMissionData::getTextAux(u32 index) {
    if (index >= mTableA.mCount) {
        return (const sTextEntry*)stringTableGetEntry(&mTableB, index - mTableA.mCount);
    }
    return (const sTextEntry*)stringTableGetEntry(&mTableA, index);
}

void cMissionData::summarize() {
    sKillCounts sideA[4];
    sKillCounts sideB[4];
    for (int t = 0; t < 4; t++) {
        sideA[t].mCur[1] = 0;
        sideA[t].mCur[0] = 0;
        sideB[t].mCur[1] = 0;
        sideB[t].mCur[0] = 0;
    }
    for (int i = 0; i < 7; i++) {
        if (mEnabled[i] == 2) {
            for (int t = 0; t < 4; t++) {
                sideB[t].mCur[0] = sideB[t].mCur[0] + mKills[i].mType[t].mCur[0];
                sideB[t].mCur[1] = sideB[t].mCur[1] + mKills[i].mType[t].mCur[1];
            }
        } else if (mEnabled[i] == 1) {
            for (int t = 0; t < 4; t++) {
                sideA[t].mCur[0] = sideA[t].mCur[0] + mKills[i].mType[t].mCur[0];
                sideA[t].mCur[1] = sideA[t].mCur[1] + mKills[i].mType[t].mCur[1];
            }
        }
    }
    { int t = 0; if (t < 4) { do {
        gSaveData.mMissionResults.mKills[0][t][0] = sideA[t].mCur[0];
        gSaveData.mMissionResults.mKills[0][t][1] = sideA[t].mCur[1];
        t++;
    } while (t < 4); } }
    for (int t = 0; t < 4; t++) {
        gSaveData.mMissionResults.mKills[1][t][0] = sideB[t].mCur[0];
        gSaveData.mMissionResults.mKills[1][t][1] = sideB[t].mCur[1];
    }
}

void cMissionData::setEnabled(u8 index, s32 value) {
    if (index >= 7) {
        return;
    }
    mEnabled[index] = value;
}

// adds the field of every score slot that belongs to `side`
#define ADD_SIDE_SLOTS(side, field) \
    if (mEnabled[0] == side) sum += mScores[0].mCur[field]; \
    if (mEnabled[1] == side) sum += mScores[1].mCur[field]; \
    if (mEnabled[2] == side) sum += mScores[2].mCur[field]; \
    if (mEnabled[3] == side) sum += mScores[3].mCur[field]; \
    if (mEnabled[4] == side) sum += mScores[4].mCur[field]; \
    if (mEnabled[5] == side) sum += mScores[5].mCur[field]; \
    if (mEnabled[6] == side) sum += mScores[6].mCur[field];

s32 cMissionData::sumA0() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(1, 0)
    return sum;
}

s32 cMissionData::sumA1() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(1, 1)
    return sum;
}

s32 cMissionData::sumB0() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(2, 0)
    return sum;
}

s32 cMissionData::sumB1() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(2, 1)
    return sum;
}

s32 cMissionData::sumA2() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(1, 2)
    return sum;
}

s32 cMissionData::sumA3() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(1, 3)
    return sum;
}

s32 cMissionData::sumB2() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(2, 2)
    return sum;
}

s32 cMissionData::sumB3() const {
    s32 sum = 0;
    ADD_SIDE_SLOTS(2, 3)
    return sum;
}
#undef ADD_SIDE_SLOTS

// ---- textured sprite ----

extern u8 gWideScreen;              // 16:9 mode
extern s32 gDrawLayerCount;         // draw depth base
#if BUILD_VERSION >= BW2_JP
extern s32 kTextMultiByteGlyphSpacing;  // cFont: the gap after a wide glyph
extern s32 gBitmapFontLineGapExtra;     // cFont: added to a bitmap font's line height
#endif

void cScreenImage::init(const char* name, f32* position, f32* size, int flip) {
    mpTexture = textureFindByName(name);
    if (mpTexture) {
        void* memory = spriteFreelistTake(0x4C);
        if (memory) {
            memory = spriteConstructFromTexture(memory, mpTexture);
        }
        mpSprite = memory;
        if (mpSprite) {
            spriteSetLayerWrap((sSprite*)mpSprite, 0, 5);
            mPos.x = position[0];
            mPos.y = position[1];
            mSize.x = size[0];
            mSize.y = size[1];
            mU0 = 0;
            mV0 = 0;
            mU1 = mpTexture->mWidth;
            mV1 = mpTexture->mHeight;
            if (flip) {
                u16 temp = mU0;
                mU0 = mU1;
                mU1 = temp;
            }
        }
    }
}

void cScreenImage::init(sTexture* texture, void* sprite, f32* position, f32* size) {
    mpTexture = texture;
    mpSprite = sprite;
    mPos.x = videoScreenXToLayoutX(position[0]);
    mPos.y = position[1];
    mSize.x = videoScreenXToLayoutX(size[0]) - mPos.x;
    mSize.y = size[1];
    mU0 = 0;
    mV0 = 0;
    mU1 = texture->mWidth;
    mV1 = texture->mHeight;
    mStretch = 0;
}

static inline sVec2 sumOf(const sVec2& a, const sVec2& b) {
    sVec2 result = {a.x + b.x, a.y + b.y};
    return result;
}

void cScreenImage::draw(u8 alpha) {
    if (mpSprite) {
        spriteBindWithTevColour3((sSprite*)mpSprite);
        u8 colour[4];
        colour[0] = 255;
        colour[1] = 255;
        colour[2] = 255;
        colour[3] = alpha;
        s16 depth = gDrawLayerCount - 12;
        sVec2 from = mPos;
        sVec2 to = sumOf(mSize, mPos);
        if (mStretch) {
            u8 wide = gWideScreen;
            f32 x = from.x;
            if (wide) {
                f32 scale, offset;
                offset = 80.0f;
                scale = 0.75f;
                x = scale * x + offset;
            }
            from.x = x;
            f32 x2 = to.x;
            if (wide) {
                f32 scale, offset;
                offset = 80.0f;
                scale = 0.75f;
                x2 = scale * x2 + offset;
            }
            to.x = x2;
        }
        draw2dTexturedBox(&from, &to, depth, &mU0, &mU1, (const sU8Color*)colour);
    }
}

// ---- load screen ----

extern "C" {
class cViewer;   // not included: its header would move this unit's $N counters (sMessage$4287 would clash with main's name)
}

extern const f32 kNearlyOne;       // font scale of the typed text
#if BUILD_VERSION >= BW2_JP
f32 gProgressBarSlant = 7.0f;        // JP: a steeper slant
#else
f32 gProgressBarSlant = 4.0f;        // slant of the progress bar
#endif
extern cViewer* gFullScreenView;   // render context
extern void* kColourByteBlack;           // 2D state
extern const sVec2 kVec2Zero;     // text alignment (none)

// where the line marker is drawn
static const sVec2 sLineMarkPos = {90.0f, 135.0f};

cLoadingScreen::cLoadingScreen(const f32* topLeft, const f32* bottomRight, const u8* colour)
    : mTextMode(0), mWasPaused(0), mTextDone(0), mFrame(0), mTotalLength(0), mStartTime(0), mPauseTime(0), mDuration(0.0f),
      mFlatBar(1), mDepth(gDrawLayerCount - 11), mClearScreen(0), mPromptBReady(0) {
    mFont = 3;
    f32 left = topLeft[0];
    if (gWideScreen) {
        f32 offset = 80.0f;
        left = offset + 0.75f * left;
    }
    mTopLeft.x = left;
    mTopLeft.y = topLeft[1];
    f32 right = bottomRight[0];
    if (gWideScreen) {
        f32 offset = 80.0f;
        right = offset + 0.75f * right;
    }
    mBottomRight.x = right;
    mBottomRight.y = bottomRight[1];
    mBarColour[0] = colour[0];
    mBarColour[1] = colour[1];
    mBarColour[2] = colour[2];
    mBarColour[3] = colour[3];
    mTotal = 0;
    mProgress = 0;
    mFilled = 0;
    mHintId = 0;
    mHintFont = 3;
    mHintColour[0] = gProbeColour[0];
    mHintColour[1] = gProbeColour[1];
    mHintColour[2] = gProbeColour[2];
    mHintColour[3] = gProbeColour[3];
    mTitleId = 0;
    mTitleFont = 3;
    mTitleColour[0] = gProbeColour[0];
    mTitleColour[1] = gProbeColour[1];
    mTitleColour[2] = gProbeColour[2];
    mTitleColour[3] = gProbeColour[3];
    mHintA.x = 0.0f;
    mHintA.y = 0.0f;
    mHintB.x = 0.0f;
    mHintB.y = 0.0f;
    mHintAlign.x = 0.0f;
    mHintAlign.y = 0.0f;
    mTitleA.x = 0.0f;
    mTitleA.y = 0.0f;
    mTitleB.x = 0.0f;
    mTitleB.y = 0.0f;
    if (gSaveData.mStatus & 0x1160) {
        mFade = 0.0f;
        mClearScreen = 1;
    } else {
        mFade = 3.1415927f;
    }
    mPromptAReady = 0;
    mFadeOut = 0.0f;
    mPhase = 0.0f;
    for (int i = 0; i < 3; i++) {
        mpLines[i] = 0;
        mLineLengths[i] = 0;
    }
}

void cLoadingScreen::begin() {
    start();
}

void cLoadingScreen::end() {
    mTotal = 0;
    mProgress = 0;
    mFilled = 0;
    stop();
}

// draws the lines typed out so far, one marker per line
void cLoadingScreen::drawText(u8 alpha) {
    sVec2 cursor = mTextPos;
#if BUILD_VERSION >= BW2_JP
    cursor.x -= 10.0f;      // JP: the text starts further left
#endif
    sVec2 corner = {0, 0};
    corner.x = cursor.x + mTextSize.x;
    u8 holdClock = 0;
    if (mFrame <= 0) {
        gDiscErrorScreen->mHoldClock = 0;
        mStartTime = OSGetTime();
    } else {
        holdClock = gDiscErrorScreen->mHoldClock;
        gDiscErrorScreen->mHoldClock = 0;
    }
    OSTime now = OSGetTime();
    if (!holdClock) {
        mFrame++;
        if (mWasPaused) {
            mStartTime += OSGetTime() - mPauseTime;
        }
        mWasPaused = 0;
        mPauseTime = now;
    } else {
        if (!mWasPaused) {
            mWasPaused = 1;
            if (!holdClock) {
                mPauseTime = now;
            }
        } else {
            now = mPauseTime;
        }
    }
    f32 elapsed = (f32)OSTicksToMilliseconds(now - mStartTime);
    int total = mTotalLength;
    f32 step = 1500.0f;
    f32 span = mDuration - step;
    u32 lineGap = (u32)((f32)total * step / span);
    u32 chars = total + lineGap * 3;
    int visible = (int)((f32)chars * elapsed / mDuration);
    if ((u32)visible >= chars) {
        visible = chars;
        mTextDone = 1;
    }
    homeButtonDrawIcon();
    if (mLineMark.mpTexture) {
        sVec2 markPos = sLineMarkPos;
        mLineMark.setPos(markPos);
    }
    for (int i = 0; i < 3; i++) {
        if (visible <= 0) {
            break;
        }
        u8 lineAlpha = 255;
        if ((u32)visible < lineGap) {
            lineAlpha = (u32)(visible * 255) / lineGap;
        }
        visible -= lineGap;
        if (mLineMark.mpTexture) {
            sVec2 pos = mLineMark.mPos;
            mLineMark.draw(lineAlpha);
            pos.y += mLineStep;
            mLineMark.setPos(pos);
        }
        wchar_t text[0x804];
        const wchar_t* source = mpLines[i];
        wchar_t* dest = text;
        while (visible > 0 && *source) {
            *dest++ = *source++;
            visible--;
        }
        *dest = 0;
        if (text[0]) {
            u8 colour[4];
            colour[0] = mHintColour[0];
            colour[1] = mHintColour[1];
            colour[2] = mHintColour[2];
            colour[3] = alpha;
            corner.y = cursor.y + mTextSize.y;
            ((sFont*)gFontTable.mpFonts[mFont])->mScale = kNearlyOne;
#if BUILD_VERSION >= BW2_JP
            // JP: the hints are drawn with a one-pixel glyph gap and line gap
            s32 glyphSpacing = kTextMultiByteGlyphSpacing;
            s32 lineGap = gBitmapFontLineGapExtra;
            kTextMultiByteGlyphSpacing = 1;
            gBitmapFontLineGapExtra = 1;
#endif
            textDrawInBox((sFont*)gFontTable.mpFonts[mFont], text, &cursor, &corner, &kVec2Zero, colour, gDrawLayerCount, 0);
            cursor.y += mLineStep;
            ((sFont*)gFontTable.mpFonts[mFont])->mScale = 1.0f;
#if BUILD_VERSION >= BW2_JP
            kTextMultiByteGlyphSpacing = glyphSpacing;
            gBitmapFontLineGapExtra = lineGap;
#endif
        }
    }
}

const f32 kNearlyOne = 0.95f;

// the progress bar, left to right
void cLoadingScreen::drawBar(u8 alpha) {
    u8 colour[4];
    colour[0] = mBarColour[0];
    colour[1] = mBarColour[1];
    colour[2] = mBarColour[2];
    colour[3] = alpha;
    if (mFlatBar) {
        sVec2 end;
        if (mFilled) {
            end.x = mBottomRight.x;
            end.y = mBottomRight.y;
        } else {
            end.x = mTopLeft.x + (f32)mProgress * (mBottomRight.x - mTopLeft.x) / (f32)mTotal;
            end.y = mBottomRight.y;
        }
        draw2dFillRectFloats(&mTopLeft, &end, mDepth, colour);
    } else {
        f32 width;
        if (mFilled) {
            width = mBottomRight.x - mTopLeft.x;
        } else {
            width = (f32)mProgress * (mBottomRight.x - mTopLeft.x) / (f32)mTotal;
        }
        sVec2 topLeft;
        topLeft.x = mTopLeft.x + gProgressBarSlant;
        topLeft.y = mTopLeft.y;
        sVec2 bottomLeft;
        bottomLeft.x = mTopLeft.x;
        bottomLeft.y = mBottomRight.y;
        sVec2 topRight;
        topRight.x = gProgressBarSlant + (mTopLeft.x + width);
        topRight.y = mTopLeft.y;
        sVec2 bottomRight;
        bottomRight.x = mTopLeft.x + width;
        bottomRight.y = mBottomRight.y;
        draw2dQuadFourColours(&topLeft, &bottomLeft, &bottomRight, &topRight, colour, colour, colour, colour, mDepth);
    }
}

void cLoadingScreen::draw() {
    u8 alpha = 255;
    cViewer* context;
    int savedState = tevExchangeColourScale(0);
    if (mFade > 0.0f) {
        alpha = (u8)(127.5f * (f32)cos(mFade) + 127.5f);
        mFade -= 0.17453294f;
    }
    context = gFullScreenView;
    frameBegin();
    viewMakeCurrent(context);
    viewSetClearColour(context, &kColourByteBlack);
    if (alpha == 0 || mClearScreen) {
        s16 topLeft[2];
        s16 bottomRight[2];
        screenGetCorners(topLeft, bottomRight);
        u8 black[4];
        black[0] = 0;
        black[1] = 0;
        black[2] = 0;
        black[3] = 255;
        u16 depth = gDrawLayerCount;
        draw2dFillRect(topLeft, bottomRight, depth - 0x20, black);
        mClearScreen = 0;
    }
    if (alpha) {
        if (mTextMode) {
            mLogo.draw(alpha);
            drawText(alpha);
        } else {
            if (!mFlatBar) {
                drawBar(alpha);
            }
            mLogo.draw(alpha);
            mBackground.draw(alpha);
            if (mFlatBar) {
                drawBar(alpha);
            }
        }
    }
    if (mHintId) {
        sTextEntry entry = *gMissionData->getTextAux(mHintId);
        if (entry.mpText && *entry.mpText) {
            u8 colour[4];
            colour[0] = mHintColour[0];
            colour[1] = mHintColour[1];
            colour[2] = mHintColour[2];
            colour[3] = alpha;
            textDrawInBox((sFont*)gFontTable.mpFonts[mHintFont], entry.mpText, &mHintA, &mHintB, &mHintAlign, colour,
                        gDrawLayerCount, 0);
        }
    }
    if (mTitleId) {
        sVec2 none = {0, 0};
        sTextEntry entry = *gMissionData->getTextAux(mTitleId);
        if (entry.mpText && *entry.mpText) {
            u8 colour[4];
            colour[0] = mTitleColour[0];
            colour[1] = mTitleColour[1];
            colour[2] = mTitleColour[2];
            colour[3] = alpha;
            textDrawInBox((sFont*)gFontTable.mpFonts[mTitleFont], entry.mpText, &mTitleA, &mTitleB, &none, colour,
                        gDrawLayerCount, 0);
        }
    }
    mPhase += 0.08726647f;
    alpha = (u8)(50.0f * (f32)cos(mPhase) + 205.0f);
    if (mPromptA.mpTexture && mPromptAReady && promptsVisible()) {
        const wchar_t* text = gMissionData->getText(2);
        sVec2 topLeft = {520.0f, 384.0f};
        sVec2 bottomRight = {600.0f, 434.0f};
#if BUILD_VERSION >= BW2_JP
        topLeft.x += 25.0f;                 // JP: the prompt starts further right, in every language
#elif BUILD_VERSION >= BW2_EU
        switch (gGame.mLanguage) {
            case 2:                         // EU: the German prompt starts further left
                topLeft.x -= 10.0f;
                break;
        }
#endif
        if (text && *text) {
            u8 colour[4];
            colour[0] = gProbeColour[0];
            colour[1] = gProbeColour[1];
            colour[2] = gProbeColour[2];
            colour[3] = alpha;
#if BUILD_VERSION >= BW2_JP
            // JP: drawn with a two-pixel glyph gap and a one-pixel line gap
            s32 glyphSpacing = kTextMultiByteGlyphSpacing;
            s32 lineGap = gBitmapFontLineGapExtra;
            kTextMultiByteGlyphSpacing = 2;
            gBitmapFontLineGapExtra = 1;
#endif
            textDrawInBox((sFont*)gFontTable.mpFonts[mHintFont], text, &topLeft, &bottomRight, &mHintAlign, colour,
                        gDrawLayerCount, 0);
#if BUILD_VERSION >= BW2_JP
            kTextMultiByteGlyphSpacing = glyphSpacing;
            gBitmapFontLineGapExtra = lineGap;
#endif
        }
        mPromptA.draw(alpha);
    } else if (mPromptB.mpTexture && mPromptBReady) {
        const wchar_t* text = gMissionData->getText(1);
        sVec2 topLeft = {520.0f, 384.0f};
        sVec2 bottomRight = {600.0f, 434.0f};
#if BUILD_VERSION == BW2_EU
        if (gGame.mLanguage != 0 && gGame.mLanguage != 3) {    // EU: not English or Spanish: further left
            topLeft.x -= 32.0f;
        }
#endif
        if (text && *text) {
            u8 colour[4];
            colour[0] = gProbeColour[0];
            colour[1] = gProbeColour[1];
            colour[2] = gProbeColour[2];
            colour[3] = alpha;
            textDrawInBox((sFont*)gFontTable.mpFonts[mHintFont], text, &topLeft, &bottomRight, &mHintAlign, colour,
                        gDrawLayerCount, 0);
        }
        mPromptB.draw(alpha);
    }
    homeButtonDrawIcon();
    f32 fadeOut = clampInPlace(mFadeOut, 0.0f, 1.0f);
    u8 coverAlpha = (u8)(255.0f * fadeOut);
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    u8 cover[4];
    cover[0] = 0;
    cover[1] = 0;
    cover[2] = 0;
    cover[3] = coverAlpha;
    draw2dFillRect(topLeft, bottomRight, (u16)gDrawLayerCount, cover);
    viewClearCurrent(context);
    cControllerWatcher::get().update();
    frameDrawFinish();
    frameEnd();
    resetUpdate(gResetHandler);
    tevExchangeColourScale(savedState);
}

// load-screen progress state
static u8 sProgressActive;
static cProgressSink* sProgressSink;
static int sProgressTotal;
static int sProgressStep;
static u32 sProgressTicks;

static bool loadProgressCallback(const char*, u32 elapsed);

void cLoadingScreen::init(u32 id) {
    mTextMode = 1;
    mStartTime = 0;
    mPauseTime = 0;
    mDuration = 0.0f;
    mWasPaused = 0;
    mTextDone = 0;
    if (id < 0x20) {
        setStrings(0x29E + (id - 1) * 3);
        mDuration = 18500.0f;
    } else {
        gMissionData->getTextCount();
        int rel = id - 0x20;
        bool online = rel >= 0 && rel <= 9;
        if (online) {
            bool host = gGame.mpSession->getLocalPlayer() == 0;
            if (rel == 3) {
                host = !host;
            }
            if (host) {
                setStrings(0x2DD);
            } else {
                setStrings(0x2E0);
            }
            mDuration = 16000.0f;
        } else {
            bool secondBlock = rel >= 10 && rel <= 0x13;
            if (secondBlock) {
                setStrings(0x2DA);
                mDuration = 11000.0f;
            } else {
                setStrings(0x2E3);
                mDuration = 15000.0f;
            }
        }
    }
    mTotalLength = wideStrlen(mpLines[0]) + wideStrlen(mpLines[1]) + wideStrlen(mpLines[2]);
}

void cLoadingScreen::setStrings(int firstId) {
    mpLines[0] = gMissionData->getText(firstId);
    mpLines[1] = gMissionData->getText(firstId + 1);
    mpLines[2] = gMissionData->getText(firstId + 2);
}

cLoadProgressScope::cLoadProgressScope(cProgressSink* sink, int total, u32 ticks) {
    begin(sink, total, ticks);
}

cLoadProgressScope::~cLoadProgressScope() {
    if (mActive) {
        end();
    }
}

void cLoadProgressScope::begin(cProgressSink* sink, int total, u32 ticks) {
    sProgressActive = 1;
    sProgressSink = sink;
    sProgressTotal = total;
    sProgressStep = 0;
    sProgressTicks = ticks;
    setFileReadHook(loadProgressCallback);
    mActive = 1;
}

void cLoadProgressScope::end() {
    while (sProgressStep++ < sProgressTotal) {
        sProgressSink->step();
    }
    sProgressSink = 0;
    setFileReadHook(0);
    sProgressActive = 0;
    mActive = 0;
}

static bool loadProgressCallback(const char*, u32 elapsed) {
    if (elapsed > sProgressTicks) {
        elapsed = sProgressTicks;
    }
    f32 target = (f32)elapsed * (f32)sProgressTotal / (f32)sProgressTicks;
    while (target >= (f32)(sProgressStep + 1)) {
        sProgressStep++;
        sProgressSink->step();
    }
    static sTimeStamp sLastPump;
    if (gGame.mIsNetworkGame) {
        int now;
        int after;
        getTimeMs(&now);
        // pump after 0.1 s, or when the clock went backwards
        if ((f32)(now - sLastPump.mTime) * 0.001f >= 0.1f ||
            (getTimeMs(&after), secondsOf(after) < (f32)sLastPump.mTime * 0.001f)) {
            gGame.mpSession->update();
            int stamp;
            getTimeMs(&stamp);
            sLastPump.mTime = stamp;
        }
    }
    return true;
}

// a 0.0 constant no function reads
extern const f32 gLoadingScreenUnusedZero;
const f32 gLoadingScreenUnusedZero = 0.0f;
