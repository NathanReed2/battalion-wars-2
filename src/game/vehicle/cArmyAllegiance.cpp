// cArmyAllegiance (the army relations), the army helpers and the static initialiser that registers the class
#include "game/cAirVehicle.h"
#include "game/cAirVehiclePhysicsBase.h"
#include "game/cFlightData.h"
#include "game/cArmyAllegiance.h"
#include "game/cGroundProbe.h"
#include "game/cMatrix4x4.h"
#include "game/cMemTag.h"
#include "game/cMovingUnit.h"
#include "game/cWeaponTable.h"
#include "game/cFollowLink.h"
#include "game/cWorld.h"
#include "game/fastSqrt.h"
#include "game/sAirVehicleBase.h"
#include "game/sVectorXZ.h"
#include "game/net/cPlayerController.h"
#include "game/cRunOverWarningMessage.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cTroop.h"
#include "game/vec_ops.h"
#include "game/cVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cCharacter.h"
#include "game/sCapsule.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/net/cActionStack.h"
#include "game/net/sProbe.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cAirVehicleControls.h"
#include "game/cUnitBrainCommand.h"
#include "game/cAmphibVehicleController.h"
#include "game/cAmphibVehicleNetState.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumPropertyDef.h"
#include "game/cLevelSettings.h"
#include "game/sWaterHit.h"
#include "game/ground_height_calls.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/event_calls.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cCubicCurve.h"
#include "game/sBounds.h"

extern "C" {
int seatIsOccupied(sWeaponSlotMount* mount);
f32 objectQueryGroundHeight(cWorldObject* object);      // (cWorldObject)
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);  // (as physics_calls.h)
}

extern sVector4 gZeroVector4;                           // the inputs' start values
extern f32 gFrameTime;                                // the frame time (cGameLoop)
extern const f32 kNearlyOne;
extern sVector4 gAxisZ;
extern u8 gSkipDamageRules;                                 // set while a landing collision deals the damage (cUnit reads it)

extern cMemTag gLevelTag;                            // the level's memory tag
extern const sVector3 kVec3Zero;

// The controller's ground probe: the base's members are one cGroundProbe (cMovementController.h lists them
// as single members; mSpriteV1 is the probe's mScale, the probe length)

// ---- cArmyAllegiance: an army's relation to each army ----

REFLECT_REGISTER_PROPERTY(cArmyAllegiance)

REFLECT_SAVE(cArmyAllegiance)

cReflect* cArmyAllegiance::create(const cObjectCreateArgs* args) {
    cArmyAllegiance* object = new (gReflectedTag, getPool()) cArmyAllegiance(-1, 0);
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

REFLECT_ISKINDOF(cArmyAllegiance, cBase)

REFLECT_RESOLVE(cArmyAllegiance, cBase)

REFLECT_GET_CLASS(cArmyAllegiance)

REFLECT_PROPERTIES(cArmyAllegiance, cBase)

// the army allied to itself, every other army at the allegiance, the neutral army (5) neutral
cArmyAllegiance::cArmyAllegiance(int army, int allegiance) {
    mArmy = army;
    mAllegiance[0] = allegiance;
    mAllegiance[1] = allegiance;
    mAllegiance[2] = allegiance;
    mAllegiance[3] = allegiance;
    mAllegiance[4] = allegiance;
    mAllegiance[5] = 1;
    mAllegiance[6] = allegiance;
    mMask = 0;
    mMask38 = 0;
    mNeutralMask = 0;
    if (army != -1 && army != 5) {
        mAllegiance[army] = 0;
    }
}

int cArmyAllegiance::getPool() {
    return 0;
}

void cArmyAllegiance::endCreate() {
}

// the masks of the seven armies (Western Frontier, Xylvanian, Tundran Territories, Solar Empire, Underworld, neutral,
// Anglo Isles)
static const u32 sArmyMasks[7] = {1, 2, 0x20, 0x400, 0x800, 0x1000, 0x20000};

extern "C" u32 armyGetMask(int army) {
    return sArmyMasks[army];
}

// the display names of the seven armies
static const char* sArmyNames[7] = {
    "Western Frontier", "Xylvanian", "Tundran Territories", "Solar Empire", "Underworld", "<Neutral>", "Anglo Isles",
};

extern "C" const char* armyGetName(int army) {
    if (army == -1) {
        return "No Valid Army";
    }
    return sArmyNames[army];
}

// the army of a mask (its army bits), -1 for none
extern "C" int armyFromMask(u32 mask) {
    switch (mask & 0x21C23) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 0x20:
        return 2;
    case 0x400:
        return 3;
    case 0x800:
        return 4;
    case 0x1000:
        return 5;
    case 0x20000:
        return 6;
    }
    return -1;
}

void cArmyAllegiance::onLevelLoaded() {
}

// the allegiance's army (allied to itself) and the masks of the other armies by their allegiance
extern "C" void allegianceSetArmy(cArmyAllegiance* allegiance, int army) {
    allegiance->mArmy = army;
    allegiance->mAllegiance[army] = 0;
    for (int i = 0; i < 7; i++) {
        u32 mask = sArmyMasks[i];
        if (i != army) {
            if (allegiance->mAllegiance[i] == 2) {
                allegiance->mMask |= mask;
            } else if (allegiance->mAllegiance[i] == 0) {
                allegiance->mMask38 |= mask;
            } else if (allegiance->mAllegiance[i] == 1) {
                allegiance->mNeutralMask |= mask;
            }
        }
    }
}

// the same army, or (when neutral counts) one of them the neutral army
extern "C" bool armiesAreEqualOrArmy5(int army, int other, int neutral) {
    return army == other || neutral && (other == 5 || army == 5);
}

// the level's allegiance of an army, 0 outside the seven
static inline cArmyAllegiance* levelAllegiance(cLevelSettings* level, int army) {
    if (army >= 0 && army < 7) {
        return level->mAllegiance[army];
    }
    return 0;
}

// the army is the other's enemy; true for an army without an allegiance
extern "C" int armyIsHostile(int army, int other) {
    cLevelSettings* level = gLevelSettings;
    if (levelAllegiance(level, army)) {
        return levelAllegiance(level, army)->mAllegiance[other] == 2;
    }
    return 1;
}

// the army is the other's ally; false for an army without an allegiance
extern "C" bool armiesAreAllied(int army, int other) {
    cLevelSettings* level = gLevelSettings;
    if (levelAllegiance(level, army)) {
        return levelAllegiance(level, army)->mAllegiance[other] == 0;
    }
    return false;
}

// a local player's unit belongs to the army
extern "C" int armyHasLocalPlayer(int army) {
    for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
        if (player && player->mpLocalUnit && army == player->mpLocalUnit->mOwner) {
            return 1;
        }
    }
    return 0;
}

// ---- static initialiser: the allegiance enum type, cArmyAllegiance's name, type list, descriptor and group,
// then its properties ----

static cEnumDescriptor sArmyAllegianceType("eArmyAllegiance",
    cEnumValue("ALLEGIANCE_ALLY", 0) | cEnumValue("ALLEGIANCE_NEUTRAL", 1) | cEnumValue("ALLEGIANCE_ENEMY", 2));

REFLECT_STATICS(cArmyAllegiance, cBase, cArmyAllegiance::create, cTypeLink(0))

// an army's allegiance property: the element of mAllegiance by its registered name
#define ALLEGIANCE_PROPERTY(Name, army) \
    static cEnumPropertyDef s_##Name("eArmyAllegiance", #Name, cArmyAllegiance::registerProperty, \
                                     offsetof(cArmyAllegiance, mAllegiance[army]), 1, 4)

REFLECT_REGISTRAR(cArmyAllegianceRegistrar, sArmyAllegianceRegistrar)

inline cArmyAllegianceRegistrar::cArmyAllegianceRegistrar() {
    ALLEGIANCE_PROPERTY(mWesternFrontierAllegiance, 0);
    ALLEGIANCE_PROPERTY(mXylvanianAllegiance, 1);
    ALLEGIANCE_PROPERTY(mTundranTerritoriesAllegiance, 2);
    ALLEGIANCE_PROPERTY(mSolarEmpireAllegiance, 3);
    ALLEGIANCE_PROPERTY(mUnderWorldAllegiance, 4);
    ALLEGIANCE_PROPERTY(mAngloIslesAllegiance, 6);
}
