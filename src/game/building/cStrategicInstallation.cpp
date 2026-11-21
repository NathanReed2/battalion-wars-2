// cStrategicInstallation (layout in game/cStrategicInstallation.h): reflection, the installation's buildings and owner,
// the resources and machine gun nests (onUpdate), the muster points of revived units, the search for the nearest
// installation that revives a unit, the HUD notifications, and the static initialiser.
#include "game/scalar_ops.h"
#include "game/cStrategicInstallation.h"
#include "game/cObject.h"
#include "game/cUnit.h"
#include "game/cTroop.h"
#include "game/cGroundVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cWaypoint.h"
#include "game/cMapZone.h"
#include "game/cCapturePoint.h"
#include "game/cBuilding.h"
#include "game/cMorphingBuilding.h"
#include "game/cObjectiveMarker.h"
#include "game/cUnitBase.h"
#include "game/cHUD.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/cGrowPoolLists.h"
#include "game/cInstallationPoolEntry.h"
#include "game/pool_visit.h"
#include "game/net/placement_new.h"

#include "game/kuju_ps.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#pragma sym on
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"
#pragma sym off
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cMissionData.h"
#include "game/net/cActionStack.h"
#pragma sym on
#include "game/net/cUnitRevivedMessage.h"
#pragma sym off
#include "game/net/settings_calls.h"
#include "game/cUnitCarrier.h"
#include "game/cMovingUnit.h"
#include "game/cAnimatedModel.h"
#include "game/sReviveSpot.h"
#include "game/net/cNetObject.h"
#include "game/net/cPlayerJumpOrder.h"
#include <stdio.h>
#include "game/msl_math_calls.h"
extern u32 gNumLocalViews;                        // the number of local views (cSceneRenderer.h)

extern "C" {
f32 gameGetTimeSeconds();
cActionStack* unitGetActions(cUnit* unit);                         // the unit's action stack (as cAirVehicle)
u32 unitGetArmyMask(cUnit* unit);

void hudCapturePanelOnPointEvent(cHUD* hud, int event, cStrategicInstallation* installation);   // the HUD's capture panel
}

extern cInstallationPoolList gInstallationPoolList;               // the installations

s32 gUnitRevivedMessageTypeId;                               // the type id of cUnitRevivedMessage (event_ids.h)
s8 gUnitRevivedMessageTypeIdGuard;                                // its guard

#pragma sym on
#include "game/cStrategicInstallationImpl.h"
#include "game/cArmyAllegiance.h"

REFLECT_REGISTER_PROPERTY(cStrategicInstallation)
REFLECT_SAVE(cStrategicInstallation)
REFLECT_CREATE(cStrategicInstallation)
REFLECT_ISKINDOF(cStrategicInstallation, cObject)

REFLECT_RESOLVE(cStrategicInstallation, cObject)

REFLECT_GET_CLASS(cStrategicInstallation)

REFLECT_PROPERTIES(cStrategicInstallation, cObject)

cStrategicInstallation::cStrategicInstallation()
    : mInstallationChain(0), mSpawnZone(0), mObjectiveMarker(0), mCapturePoint(0), mResourcesObject(0),
      mResourcesLeft(0.0f), mResourceTotal(0.0f), mDefensiveRadius(100.0f), mOwner(-1), mType(BARRACKS),
      mResourcesUsedUp(0), mMGNestRespawnTime(30.0f), mRespawnGunsOnTime(1), mTimeBetweenRespawns(0.5f),
      mReadyTime(0.0f), mMultiFacilityReviveTimeMultiplier(1.0f) {
    { int i = 0; if (i < 9) { do {
        mBuildings[i] = 0;
        i++;
    } while (i < 9); } }
    for (int i = 0; i < 7; i++) {
        mEffects[i] = 0;
    }
    mMusterRoundRobin = 3;
    for (int i = 0; i < 9; i++) {
        mRespawnTime[i] = 0.0f;
    }
    for (int i = 0; i < 4; i++) {
        mMusterPoint[i] = 0;
        mMusterRadius[i] = 10.0f;
    }
    for (int i = 0; i < 8; i++) {
        mMusterUnits[i].mUnit = 0;
        mMusterUnits[i].mpAction = 0;
        mMusterUnits[i].mMusterIndex = 0;
    }
}

int cStrategicInstallation::getPool() {
    return 0;
}

void cStrategicInstallation::endCreate() {
}

void cStrategicInstallation::onLevelLoaded() {
    cInstallationPoolList* list = &gInstallationPoolList;
    new (list->alloc(8)) cInstallationPoolEntry(this);
    if (mCapturePoint) {
        mCapturePoint->mpUnitHolder = reinterpret_cast<cUnitHolder*>(this);
        installationSetArmy(this, mCapturePoint->mOwnerArmy, 0);
    }
    installationLinkMainBuildings(this);
    setHandle(1);
    mResourcesLeft = mResourceTotal;
    if (gGame.mIsNetworkGame) {
        mTypeSlot = gGame.mpSession->mpMessages->addTypeSlot(reinterpret_cast<cNetTypeSlot*>(this));
    }
    for (u32 i = 0; i < 4; i++) {
        mCurrentMusterPoint[i] = mMusterPoint[i];
        if (mMusterPoint[i]) {
            mCurrentMusterPoint[i] = mMusterPoint[i];
            for (u32 step = 0; waypointChooseNext(mCurrentMusterPoint[i], 0) && step < 20; step++) {
                mCurrentMusterPoint[i] = waypointChooseNext(mCurrentMusterPoint[i], 0);
            }
        }
    }
}

// the main buildings of the installation and its chain point back to their installation
extern "C" void installationLinkMainBuildings(cStrategicInstallation* installation) {
    if (installation->mMainBuilding) {
        installation->mMainBuilding->mpUnitHolder = reinterpret_cast<cUnitHolder*>(installation);
    }
    if (installation->mInstallationChain) {
        installationLinkMainBuildings(installation->mInstallationChain);
    }
}

// the resources follow the resources object's health; dead machine gun nests respawn after mMGNestRespawnTime
int cStrategicInstallation::onUpdate() {
    if (mResourceTotal > 0.0f) {
        if (mResourcesObject) {
            int health = mResourcesObject->getHealthPercent();
            int percent = (int)(100.0f * (mResourcesLeft / mResourceTotal));
            if (percent > health) {
                mResourcesLeft = 0.01f * (mResourceTotal * (f32)health);
            }
            if (percent < health) {
                mResourcesObject->setHealthPercent(percent);
            }
        }
        if (mResourcesLeft == 0.0f && !mResourcesUsedUp) {
            installationNotifyHuds(this, 2);
            mResourcesUsedUp = 1;
        }
    }
    if (mRespawnGunsOnTime) {
        f32 now = gameGetTimeSeconds();
        for (int i = 1; i <= 8; i++) {
            if (mBuildings[i] && !objectIsLive(mBuildings[i])) {
                if (mRespawnTime[i]) {           // a respawn time is set
                    if (now > mRespawnTime[i]) {
                        cUnitRevivedMessage message;
                        message.dispatch(&static_cast<cMsgQueue&>(*mBuildings[i]));
                        mRespawnTime[i] = 0.0f;
                    }
                } else {
                    mRespawnTime[i] = now + mMGNestRespawnTime;
                }
            }
        }
    }
    return 1;
}

extern "C" void installationSetOwner(cStrategicInstallation* installation, int army, int notify) {
    installationSetArmy(installation, army, notify);
    if (installation->mCapturePoint) {
        capturePointSetFlagHeight(installation->mCapturePoint, army, 100, 1);
        unitSetArmy(installation->mCapturePoint, army);
    }
}

// the score bonus for taking it, the network message, the buildings' army (dead ones respawn first), the
// marker's effect of the army, then the chain and the HUDs (event 1)
// the capture point's score effect for taking the installation from a hostile owner
static inline void captureScore(cStrategicInstallation* installation, int owner, int army) {
    if (owner > -1 && owner < 7 && !(installation->mCapturePoint->mUnitInstanceFlags & 8) && armyIsHostile(owner, army)) {
        int bonus = gMissionData->bonus(owner, army);
        if (bonus) {
            unitStartDeathScoreEffect(installation->mCapturePoint, bonus);
        }
    }
}

extern "C" void installationSetArmy(cStrategicInstallation* installation, int army, int notify) {
    if (installation->mCapturePoint) {
        captureScore(installation, installation->mOwner, army);
    }
    if (notify && gGame.mIsNetworkGame) {
        gGame.mpSession->mpMessages->sendInstallationArmy(reinterpret_cast<cNetObject*>(installation), army);
    }
    if (installation->mOwner != army) {
        installation->mOwner = army;
        for (int i = 0; i < 9; i++) {
            if (installation->mBuildings[i]) {
                if (!objectIsLive(installation->mBuildings[i])) {
                    cUnitRevivedMessage message;
                    message.dispatch(&static_cast<cMsgQueue&>(*installation->mBuildings[i]));
                }
                installation->mBuildings[i]->setArmy(army, 1);
            }
        }
    }
    if (installation->mResourcesObject) {
        unitSetArmy(installation->mResourcesObject, army);
    }
    cTequilaEffect* effect = installation->mEffects[army];
    if (effect && installation->mObjectiveMarker) {
        installation->mObjectiveMarker->mpEffectOverride = effect;
    }
    if (installation->mInstallationChain) {
        installationSetArmy(installation->mInstallationChain, army, 0);
    }
    installationNotifyHuds(installation, 1);
}

extern "C" void installationAddMusterUnit(cStrategicInstallation* installation, cUnit* unit, int muster) {
    cStrategicInstallation::sMusterUnit* record = installation->mMusterUnits;
    for (int i = 0; i < 8; i++) {
        if (!record->mUnit) {
            record->mUnit = unit;
            record->mMusterIndex = muster;
            record->mpAction = actionStackFindBottomAction(unitGetActions(unit));
            return;
        }
        record++;
    }
}

// the unit is recorded, alive, and still on the action it had when it was mustered
extern "C" bool installationHasMusterUnit(cStrategicInstallation* installation, cUnit* unit) {
    cStrategicInstallation::sMusterUnit* record = installation->mMusterUnits;
    for (u32 i = 0; i < 8; i++) {
        if (record->mUnit == unit && objectIsLive(unit)
            && record->mpAction == actionStackFindBottomAction(unitGetActions(unit))) {
            return true;
        }
        record++;
    }
    return false;
}

// the recorded units still mustering at a point; the records of the others are cleared
extern "C" int installationCountMusterUnits(cStrategicInstallation* installation, int muster) {
    cStrategicInstallation::sMusterUnit* record = installation->mMusterUnits;
    u32 i;
    int count = 0;
    for (i = 0; i < 8; i++) {
        if (record->mUnit) {
            if (objectIsLive(record->mUnit)
                && record->mpAction == actionStackFindBottomAction(unitGetActions(record->mUnit))) {
                if (record->mMusterIndex == muster) {
                    count++;
                }
            } else {
                record->mUnit = 0;
                record->mpAction = 0;
                record->mMusterIndex = 0;
            }
        }
        record++;
    }
    return count;
}

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

// counts the units in the sphere that are not recorded musterers
extern "C" bool installationMusterQueryCallback(sVector4* sphere, void* user) {
    cStrategicInstallation* installation = static_cast<cStrategicInstallation*>(user);
    if (installation) {
        cPhysicsObject* object = shapeOfSphere(sphere)->mpOwner;
        if (object->isKindOf(&cUnit::sClass) && !installationHasMusterUnit(installation, reinterpret_cast<cUnit*>(object))) {
            installation->mMusterCount++;
        }
    }
    return true;
}

// the next muster point (round robin) with the fewest units of the army around it; -1 for none
static inline void musterQuery(cWorld* world, sVector4* sphere, cUnit* unit, cStrategicInstallation* installation) {
    worldQuerySphere(world, sphere, unitGetArmyMask(unit), installationMusterQueryCallback, installation, 3);
}

extern "C" int installationPickMusterPoint(cStrategicInstallation* installation, cUnit* unit) {
    u32 counts[4];
    if (unit->mOrderPointKind == 0) {
        for (u32 i = 0; i < 4; i++) {
            counts[i] = 0;
            if (installation->mMusterPoint[i]) {
                sVector4 sphere;
                psCopyVec4Pairs(sphere, &installation->mCurrentMusterPoint[i]->mPosition);
                sphere.w = installation->mMusterRadius[i];
                installation->mMusterCount = 0;
                musterQuery(gWorld, &sphere, unit, installation);
                counts[i] = installation->mMusterCount + installationCountMusterUnits(installation, i);
            }
        }
        u32 least = counts[0];
        if (installation->mMusterPoint[1] && counts[1] < least) {
            least = counts[1];
        }
        if (installation->mMusterPoint[2] && counts[2] < least) {
            least = counts[2];
        }
        if (installation->mMusterPoint[3] && counts[3] < least) {
            least = counts[3];
        }
        for (int tries = 0; tries < 4; tries++) {
            int next = (installation->mMusterRoundRobin + 1) & 3;
            installation->mMusterRoundRobin = next;
            if (installation->mMusterPoint[next] && least == counts[next]) {
                return next;
            }
        }
    }
    return -1;
}

extern "C" cStrategicInstallation* installationFindNearest(cUnit* unit, sVector4* position) {
    cNearestInstallationVisitor visitor(unit, position);
    visitAll(gInstallationPoolList, &visitor);
    return visitor.mpNearest;
}

cNearestInstallationVisitor::cNearestInstallationVisitor(cUnit* unit, sVector4* position)
    : mpNearest(0), mNearestDistanceSq(1e12f), mpUnit(unit) {
    mPosition.x = position->x;
    mPosition.y = position->y;
    mPosition.z = position->z;
    mPosition.w = position->w;
}

// the spawn zone's position (the last row of its matrix)
static inline const sVector4& zonePosition(cMapZone* zone) {
    return *reinterpret_cast<const sVector4*>(zone->mMatrix.m[3]);
}
// an installation of the unit's army that revives it, nearer to the position than the best so far
void cNearestInstallationVisitor::visit(void* part) {
    cStrategicInstallation* installation = static_cast<cStrategicInstallation*>(part);
    if (installation->isKindOf(&cStrategicInstallation::sClass) && installation->mOwner == mpUnit->getArmy()
        && canRevive(installation) && installation->mSpawnZone) {
        sVector4 offset = psSub3(zonePosition(installation->mSpawnZone), mPosition);
        f32 distanceSq = psLengthSq3(&offset);
        if (distanceSq < mNearestDistanceSq) {
            mNearestDistanceSq = distanceSq;
            mpNearest = installation;
        }
    }
}

int cNearestInstallationVisitor::canRevive(cStrategicInstallation* installation) {
    return installationCanRevive(installation, mpUnit);
}

// ports and mobile sea bases revive boats; mobile land bases everything else; barracks troops (and
// headquarters group type 0x18 troops), factories ground vehicles, airbases air vehicles
extern "C" int installationCanRevive(cStrategicInstallation* installation, cUnit* unit) {
    int type = installation->mType;
    if (unit->isKindOf(&cWaterVehicle::sClass)) {
        if (type == PORT || type == MOBILE_SEA_BASE) {
            return true;
        }
    } else {
        if (type == MOBILE_LAND_BASE) {
            return true;
        }
        if (unit->isKindOf(&cTroop::sClass)) {
            if (type == BARRACKS) {
                return true;
            }
            if (type == HEADQUARTERS && unit->getGroupType() == 0x18) {
                return true;
            }
        }
        if (unit->isKindOf(&cGroundVehicle::sClass) && type == FACTORY) {
            return true;
        }
        if (unit->isKindOf(&cAirVehicle::sClass) && type == AIRBASE) {
            return true;
        }
    }
    return false;
}

// every local player's HUD hears of the installation and its chain
extern "C" void installationNotifyHuds(cStrategicInstallation* installation, int event) {
    for (u32 i = 0; i < gNumLocalViews; i++) {
        cHUD* hud = hudGetByPlayerIndex(i);
        if (hud) {
            hudCapturePanelOnPointEvent(hud, event, installation);
        }
    }
    if (installation->mInstallationChain) {
        installationNotifyHuds(installation->mInstallationChain, event);
    }
}

extern "C" cSprite* installationGetMainBuildingSprite(cStrategicInstallation* installation) {
    if (installation->mMainBuilding) {
        return installation->mMainBuilding->getInfo()->mUnitSprite;
    }
    return 0;
}

// the HUD element of the installation's type
extern "C" cSprite* installationGetTypeIcon(cStrategicInstallation* installation) {
    cHUD* hud = hudGetByPlayerIndex(0);
    switch (installation->mType) {
    case FACTORY:
        return hud->getWidget(0x74);
    case BARRACKS:
        return hud->getWidget(0x75);
    case AIRBASE:
        return hud->getWidget(0x76);
    case PORT:
        return hud->getWidget(0x77);
    }
    return 0;
}

int cStrategicInstallation::isRadarFlashing() {
    int result = 0;
    if ((cObject::mFlags & 0x40) || mCapturePoint->isRadarFlashing()) {
        result = 1;
    }
    return result;
}

cStrategicInstallation::~cStrategicInstallation() {
}

// --- static initialiser: the class's name, type list, descriptor and "Default" group, the properties (the
// registrar expanded in place), then the enum type eSIType ---

REFLECT_STATICS(cStrategicInstallation, cObject, cStrategicInstallation::create,
                cTypeLink("cCapturePoint") | cTypeLink("cMorphingBuilding") | cTypeLink("cBuilding"))

REFLECT_REGISTRAR(cStrategicInstallationRegistrar, sStrategicInstallationRegistrar)

// The effect member definitions
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define SI_PROPERTY(DefClass, TypeName, Member) \
    REFLECT_PROPERTY(DefClass, cStrategicInstallation, TypeName, Member, 1, 4)

// cStrategicInstallation's property definitions (the registrar's constructor)
inline cStrategicInstallationRegistrar::cStrategicInstallationRegistrar() {
    static cPropertyGroup sBuildings(cFxString("Buildings"), DESCRIPTION("Morphing Buildings"),
        &cStrategicInstallation::sClass);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMainBuilding);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest1);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest2);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest3);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest4);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest5);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest6);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest7);
    SI_PROPERTY(cObjectPropertyDef, "cMorphingBuilding", mMachineGunNest8);
    static cPropertyGroupEnd sBuildingsEnd;
    static cPropertyGroup sMisc(cFxString("Misc"), DESCRIPTION("Misc"), &cStrategicInstallation::sClass);
    SI_PROPERTY(cObjectPropertyDef, "cStrategicInstallation", mInstallationChain);
    SI_PROPERTY(cObjectPropertyDef, "cMapZone", mSpawnZone);
    SI_PROPERTY(cObjectPropertyDef, "cObjectiveMarker", mObjectiveMarker);
    SI_PROPERTY(cObjectPropertyDef, "cCapturePoint", mCapturePoint);
    SI_PROPERTY(cObjectPropertyDef, "cBuilding", mResourcesObject);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mResourceTotal);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mDefensiveRadius);
    SI_PROPERTY(cEnumPropertyDef, "eSIType", mType);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMGNestRespawnTime);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeBetweenRespawns);
    SI_PROPERTY(cEnumPropertyDef, "eBoolean", mRespawnGunsOnTime);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMultiFacilityReviveTimeMultiplier);
    static cPropertyGroupEnd sMiscEnd;
    static cPropertyGroup sMuster(cFxString("Muster"), DESCRIPTION("Muster Points"), &cStrategicInstallation::sClass);
    SI_PROPERTY(cObjectPropertyDef, "cWaypoint", mMusterPoint1);
    SI_PROPERTY(cObjectPropertyDef, "cWaypoint", mMusterPoint2);
    SI_PROPERTY(cObjectPropertyDef, "cWaypoint", mMusterPoint3);
    SI_PROPERTY(cObjectPropertyDef, "cWaypoint", mMusterPoint4);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMusterRadius1);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMusterRadius2);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMusterRadius3);
    SI_PROPERTY(cSFloatPropertyDef, "sFloat", mMusterRadius4);
    static cPropertyGroupEnd sMusterEnd;
    static cPropertyGroup sEffects(cFxString("Effects"), DESCRIPTION("Objective Marker Effects"),
        &cStrategicInstallation::sClass);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectWF);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectXY);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectTT);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectSE);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectUW);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectNeutral);
    SI_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mEffectAG);
    static cPropertyGroupEnd sEffectsEnd;
}

#define SI_TYPE(type) cEnumValue(#type, type)

static cEnumDescriptor sSIType("eSIType",
    SI_TYPE(FACTORY) | SI_TYPE(BARRACKS) | SI_TYPE(AIRBASE) | SI_TYPE(PORT) | SI_TYPE(HEADQUARTERS)
    | SI_TYPE(MOBILE_LAND_BASE) | SI_TYPE(MOBILE_SEA_BASE));
