// cObjective (a mission objective: text, colour, flags, players) and the destructor of the HUD marker cDetectMarker.
#include "game/cObjective.h"
#include "game/cDetectMarker.h"
#include "game/cLevelSettings.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/net/cGame.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cHandleOwner.h"

// The flags of cObjective::mFlags and ::mPlayers
enum {
    OBJECTIVE_VISIBLE = 0x1,
    OBJECTIVE_COMPLETE = 0x2,
    OBJECTIVE_SECONDARY = 0x4
};

enum {
    OBJECTIVE_PLAYER_1 = 0x1,
    OBJECTIVE_PLAYER_2 = 0x2,
    OBJECTIVE_PLAYER_3 = 0x4,
    OBJECTIVE_PLAYER_4 = 0x8
};

// leaves the marker list and the current-marker slot (inline in the destructor: it keeps the vptr store)
static inline void unlink(cDetectMarker* marker) {
    if (cDetectMarker::sCurrent == marker) {
        cDetectMarker::sCurrent = 0;
    }
    if (marker->mNext) {
        marker->mNext->mPrev = marker->mPrev;
    }
    if (marker->mPrev) {
        marker->mPrev->mNext = marker->mNext;
    } else {
        cDetectMarker::sHead = marker->mNext;
    }
}

cDetectMarker::~cDetectMarker() {
    unlink(this);
}

// cObjective: registerProperty, save, create, isKindOf, getClass, getClassName and resolve
REFLECT_REGISTER_PROPERTY(cObjective)
REFLECT_SAVE(cObjective)
REFLECT_CREATE(cObjective)
REFLECT_ISKINDOF(cObjective, cGlobalScriptEntity)
REFLECT_RESOLVE(cObjective, cGlobalScriptEntity)
REFLECT_GET_CLASS(cObjective)
REFLECT_PROPERTIES(cObjective, cGlobalScriptEntity)

cObjective::cObjective() {
    mText = 0;
    mColour.r = 0;
    mColour.g = 0;
    mColour.b = 0;
    mColour.a = 0;
    mFlags = 0;
    mPlayers = OBJECTIVE_PLAYER_1 | OBJECTIVE_PLAYER_2 | OBJECTIVE_PLAYER_3 | OBJECTIVE_PLAYER_4;
    mNext = 0;
}

void cObjective::onLevelLoaded() {
    if (mPlayers == 0 && !gGame.mIsNetworkGame) {
        mPlayers = OBJECTIVE_PLAYER_1;
    }
}

extern "C" void objectiveSetVisible(cObjective* self, bool on) {
    if (on) {
        self->mFlags |= OBJECTIVE_VISIBLE;
    } else {
        self->mFlags &= ~OBJECTIVE_VISIBLE;
    }
}

extern "C" void objectiveSetComplete(cObjective* self, bool on) {
    if (on) {
        self->mFlags |= OBJECTIVE_COMPLETE;
    } else {
        self->mFlags &= ~OBJECTIVE_COMPLETE;
    }
}

extern cObjective* gObjectiveCursor;   // the position of objectiveCursorBegin / objectiveCursorNext in the level's list (defined below)

extern "C" cObjective* objectiveCursorBegin(int mode) {
    cObjective* first = gLevelSettings->mTopObjective;
    gObjectiveCursor = first;
    if (first && mode == 0 && !(first->mFlags & OBJECTIVE_VISIBLE)) {
        objectiveCursorNext(0);
    }
    return gObjectiveCursor;
}

extern "C" cObjective* objectiveCursorNext(int mode) {
    cObjective* objective = gObjectiveCursor;
    do {
        if (objective) {
            objective = objective->mNext;
            gObjectiveCursor = objective;
        }
    } while (objective && (mode != 0 || !(objective->mFlags & OBJECTIVE_VISIBLE)));
    return objective;
}

extern "C" bool objectiveHasPlayer(cObjective* self, int player) {
    return (self->mPlayers & objectiveMapPlayerToFlag(self, player)) != 0;
}

extern "C" void objectiveAddPlayer(cObjective* self, int player) {
    self->mPlayers |= objectiveMapPlayerToFlag(self, player);
}

extern "C" void objectiveRemovePlayer(cObjective* self, int player) {
    self->mPlayers &= ~objectiveMapPlayerToFlag(self, player);
}

extern "C" bool objectiveHasPlayerBit(cObjective* self, int player) {
    return (self->mPlayers & (1 << player)) != 0;
}

extern "C" int objectiveMapPlayerToFlag(cObjective* self, int player) {
    switch (player) {
    case 0:
        return OBJECTIVE_PLAYER_1;
    case 1:
        return OBJECTIVE_PLAYER_2;
    case 2:
        return OBJECTIVE_PLAYER_3;
    case 3:
        return OBJECTIVE_PLAYER_4;
    default:
        return OBJECTIVE_PLAYER_1;
    }
}

#include "game/cObjectiveImpl.h"

// ---- reflection statics and property tables ----

#define OBJECTIVE_FLAG(flag) cFlagValue(#flag, flag)

static cFlagsDescriptor sObjectiveFlags("eObjectiveFlags",
    OBJECTIVE_FLAG(OBJECTIVE_VISIBLE) | OBJECTIVE_FLAG(OBJECTIVE_COMPLETE) | OBJECTIVE_FLAG(OBJECTIVE_SECONDARY));

static cFlagsDescriptor sObjectivePlayers("eObjectivePlayers",
    OBJECTIVE_FLAG(OBJECTIVE_PLAYER_1) | OBJECTIVE_FLAG(OBJECTIVE_PLAYER_2) | OBJECTIVE_FLAG(OBJECTIVE_PLAYER_3)
    | OBJECTIVE_FLAG(OBJECTIVE_PLAYER_4));

REFLECT_STATICS(cObjective, cGlobalScriptEntity, cObjective::create, cTypeLink(0))

REFLECT_REGISTRAR(cObjectiveRegistrar, sObjectiveProperties)

inline cObjectiveRegistrar::cObjectiveRegistrar() {
    REFLECT_PROPERTY(cSUInt32PropertyDef, cObjective, "sUInt32", mText, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cObjective, "sU8Color", mColour, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cObjective, "sUInt8", mFlags, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cObjective, "sUInt8", mPlayers, 1, 1);
    REFLECT_PROPERTY(cObjectPropertyDef, cObjective, "cObjective", mNext, 1, 4);
}

cObjective* gObjectiveCursor;
