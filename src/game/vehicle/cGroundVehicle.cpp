// The timed unit table of cUnit, then cGroundVehicleBase and cGroundVehicle: reflection functions,
// factories, constructors, the vehicle's own virtuals and the static property tables.
#include "game/cTimedUnitList.h"
#include "game/cGroundVehicleBase.h"
#include "game/gNoObject.h"
#include "game/msgQueue.h"
#include "game/cGroundVehicle.h"
#include "game/cGroundVehicleImpl.h"
#include "game/cGroundVehiclePhysicsBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/pathTileGrid.h"
#include "game/script_calls.h"
#include "game/net/cGame.h"
#include "game/cPathSearchNode.h"
#include "game/cUnit.h"
#include "game/cLevelDescription.h"
#include "game/cGroundVehicleSounds.h"
#include "game/cGroundVehicleController.h"
#include "game/cGroundVehicleNetState.h"
#include "game/cGroundVehiclePhysics.h"
#include "game/cPhysicsObject.h"
#include "game/cGroundVehicleSoundBase.h"

extern "C" void timedUnitTableClear(cTimedUnitList* table) {
    for (u16 i = 0; i < 8; i++) {
        table->mEntries[i].mpUnit = 0;
        table->mEntries[i].mExpiry = 0.0f;
    }
    table->mCount = 0;
}

extern "C" bool timedUnitTableAddUnit(cTimedUnitList* table, cUnit* unit, f32 seconds) {
    for (u16 i = 0; i < 8; i++) {
        if (table->mEntries[i].mpUnit == unit) {
            table->mEntries[i].mExpiry = seconds + gGameTime;
            return true;
        }
    }
    if (unit->mpPlayer) {
        return timedUnitTablePushFront(table, unit, seconds);
    }
    for (u16 i = 0; i < 8; i++) {
        if (!table->mEntries[i].mpUnit) {
            table->mEntries[i].mpUnit = unit;
            table->mEntries[i].mExpiry = seconds + gGameTime;
            table->mCount++;
            return true;
        }
    }
    return false;
}

extern "C" bool timedUnitTablePushFront(cTimedUnitList* table, cUnit* unit, f32 seconds) {
    timedUnitTableExpireUnit(table, unit, 0);
    sTimedUnitEntry old;
    sTimedUnitEntry carried = table->mEntries[0];
    table->mEntries[0].mpUnit = unit;
    table->mEntries[0].mExpiry = seconds + gGameTime;
    u16 i = 1;
    while (carried.mpUnit && i < 8) {
        old.mpUnit = table->mEntries[i].mpUnit;
        old.mExpiry = table->mEntries[i].mExpiry;
        table->mEntries[i].mpUnit = carried.mpUnit;
        table->mEntries[i].mExpiry = carried.mExpiry;
        carried.mpUnit = old.mpUnit;
        carried.mExpiry = old.mExpiry;
        i++;
    }
    return true;
}

extern "C" void timedUnitTableExpireUnit(cTimedUnitList* table, cUnit* unit, u32 compact) {
    for (u16 i = 0; i < 8; i++) {
        if (table->mEntries[i].mpUnit == unit) {
            table->mEntries[i].mExpiry = 0.0f;
        }
    }
    timedUnitTableRemoveExpired(table, compact);
}

extern "C" bool timedUnitTableHasUnit(cTimedUnitList* table, cUnit* unit) {
    for (int i = 0; i < 8; i++) {
        if (table->mEntries[i].mpUnit == unit) {
            return true;
        }
    }
    return false;
}

extern "C" void timedUnitTableRemoveExpired(cTimedUnitList* table, u32 compact) {
    f32 now = gGameTime;
    table->mCount = 0;
    for (int i = 0; i < 8; i++) {
        if (table->mEntries[i].mpUnit) {
            if (now > table->mEntries[i].mExpiry) {
                table->mEntries[i].mpUnit = 0;
                table->mEntries[i].mExpiry = 0.0f;
            } else {
                table->mCount++;
            }
        }
    }
    if (compact != 1) {
        return;
    }
    int i;
    u16 used = 0;
    for (i = 0; i < 8; i++) {
        if (table->mEntries[i].mpUnit) {
            table->mEntries[used].mpUnit = table->mEntries[i].mpUnit;
            table->mEntries[used].mExpiry = table->mEntries[i].mExpiry;
            used++;
        }
    }
    for (u32 i = used; i < 8; i++) {
        table->mEntries[i].mpUnit = 0;
        table->mEntries[i].mExpiry = 0.0f;
    }
}

REFLECT_REGISTER_PROPERTY(cGroundVehicleBase)

REFLECT_SAVE(cGroundVehicleBase)

REFLECT_CREATE(cGroundVehicleBase)

REFLECT_ISKINDOF(cGroundVehicleBase, cSurfaceVehicleBase)

REFLECT_RESOLVE(cGroundVehicleBase, cSurfaceVehicleBase)
REFLECT_GET_CLASS(cGroundVehicleBase)
REFLECT_PROPERTIES(cGroundVehicleBase, cSurfaceVehicleBase)

int cGroundVehicleBase::getPool() {
    return 0;
}

void cGroundVehicleBase::endCreate() {
}

void cGroundVehicleBase::onLevelLoaded() {
    cSurfaceVehicleBase::onLevelLoaded();
    if (!mPhysicsBaseNewEngine) {
        mPhysicsBaseNewEngine = mPhysicsBase;
    }
}

cGroundVehicleBase::cGroundVehicleBase() {
    mPhysicsBase = 0;
    mPhysicsBaseNewEngine = 0;
    mpGroundVehicleSoundBase = 0;
    mPathFindingMaxGradient = 1;
    mPathFindingMinWaterDepth = 0;
    mPathFindingMaxWaterDepth = 0;
}

cSurfaceVehiclePhysicsBase* cGroundVehicleBase::getPhysicsBase(int engine) {
    if (engine == 1) {
        return mPhysicsBaseNewEngine;
    }
    return mPhysicsBase;
}

REFLECT_REGISTER_PROPERTY(cGroundVehicle)

REFLECT_SAVE(cGroundVehicle)

REFLECT_CREATE(cGroundVehicle)

REFLECT_ISKINDOF(cGroundVehicle, cSurfaceVehicle)

REFLECT_RESOLVE(cGroundVehicle, cSurfaceVehicle)
REFLECT_GET_CLASS(cGroundVehicle)
REFLECT_PROPERTIES(cGroundVehicle, cSurfaceVehicle)

cGroundVehicle::cGroundVehicle() : mMovement((cMovingUnit*)this) {
    mpPhysics = 0;
    mBase = 0;
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cGroundVehicleNetState(this);
    }
}

void cGroundVehicle::onLevelLoaded() {
    mpTypeData = mBase;
    s32 kind = gGame.mpMissionInfo->mPhysEngine;
    if (kind != 2) {
        mPhysEngine = kind;
    }
    cGroundVehiclePhysics* controller = new (gLevelTag, 0) cGroundVehiclePhysics(getSurfaceVehicleBase()->getPhysicsBase(mPhysEngine), mPhysEngine);
    mpPhysics = controller;
    controller->attach(reinterpret_cast<cPhysicsObject*>(this));   // cPhysicsObject: the partial interface of the unit classes
    if (mBase->getGroundVehicleSoundBase()) {
        cGroundVehicleSounds* sound = new (gLevelTag, 0) cGroundVehicleSounds(mBase->getGroundVehicleSoundBase());
        mpSound = sound;
        if (sound) {
            sound->mpPosition = &mPosition;
        }
    }
    cSurfaceVehicle::onLevelLoaded();
}

void cGroundVehicle::revive(int arg) {
    cSurfaceVehicle::revive(arg);
    if (getGroundController()) {
        getGroundController()->reset();
    }
}

int cGroundVehicle::getTargetClassMask() {
    return 1;
}

void cGroundVehicle::setLightColour(u8* colourData, f32 a, f32 b) {
    unitSetLightColour(this, colourData, a, b);
}

// ---- reflection statics and property tables ----
REFLECT_STATICS(cGroundVehicleBase, cSurfaceVehicleBase, cGroundVehicleBase::create,
                cTypeLink("cSurfaceVehicleBase") | cTypeLink("cGroundVehiclePhysicsBase") | cTypeLink("cGroundVehicleSoundBase")
                    | cTypeLink("cNodeHierarchy") | cTypeLink("cSimpleTequilaTaggedEffectBase")
                    | cTypeLink("cImpactTableTaggedEffectBase") | cTypeLink("cSeatBase") | cTypeLink("cSprite")
                    | cTypeLink("sWeaponBase"))

REFLECT_REGISTRAR(cGroundVehicleBaseRegistrar, sGroundVehicleBaseProperties)

inline cGroundVehicleBaseRegistrar::cGroundVehicleBaseRegistrar() {
    static cPropertyGroup sNormal(cFxString("NormalControls"), cFxStringBuf("Normal Scroll Region Controls"),
                                  &cGroundVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cGroundVehicleBase, "sFloat", mRevConCameraAngleUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cGroundVehicleBase, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sNormalEnd;

    static cPropertyGroup sAdvanced(cFxString("AdvancedControls"), cFxStringBuf("Advanced Scroll Region Controls"),
                                    &cGroundVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cGroundVehicleBase, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cGroundVehicleBase, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedEnd;

    REFLECT_PROPERTY(cEnumPropertyDef, cGroundVehicleBase, "eBoolean", mDisableStrafeWhenNotLocked, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cGroundVehiclePhysicsBase", mPhysicsBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cGroundVehiclePhysicsBase", mPhysicsBaseNewEngine, 1, 4);

    static cPropertyGroup sPathfinding(cFxString("PATHFINDING"), cFxStringBuf("Pathfinding parameters"),
                                       &cGroundVehicleBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cGroundVehicleBase, "ePathingGradient", mPathFindingMaxGradient, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGroundVehicleBase, "ePathingWaterDepth", mPathFindingMinWaterDepth, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGroundVehicleBase, "ePathingWaterDepth", mPathFindingMaxWaterDepth, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGroundVehicleBase, "eBoolean", mIgnoreNogo, 1, 4);
    static cPropertyGroupEnd sPathfindingEnd;

    static cPropertyGroup sSound(cFxString("Sound"), cFxStringBuf("Sound"), &cGroundVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicleBase, "cGroundVehicleSoundBase", mpGroundVehicleSoundBase, 1, 4);
    static cPropertyGroupEnd sSoundEnd;
}

REFLECT_STATICS(cGroundVehicle, cSurfaceVehicle, cGroundVehicle::create,
                cTypeLink("cGroundVehicleBase") | cTypeLink("cTroop") | cTypeLink("cHorse"))

REFLECT_REGISTRAR(cGroundVehicleRegistrar, sGroundVehicleProperties)

inline cGroundVehicleRegistrar::cGroundVehicleRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGroundVehicle, "cGroundVehicleBase", mBase, 1, 4);
}
