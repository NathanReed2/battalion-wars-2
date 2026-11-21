// The unit object table (cUnitObjectTable).
#include "game/cObject.h"
#include "game/cUnitAnimationCommand.h"
#include "game/cCharacter.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimatedModel.h"
#include "game/cUnitMovementCommand.h"
#include "game/cUnitObjectTable.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleSounds.h"
#include "game/cPickup.h"
#include "game/sPickupBase.h"
#include "game/cWaterVehicle.h"
#include "game/cMovementController.h"
#include "game/cCharacterMovementController.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cAirVehicleRig.h"
#include "game/net/cHillSlideOrder.h"
#include "game/physics_calls.h"
#include "game/net/cOrderUnit.h"
#include "game/sControlOrder.h"
#include "game/cSurfaceVehicle.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cAnimatedModel.h"
#include "game/fastSqrt.h"
#include "game/cVehicle.h"
#include "game/sUnitScanQuery.h"
#include "game/cAirVehicleNetState.h"
#include "game/sQuaternion.h"
#include "game/net/cGame.h"
#include "game/net/sAirMovementControl.h"
#include "game/cReflectionManager.h"
#include "game/cObjectId.h"
#include "game/msl_math_calls.h"
#include "game/cAirVehicleRigSetup.h"
#include "game/pathSearchKeys.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cCubicCurve.h"

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
}

// the unit seen through the table of all its virtuals (cOrderUnit)
static inline cOrderUnit* slotsOf(cUnit* unit) {
    return reinterpret_cast<cOrderUnit*>(unit);
}

extern "C" int objectTableSearchFirst(sUnitObjectSearch* search) {
    search->mIndex = -1;
    return objectTableSearchNext(search);
}

extern "C" int objectTableSearchNext(sUnitObjectSearch* search) {
    for (u32 i = search->mIndex + 1; i < 50; i++) {
        if (objectTableEntryMatchesSearch(search, &search->mpTable->mEntries[i])) {
            search->mIndex = i;
            return 1;
        }
    }
    search->mIndex = -1;
    return 0;
}

extern "C" int objectTableEntryMatchesSearch(sUnitObjectSearch* search, const sUnitObjectEntry* entry) {
    if (!search->mpFilter || search->mpFilter == entry->mpObject) {
        if (entry->mFlagsA & search->mMaskA) {
            if (entry->mFlagsB & search->mMaskB) {
                return 1;
            }
        }
    }
    return 0;
}

extern f32 gGameTime;                // the game time (table entries run out when it passes their expiry)
extern f32 gFrameTime;                // the time of one frame
extern "C" {
int unitIsActive(cUnit* unit);
}

static inline cAirVehicle* airOf(cUnit* unit) {
    return reinterpret_cast<cAirVehicle*>(unit);
}

int gObjectTableBuildMark[2];                    // only the first word is written

// the entries are cleared with the same four stores wherever the table is reset
static inline void clearEntry(sUnitObjectEntry* entry) {
    entry->mpObject = 0;
    entry->mFlagsA = 0;
    entry->mFlagsB = 0;
    entry->mValue = 0.0f;
}

// clears every entry from first to last
static inline void clearEntries(sUnitObjectEntry* first, sUnitObjectEntry* last) {
    do {
        clearEntry(first);
        first++;
    } while (first < last);
}

cUnitObjectTable::cUnitObjectTable(cUnit* owner) {
    mpOwner = owner;
    mLastGatherTime = 0.0f;
    mGatherInterval = 0.5f;
    mLastUpdateTime = 0.0f;
    clearEntries(&mEntries[0], reinterpret_cast<sUnitObjectEntry*>(&mbOverflow));
    mbOverflow = 0;
    objectTableReset(this);
    gObjectTableBuildMark[0] = 0;
}

extern "C" void objectTableUpdate(cUnitObjectTable* table) {
    if (gGameTime > table->mLastGatherTime + table->mGatherInterval) {
        objectTableGatherNearbyUnits(table);
    }
    objectTableExpireEntries(table);
}

extern "C" int unitActionHasFlags(cOrderUnit* unit, int flag);

static inline int pickupKind(cUnit* unit) {
    return reinterpret_cast<cPickup*>(unit)->mpBase->mType;
}

// squared length of the xz part of a vector, passed by value
static inline f32 lengthSquaredXZ(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

// the units around the owner go into the table: list A with flag 1, list B of a character with 2, a pickup kind 2 (character) or 3 (vehicle)
// with 4, a unit whose model has shape flag 0x8000 with 0x10, one with 0x4000 within 50 units with 8; each for the time the table keeps entries
extern "C" void objectTableGatherNearbyUnits(cUnitObjectTable* table) {
    table->mLastGatherTime = gGameTime;
    u32 flags = 0x108100;
    bool isCharacter = table->mpOwner->isKindOf(&cCharacter::sClass);
    bool isVehicle = table->mpOwner->isKindOf(&cVehicle::sClass);
    if (isCharacter) {
        flags |= 0x4000;
    }
    cUnit* listA[0x20];
    cUnit* listD[0x20];
    sUnitScanQuery query;
    cUnit* listB[5];
    nearbyUnitQueryInit(&query, table->mpOwner, 0, listA, 0x20, listB, 5, 0, 0, listD, 0x20, flags);
    query.mbIgnoreCone = 1;
    table->mpOwner->scanForUnits(&query);
    f32 dt = gFrameTime;
    f32 expiry = table->mGatherInterval + dt;
    for (u32 i = 0; i < query.mCountA; i++) {
        objectTableAddFlags(table, query.mpListA[i], 1, 1, expiry);
    }
    if (isCharacter && unitActionHasFlags(slotsOf(table->mpOwner), 0x100)) {
        for (u32 i = 0; i < query.mCountB; i++) {
            objectTableAddFlags(table, query.mpListB[i], 2, 1, expiry);
        }
    }
    for (u32 i = 0; i < query.mCountD; i++) {
        cUnit* unit = query.mpListD[i];
        if (unit->isKindOf(&cPickup::sClass)) {
            if ((isCharacter && pickupKind(unit) == 2) || (isVehicle && pickupKind(unit) == 3)) {
                objectTableAddFlags(table, unit, 4, 1, expiry);
            }
        } else if (unit->getModel()->mShapeFlags & 0x8000) {
            objectTableAddFlags(table, unit, 0x10, 1, expiry);
        } else if (unit->getModel()->mShapeFlags & 0x4000) {
            sVector4 offset = psSub3Pairs(table->mpOwner->mPosition, unit->mPosition);
            if (lengthSquaredXZ(offset) < 2500.0f) {
                objectTableAddFlags(table, unit, 8, 1, expiry);
            }
        }
    }
}

extern "C" int objectTableAddFlagsRig(cUnitObjectTable* table, cReflect* object, u32 flagsA, u32 flagsB, f32 value) {
    return objectTableAddFlags(table, object, flagsA, flagsB, value);
}

extern "C" int objectTableAddForTenSeconds(cUnitObjectTable* table, cReflect* object, u32 flagsB) {
    return objectTableAddFlagsRig(table, object, 1, flagsB, 10.0f);
}

// adds the flags to the entry with the id, or takes a free entry for it; 0 when the table is full
extern "C" int objectTableAddFlags(cUnitObjectTable* table, cReflect* object, u32 flagsA, u32 flagsB, f32 value) {
    cUnitObjectTable* cursor = table;
    int free = -1;
    for (int i = 0; i < 50; cursor = reinterpret_cast<cUnitObjectTable*>(reinterpret_cast<u8*>(cursor) + sizeof(sUnitObjectEntry)), i++) {
        sUnitObjectEntry* entry = cursor->mEntries;
        if (!entry->mpObject) {
            if (free == -1) {
                free = i;
            }
        } else if (entry->mpObject == object) {
            sUnitObjectEntry& found = table->mEntries[i];
            found.mFlagsB |= flagsB;
            found.mFlagsA |= flagsA;
            found.mValue = value;
            return 1;
        }
    }
    if (free > -1) {
        sUnitObjectEntry fresh;
        fresh.mpObject = object;
        fresh.mFlagsA = flagsA;
        fresh.mFlagsB = flagsB;
        fresh.mValue = value;
        table->mEntries[free] = fresh;
        return 1;
    }
    return 0;
}

// the entry's time has run out
static inline bool hasRunOut(const sUnitObjectEntry* entry) {
    return entry->mValue <= 0.0f;
}

// one loop over the 50 entries
extern "C" void objectTableExpireEntries(cUnitObjectTable* table) {
    f32 now = gGameTime;
    f32 elapsed = now - table->mLastUpdateTime;
    table->mLastUpdateTime = now;
    for (int i = 0; i < 50; i++) {
        table->mEntries[i].mValue -= elapsed;
        if (hasRunOut(&table->mEntries[i])) {
            clearEntry(&table->mEntries[i]);
        }
    }
}

extern "C" void objectTableClear(cUnitObjectTable* table) {
    cUnitObjectTable* cursor = table;
    for (int block = 0; block < 5; block++) {
        sUnitObjectEntry* entries = cursor->mEntries;
        for (int i = 0; i < 10; i++) {
            entries[i].mpObject = 0;
            entries[i].mFlagsA = 0;
            entries[i].mFlagsB = 0;
            entries[i].mValue = 0.0f;
        }
        cursor = reinterpret_cast<cUnitObjectTable*>(reinterpret_cast<u8*>(cursor) + 10 * sizeof(sUnitObjectEntry));
    }
}

extern "C" void objectTableReset(cUnitObjectTable* table) {
    cUnitObjectTable* cursor = table;
    for (int block = 0; block < 5; block++) {
        sUnitObjectEntry* entries = cursor->mEntries;
        for (int i = 0; i < 10; i++) {
            clearEntry(&entries[i]);
        }
        cursor = reinterpret_cast<cUnitObjectTable*>(reinterpret_cast<u8*>(cursor) + 10 * sizeof(sUnitObjectEntry));
    }
    f32 now = gGameTime;
    table->mLastUpdateTime = now;
    table->mLastGatherTime = now - randomFloatBelow(table->mGatherInterval);
    table->mGatherInterval = 0.5f;
}

cUnitObjectTable::~cUnitObjectTable() {
}
