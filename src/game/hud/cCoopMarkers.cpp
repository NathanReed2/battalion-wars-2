// The co-op markers: each co-op player marks a unit for the partner, who answers yes or no (script functions
// "coopMarker...", KNET messages).
#include "game/cHUD.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/net/cCoopMarkers.h"
#include "game/startup_calls.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cPlayerController.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/cObjectiveMarker.h"
#include "game/cBuilding.h"
#include "game/cCapturePoint.h"
#include "game/lua_api.h"
#include "game/hudTargetMarker.h"

extern f32 gNoPauseTime;                            // game time in seconds

// Script functions of the markers, by kind.
static const char* sMarkerNames[] = {
    "coopMarkerFriend",
    "coopMarkerEnemy",
    "coopMarkerCapturePoint",
    "coopMarkerMGN",
    "coopMarkerPlace",
    0
};

cCoopMarkers gCoopMarkers;

cCoopMarkers::cCoopMarkers() {
    mAnswered = 1;
    mpScript = 0;
    mMarkerRangeSq = 225.0f;
    mTime = 0.0f;
    for (int i = COOP_MARKER_PLAYERS; --i >= 0;) {
        mMarker[i] = 0;
        mState[i] = COOP_PLACE;
        mArmy[i] = -1;
    }
}

int cCoopMarkers::getLocalPlayer() {
    return gGame.mpSession->getLocalPlayer();
}

void cCoopMarkers::init(lua_State* script, cObjectiveMarker* first, cObjectiveMarker* second, f32 value) {
    mpScript = script;
    mMarkerRangeSq = value;
    mMarker[0] = first;                             // 2 players: only slots 0 and 1 are set up
    mMarker[1] = second;
    mState[0] = COOP_PLACE;
    mState[1] = COOP_PLACE;
    mAnswered = 1;
    mArmy[0] = -1;
    mArmy[1] = -1;
    mTime = 0.0f;
    first->mbCoopMarker = 1;
    second->mbCoopMarker = 1;
}

void cCoopMarkers::initArmies() {
    int me = getLocalPlayer();
    if (me != -1) {
        cPlayerController* controller = static_cast<cPlayerController*>(gGame.getPlayerView(me));
        int army = controller->mArmy;
        int other = 1 - me;                         // 2 players
        cNetObject* partner = gGame.mpSession->mpPlayerUnits->getSlotObject(other);
        if (partner) {
            mArmy[other] = partner->mOwner;
            mArmy[me] = army;
        }
    }
}

void cCoopMarkers::reset() {
    for (int i = COOP_MARKER_PLAYERS; --i >= 0;) {
        mMarker[i] = 0;
    }
    mpScript = 0;
    mTime = 0.0f;
}

void cCoopMarkers::answer(int player, u8 agree) {
    if (player == getLocalPlayer()) {
        if (mAnswered) {                            // nothing to answer
            return;
        }
        mAnswered = 1;
        gGame.mpSession->mpPlayerUnits->sendCoopMarkerAnswer(agree);
    }
    callScript(player, agree ? "coopMarkerYes" : "coopMarkerNo");
}

void cCoopMarkers::clearForUnit(cNetObject* unit) {
    clear(armyGetPlayerId(unit->mOwner));
}

void cCoopMarkers::clear(int player) {
    objectiveMarkerSetVisible(mMarker[player], 0, 0, 1);
    if (player == getLocalPlayer()) {
        gGame.mpSession->mpPlayerUnits->sendCoopMarkerClear();
    }
    if (mState[player] != COOP_PLACE) {
        int other = 1 - player;                     // 2 players
        cNetObject* target = mMarker[player]->mAttachedTo;
        if (mState[other] == COOP_PLACE || mMarker[other]->mAttachedTo != target) {
            target->mMarkFlags &= ~0x1000;
        }
    }
}

void cCoopMarkers::setVisible(int player, int show) {
    if (player > -1 && player < COOP_MARKER_PLAYERS) {
        objectiveMarkerSetVisible(mMarker[player], show, 0, 0);
    }
}

void cCoopMarkers::setVisibleForUnit(cNetObject* unit, int show) {
    int me = getLocalPlayer();
    if (me != -1) {
        int other = 1 - me;                         // 2 players
        int army = static_cast<cPlayerController*>(gGame.getPlayerView(me))->mArmy;
        setVisible(army == unit->mOwner ? me : other, show);
    }
}

void cCoopMarkers::place(int player, cNetObject* target) {
    if (isMarking(1 - player, target)) {            // 2 players
        answer(player, 1);
        return;
    }
    cObjectiveMarker* marker = mMarker[player];
    if (target == marker->mAttachedTo && (target->mMarkFlags & 0x1000)) {
        return;
    }
    int kind = getKind(target);
    if (kind == COOP_PLACE) {
        return;
    }
    clear(player);
    mState[player] = kind;
    marker->mAttachedTo = target;
    objectiveMarkerSetVisible(marker, 1, 1, 1);
    target->mMarkFlags |= 0x1000;
    union {
        u32 word;
        sColour colour;
    } tint;
    tint.word = armyGetColour(mArmy[player]);
    target->mColour = tint.colour;
    if (player == getLocalPlayer()) {
        gGame.mpSession->mpPlayerUnits->sendCoopMarkerPlace(target);
        playFeedback();
    } else {
        mAnswered = 0;
    }
    callScript(player, sMarkerNames[mState[player]]);
}

void cCoopMarkers::placeAt(int player, const f32* position) {
}

void cCoopMarkers::placeSelected(int player) {
    cNetObject* object = gGame.mpSession->mpMessages->getObject(gGame.mpSession->mpPlayerUnits->mSlots[player].mObjectId);
    if (mMarker[player]->mAttachedTo == object && (object->mMarkFlags & 0x1000)) {
        clear(player);
    } else {
        f32 now = gNoPauseTime;
        if (mTime < now) {
            mTime = 5.0f + now;
            place(player, object);
        }
    }
}

bool cCoopMarkers::isShown(int player) const {
    return mMarker[player]->mFlags & 1;
}

int cCoopMarkers::getKind(cNetObject* target) {
    if (target->isKindOf(&cCapturePoint::sClass) || target->getUnitHolder()) {
        return COOP_CAPTURE_POINT;
    }
    int myArmy = gCoopMarkers.mArmy[getLocalPlayer()];
    int army = target->mOwner;
    if (target->isKindOf(&cBuilding::sClass) && target->seatListGetCount() && !armyIsHostile(myArmy, army)) {
        return COOP_MGN;
    }
    army = target->mOwner;
    if (armyIsHostile(myArmy, army)) {
        return COOP_ENEMY;
    }
    return armiesAreAllied(myArmy, army) ? COOP_FRIEND : COOP_PLACE;
}

void cCoopMarkers::callScript(int player, const char* name) {
    cHUDMessageBox* state = hudGetByPlayerIndex(0)->mpPanel;
    state->mbNextInterrupts = 1;
    lua_pushstring(mpScript, name);
    lua_gettable(mpScript, LUA_GLOBALSINDEX);
    lua_pushnumber(mpScript, player);
    lua_call(mpScript, 1, 0);
}

bool cCoopMarkers::isMarking(int player, cNetObject* target) const {
    bool marking = false;
    cObjectiveMarker* marker = mMarker[player];
    if (mState[player] != COOP_PLACE && marker->mAttachedTo == target && (target->mMarkFlags & 0x1000)) {
        marking = true;
    }
    return marking;
}

void cCoopMarkers::playFeedback() {
    hudPlaySoundAtCamera(hudGetByPlayerIndex(0), 0x27, 0, 0);
}
