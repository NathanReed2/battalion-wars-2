// The capture points: cCapturePointBase (type data: flags, raise speeds, sounds, radio mast effects) and cCapturePoint
// (the building with the flag the armies capture).
#include "game/cCapturePointBase.h"
#include "game/cScriptManager.h"
#include "game/msgQueue.h"
#include "game/cCapturePoint.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cAnimatedModel.h"
#include "game/cDamageableBase.h"
#include "game/cBuildingNetState.h"
#include "game/cPathSearchNode.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/sCollideGroups.h"
#include "game/sTileRef.h"
#include "game/zoneProjection.h"
#include "game/script_calls.h"
#include "game/msl_math_calls.h"
#include "game/kuju_ps.h"
#include "game/gNoObject.h"
#include "game/cGroundProbe.h"
#include "game/sAreaCylinder.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/unit_state_calls.h"
#include "game/cCapturePointTakenMessage.h"
#include "game/cSeatList.h"
#include "game/frame_time.h"
#include "game/sNodeTagQuery.h"
#include "game/startup_calls.h"
#include "game/net/relation_calls.h"
#include "game/net/event_ids.h"
#include "game/net/cNetTypeSlot.h"
#include "game/net/cRemoteBuildingOrder.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cCapturePointOrder.h"
#include "game/cUnoccupiedOrder.h"
#include "game/cCompoundFileLoader.h"
#include "game/cScriptable.h"
#include "game/cLuaScriptThread.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cPlayerController.h"
#include "game/cCharacter.h"
#include "game/cSoundBase.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cUnitHolder.h"
#include "game/cVehicle.h"
#include "game/fastSqrt.h"
#include "game/sVector2.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cClassDescriptor.h"
#include "game/vec_ops.h"
#include "game/cUnit.h"
#include "game/cStrategicInstallation.h"
#include "game/cUnitCarrier.h"
#include "game/fxMath.h"
#include "game/soundEngine.h"
#include "game/cHUD.h"
#include "game/cPlayerSettings.h"
#include "game/cArmyAllegiance.h"
#include "game/cCubicCurve.h"
#include "game/cModelInstance.h"

// the flag's wind swing (capturePointPlaceFlagModel): pull back to the middle, random push, damping, the largest angle
f32 kFlagSwingSpring = 0.1f;
f32 kFlagSwingNoise = 0.005f;
f32 kFlagSwingDamping = 0.99f;
f32 kFlagSwingLimit = 0.05f;

extern "C" {
struct sTreeNode;
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*), void* data);
void unitNotifyPlayer(cUnit* unit);
u32 unitGetAllegianceMask(cOrderUnit* unit);
f32 gameGetTimeSeconds();
}

// ---- cCapturePointBase ----

REFLECT_REGISTER_PROPERTY(cCapturePointBase)

REFLECT_SAVE(cCapturePointBase)

REFLECT_CREATE(cCapturePointBase)

REFLECT_ISKINDOF(cCapturePointBase, cBuildingImpBase)

REFLECT_RESOLVE(cCapturePointBase, cBuildingImpBase)

REFLECT_GET_CLASS(cCapturePointBase)

REFLECT_PROPERTIES(cCapturePointBase, cBuildingImpBase)

// ---- cCapturePoint ----

REFLECT_REGISTER_PROPERTY(cCapturePoint)

REFLECT_SAVE(cCapturePoint)

REFLECT_CREATE(cCapturePoint)

REFLECT_ISKINDOF(cCapturePoint, cBuildingImp)

REFLECT_RESOLVE(cCapturePoint, cBuildingImp)

REFLECT_GET_CLASS(cCapturePoint)

REFLECT_PROPERTIES(cCapturePoint, cBuildingImp)

int cCapturePointBase::getPool() {
    return 0;
}

void cCapturePointBase::endCreate() {
}

cCapturePointBase::cCapturePointBase() {
    mFlagGood = 0;
    mFlagBad = 0;
    mFlagTundran = 0;
    mFlagSolar = 0;
    mFlagUnderWorld = 0;
    mFlagAnglo = 0;
    mRaiseLowerSpeed = 1.0f;
    mNaturalFallSpeed = 0.0f;
    mRaiseAnimType = 0;
    mCapturePointType = 0;
    mWindBlowFlag = 1;
    mCaptureOnceOnly = 0;
    NeutralFlagCapturedByEnemy = 0;
    NeutralFlagCapturedByAllied = 0;
    NeutralFlagOwnedByEnemy = 0;
    NeutralFlagOwnedByAllied = 0;
    CapturedFlagOccupiedByEnemy = 0;
    CapturedFlagOccupiedByAllied = 0;
    CapturedFlagTakenByEnemy = 0;
    CapturedFlagTakenByAllied = 0;
    NeutralFlagBeingCapturedByAlliedUnderAttack = 0;
    mPulleyLoopSound = 0;
    RadioMastEffect_WesternFrontier = 0;
    RadioTopEffect_WesternFrontier = 0;
    RadioMastEffect_Xylvanian = 0;
    RadioTopEffect_Xylvanian = 0;
    RadioMastEffect_TundranTerritories = 0;
    RadioTopEffect_TundranTerritories = 0;
    RadioMastEffect_SolarEmpire = 0;
    RadioTopEffect_SolarEmpire = 0;
    RadioMastEffect_UnderWorld = 0;
    RadioTopEffect_UnderWorld = 0;
    RadioMastEffect_Neutral = 0;
    RadioTopEffect_Neutral = 0;
    RadioMastEffect_AngloIsles = 0;
    RadioTopEffect_AngloIsles = 0;
}

void cCapturePointBase::onLevelLoaded() {
    mShapeFlags |= COL_SOLID | COL_ACTIVEBUILDING;
    if (mCapturePointType == 1) {
        mUnitFlags |= 0x1000;
    }
}

cCapturePoint::cCapturePoint()
    : mBase(0),
      mCurrentFlag(0),
      mpFlagModel(0),
      mFlagHeight(0.0f),
      mFlagHeightMax(0.0f),
      mFlagSwingAngle(0.0f),
      mFlagSwingSpeed(0.0f),
      mActive(false),
      mbFlagWasLowered(0),
      mbHasBeenCaptured(0),
      mFlagState(2),
      mPulleyVoice(0),
      mSavedShapeFlags(0),
      mHolderArmy(7),
      mNextOwnedSoundTime(0.0f),
      mpCurrentEffect(0) {
    for (int i = 0; i < 10; i++) {
        mSeatReservedUntil[i] = 0.0f;
        mpSeatReservedFor[i] = 0;
    }
    for (int i = 0; i < 3; i++) {
        mVoices[i] = 0;
    }
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cBuildingNetState(this);
    }
    for (int i = 0; i < 24; i++) {
        mEntries[i].mbClaimed = 0;
        mEntries[i].mbActive = 0;
        mEntries[i].mExpireTime = 0.0f;
        mEntries[i].mpUnit = 0;
    }
}

cCapturePoint::~cCapturePoint() {
    if (mpFlagModel) {
        delete mpFlagModel;
    }
}

int cCapturePoint::getPool() {
    return 0;
}

void cCapturePoint::endCreate() {
}

// the middle of a tile, through a copy of the tile
static inline void tileMiddleOf(sVector4* out, const sTileRef& tile, int adjust) {
    sTileRef key;
    key.mpTile = tile.mpTile;
    key.mSubTile = tile.mSubTile;
    tileGridGetTileMiddle(gTileGrid, out, &key, adjust);
}

void cCapturePoint::onLevelLoaded() {
    if (mBase->mCapturePointType != 2) {
        sTileRef tile;
        tile = pathGridGetTileAtPosition(gTileGrid, &mPosition);
        sVector4 middle;
        tileMiddleOf(&middle, tile, 1);
        psCopyVec4(&mPosition, &middle);
    }
    cBuildingImp::onLevelLoaded();
    capturePointFindFlagPosition(this);
    if (mCurrentFlag) {
        for (u32 army = 0; army < 7; army++) {
            if (mCurrentFlag == mBase->flagOf(army)) {
                unitSetArmy(this, army);
                break;
            }
        }
        mFlagHeight = mFlagHeightMax;
        capturePointSetFlagModel(this, mCurrentFlag);
        mActive = true;
        mHolderArmy = capturePointGetHolderArmy(this);
        capturePointStartTopEffect(this, capturePointGetHolderArmy(this));
    }
    mUnitFlags |= 0x1000;
    // 24 places on three rings of 8 around the flag, 5 apart from radius 10; the middle ring is turned by half a step
    for (int i = 0; i < 24; i++) {
        int ring = i / 8;
        f32 radius = 5.0f * ring + 10.0f;
        f32 angle = 3.1415927f * i / 4.0f;
        if (ring & 1) {
            angle += 0.3926991f;
        }
        mEntries[i].mX = radius * (f32)sin(angle) + mPosition.x;
        mEntries[i].mZ = radius * (f32)cos(angle) + mPosition.z;
    }
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
    }
}

// What onLevelStart's cylinder query counts: the objects other than the point that stand on an entry (the sphere is the entry's
// place, radius 3, at the ground's height)
struct sCapturePointEntryQuery {
  cCapturePoint* mpPoint;
  int mCount;
  sVector4 mSphere;
  u8 mbBlocked;
};

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

static bool countEntryBlocker(sVector4* sphere, void* user);

void cCapturePoint::onLevelStart() {
    onLevelStart__5cUnitFv(this);
    for (int i = 0; i < 24; i++) {
        mEntries[i].mbActive = 1;
        sVector4 centre;
        centre.x = mEntries[i].mX;
        centre.y = mPosition.y;
        centre.z = mEntries[i].mZ;
        sCapturePointEntryQuery query;
        query.mpPoint = this;
        psCopyVec4(&query.mSphere, &centre);
        query.mCount = 0;
        query.mbBlocked = 0;
        query.mSphere.w = 3.0f;
        cGroundProbe probe;
        psCopyVec4(&probe.mStart, &query.mSphere);
        query.mSphere.y = probe.trace(this);
        sAreaCylinder cylinder;
        cylinder.mCentre.x = centre.x;
        cylinder.mCentre.y = centre.y;
        cylinder.mCentre.z = centre.z;
        cylinder.mBottom = 0.0f;
        cylinder.mHeight = 65536.0f;
        cylinder.mRadius = 3.0f;
        cylinder.mRadiusSquared = cylinder.mRadius * cylinder.mRadius;
        worldQueryCylinder(gWorld, &cylinder, 0x81400000, countEntryBlocker, &query, 3);
        if (query.mCount) {
            mEntries[i].mbActive = 0;
        }
    }
}

// counts an object other than the point: a small one (radius under 10) always, a larger one when the entry's
// sphere touches its model
static bool countEntryBlocker(sVector4* sphere, void* user) {
    sCapturePointEntryQuery* query = static_cast<sCapturePointEntryQuery*>(user);
    cReflect* owner = shapeOfSphere(sphere)->mpOwner;
    if (owner != query->mpPoint) {
        if (sphere->w < 10.0f ||
            reinterpret_cast<sSphereTest*>(static_cast<cWorldObject*>(owner)->getHitTestInterface())->touchesSphere(&query->mSphere, sphere)) {
            query->mCount++;
        }
    }
    return true;
}

cOrder* cCapturePoint::createDefaultOrder(int) {
    if (mRemote) {
        return new cRemoteBuildingOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    } else if (getSeats()->isManned()) {
        if (mpPlayer) {
            return new cBuildingControlOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
        }
        return new cCapturePointOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    }
    return new cUnoccupiedOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));
}

// the first local player: its unit and its HUD
static inline sScriptPlayerController* localPlayer() {
    return gPlayerControllers->mpPlayers[0];
}

// the sound of a flag that reached the top: 0x1B when the point is hostile to the local player's unit, else 0x1A
static inline void playFlagRaisedSound(cCapturePoint* point) {
    if (localPlayer()->mpUnit) {
        if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(point), reinterpret_cast<cNetObject*>(localPlayer()->mpUnit))) {
            hudPlaySoundAtCamera(localPlayer()->mpHUD, 0x1B, 0, 0);
        } else {
            hudPlaySoundAtCamera(localPlayer()->mpHUD, 0x1A, 0, 0);
        }
    }
}

// the capture order's update (cCapturePointOrder): the flag of the occupants' army goes up, another one comes down
extern "C" void capturePointUpdate(cCapturePoint* point, int value) {
    cNodeHierarchy* current = point->mCurrentFlag;
    if (!current) {
        cNodeHierarchy* flag = capturePointGetOccupantFlag(point);
        point->mCurrentFlag = flag;
        capturePointSetFlagModel(point, flag);
        capturePointStartMastEffect(point, capturePointGetHolderArmy(point));
        point->mFlagHeight = 0.0f;
        return;
    }
    if (capturePointGetOccupantFlag(point) == current) {
        f32 flagHeightMax = point->mFlagHeightMax;
        f32 flagHeight = point->mFlagHeight;
        if (flagHeight <= flagHeightMax) {
            capturePointRaiseFlag(point);
        }
    } else {
        capturePointLowerFlag(point);
        point->mActive = false;
    }
    capturePointUpdateOccupant(point, value);
}

// once the flag is up, the first occupant gives the point its army: the units within 40 are told, the local
// player hears whether a friend or a foe took it
extern "C" void capturePointUpdateOccupant(cCapturePoint* point, int value) {
    if (point->mActive) {
        cUnit* unit;
        for (int seat = 0; seat < 10; seat++) {
            unit = point->getSeatUnit(seat);
            if (unit) {
                unit->queueVoice(0x10);
                break;
            }
        }
        if (unit) {
            cCapturePointTakenMessage message(unit->mOwnerArmy);
            msgQueueVisitObjectsInRadius(&message, &point->mPosition, 40.0f, point, unitGetAllegianceMask(static_cast<cOrderUnit*>(static_cast<cReflect*>(unit))), false);
            if (localPlayer()->mpUnit) {
                if (point->mbFlagWasLowered) {
                    if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(localPlayer()->mpUnit))) {
                        capturePointPlayEvent(point, 6);
                    } else {
                        capturePointPlayEvent(point, 7);
                    }
                } else {
                    if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(localPlayer()->mpUnit))) {
                        capturePointPlayEvent(point, 2);
                    } else {
                        capturePointPlayEvent(point, 3);
                    }
                }
            }
            capturePointNotifyOccupants(point, value);
            if (point->mHolderArmy != unit->mOwnerArmy) {
                if (point->mpUnitHolder) {
                    installationSetArmy(reinterpret_cast<cStrategicInstallation*>(point->mpUnitHolder), unit->mOwnerArmy, 1);
                }
                point->mHolderArmy = unit->mOwnerArmy;
            }
            capturePointStopPulleySound(point);
        }
    }
}

// the flag's place is the model's node of type 0x9D (its w the pole's half height), else the point's position
extern "C" void capturePointFindFlagPosition(cCapturePoint* point) {
    cModelNode* node = 0;
    sNodeTagQuery query;
    query.mType = 0x9D;
    query.mMaximum = 1;
    query.mCount = 0;
    query.mpNodes = &node;
    query.mpParents = 0;
    modelNodeTreeWalk(point->mpModel->mpNode, modelNodeCollectByType, 0, &query);
    if (node) {
        psCopyVec4(&point->mFlagPosition, &node->mBindPosition);
        f32 w = point->mFlagPosition.w;
        f32 y = point->mFlagPosition.y - w;
        point->mFlagHeightMax = 2.0f * w;
        point->mFlagPosition.y = y - point->mPosition.y;
        point->mFlagPosition.w = 1.0f;
    } else {
        psCopyVec4(&point->mFlagPosition, &point->mPosition);
        point->mFlagHeightMax = 1.0f;
    }
}

int cCapturePoint::onUpdate() {
    unitUpdateDeathScoreEffect(this);
    updateBuilding();
    capturePointPlaceFlagModel(this);
    if (isEmpty()) {
        if (!mActive && getCapturePointBase()->mNaturalFallSpeed > 0.0f && mFlagHeight > 0.0f) {
            capturePointLowerFlagNaturally(this);
        } else {
            mFlagState = 2;
            capturePointStopPulleySound(this);
        }
    } else if (!getUnitHolder()) {
        capturePointPlayOwnedSound(this);
    }
    f32 now = gGameTime;
    for (int i = 0; i < 24; i++) {
        if (mEntries[i].mExpireTime < now && 0.0f != mEntries[i].mExpireTime) {
            mEntries[i].mbClaimed = 0;
            mEntries[i].mpUnit = 0;
            mEntries[i].mExpireTime = 0.0f;
        }
    }
    return 1;
}

// while the local player's side holds the point, sound 0x18 every 1 to 1.2 seconds, the lower the flag the
// sooner
extern "C" void capturePointPlayOwnedSound(cCapturePoint* point) {
    if (unitOwnersAreAlliedCopy(reinterpret_cast<cNetObject*>(localPlayer()->mpUnit), reinterpret_cast<cNetObject*>(point))) {
        f32 now = gameGetTimeSeconds();
        if (now > point->mNextOwnedSoundTime) {
            hudPlaySoundAtCamera(localPlayer()->mpHUD, 0x18, 0, 0);
            f32 height = 0.01f * capturePointGetFlagHeightPercent(point);
            point->mNextOwnedSoundTime = 0.2f * height + (now + (1.0f - height));
        }
    }
}

// Lua's flag setter: side -1 or 5 takes the flag down, another raises that army's flag to percent of the pole;
// at 100 % for the point's own army the flag is up (setArmy: the point takes the army too)
extern "C" void capturePointSetFlagHeight(cCapturePoint* point, int side, u8 percent, int setArmy) {
    if (side == -1 || side == 5) {
        point->mCurrentFlag = 0;
        if (point->mpFlagModel) {
            delete point->mpFlagModel;
            point->mpFlagModel = 0;
        }
    } else {
        point->mCurrentFlag = point->getCapturePointBase()->flagOf(side);
        capturePointSetFlagModel(point, point->mCurrentFlag);
        if (percent < 100) {
            capturePointStartMastEffect(point, capturePointGetHolderArmy(point));
        }
    }
    if (point->mCurrentFlag) {
        bool wasActive = point->mActive;
        f32 height = point->mFlagHeightMax * percent / 100.0f;
        if (absf(height - point->mFlagHeight) > 0.0f) {
            if (height > point->mFlagHeight) {
                point->mFlagState = 0;
            } else {
                point->mFlagState = 1;
            }
            point->mFlagHeight = height;
            if (percent >= 100 && side == point->mOwnerArmy) {
                point->mFlagHeight = point->mFlagHeightMax;
                point->mActive = true;
                point->mHolderArmy = capturePointGetHolderArmy(point);
                point->mFlagState = 2;
                capturePointStartTopEffect(point, capturePointGetHolderArmy(point));
            } else {
                point->mActive = false;
            }
        } else {
            point->mFlagState = 2;
        }
        if (!wasActive && point->mActive == true) {
            point->mbHasBeenCaptured = 1;
            if (setArmy) {
                unitSetArmy(point, side);
            }
            playFlagRaisedSound(point);
        }
    }
}

// the army whose flag is the current one (its index in the type's flag list), -1 for none
extern "C" int capturePointGetHolderArmy(cCapturePoint* point) {
    for (u32 army = 0; army < 7; army++) {
        if (point->mCurrentFlag == point->getCapturePointBase()->flagOf(army)) {
            return army;
        }
    }
    return -1;
}

// the flag of the occupants' army (armyFromMask of the unit kinds in the point), 0 for none
extern "C" cNodeHierarchy* capturePointGetOccupantFlag(cCapturePoint* point) {
    int army = armyFromMask(unitGetKindMask(point) & 0x21C23);
    if (army > -1 && army < 7) {
        return point->getCapturePointBase()->flagOf(army);
    }
    return 0;
}

// the flag goes up by the raise speed; at the top the point is taken
extern "C" void capturePointRaiseFlag(cCapturePoint* point) {
    capturePointStartPulleySound(point);
    f32 frame = gFrameTime;
    f32 speed = capturePointGetRaiseSpeed(point);
    point->mFlagHeight = speed * frame + point->mFlagHeight;
    point->mFlagState = 0;
    if (point->mFlagHeight >= point->mFlagHeightMax) {
        point->mFlagHeight = point->mFlagHeightMax;
        point->mActive = true;
        point->mbHasBeenCaptured = 1;
        capturePointStartTopEffect(point, capturePointGetHolderArmy(point));
        playFlagRaisedSound(point);
    }
}

// the flag comes down by the raise speed; at the bottom it is gone
extern "C" void capturePointLowerFlag(cCapturePoint* point) {
    capturePointStartPulleySound(point);
    f32 frame = gFrameTime;
    f32 speed = capturePointGetRaiseSpeed(point);
    point->mFlagHeight = point->mFlagHeight - speed * frame;
    point->mFlagState = 1;
    if (point->mFlagHeight <= 0.0f) {
        point->mFlagHeight = 0.0f;
        point->mCurrentFlag = 0;
        capturePointStopPulleySound(point);
    }
    if (point->mpCurrentEffect) {
        if (point->mFlagHeight <= 0.0f ||
            (point->mFlagHeight < point->mFlagHeightMax && point->getCapturePointBase()->mCapturePointType == 0)) {
            point->mEmitter.clear();
            point->mpCurrentEffect = 0;
        }
    }
    point->mActive = false;
}

// with nobody in it the flag sinks at the type's natural fall speed
extern "C" void capturePointLowerFlagNaturally(cCapturePoint* point) {
    capturePointStartPulleySound(point);
    f32 speed = point->getCapturePointBase()->mNaturalFallSpeed;
    f32 frame = gFrameTime;
    point->mFlagHeight = point->mFlagHeight - speed * frame;
    point->mFlagState = 1;
    if (point->mFlagHeight <= 0.0f) {
        point->mFlagHeight = 0.0f;
        point->mCurrentFlag = 0;
        capturePointStopPulleySound(point);
        if (point->mpCurrentEffect) {
            point->mEmitter.clear();
            point->mpCurrentEffect = 0;
        }
    }
    point->mActive = false;
}

// the raise speed of the type times the number of passengers
extern "C" f32 capturePointGetRaiseSpeed(cCapturePoint* point) {
    f32 speed = point->getCapturePointBase()->mRaiseLowerSpeed;
    return speed * point->getSeats()->getPassengerCount();
}

// -x through a reference
static inline f32 negOf(const f32& x)
{
    return -x;
}

// v turned about y by angle (x, z only)
static inline void turnXZ(sVector4& v, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    f32 x = v.x;
    f32 z = v.z;
    v.z = cosine * z - sine * x;
    v.x = sine * z + cosine * x;
}

// the flag model at the flag's place, raised by the flag height; a type with wind blow swings it round y
extern "C" void capturePointPlaceFlagModel(cCapturePoint* point) {
    f32 lo;
    if (point->mpFlagModel) {
        sMatrix placement;
        if (point->getCapturePointBase()->mWindBlowFlag) {
            f32 pull = -point->mFlagSwingAngle * kFlagSwingSpring;
            f32 swing = point->mFlagSwingSpeed + (randomFloatBelow(kFlagSwingNoise) - 0.5f * kFlagSwingNoise);
            swing += pull;
            lo = negOf(kFlagSwingLimit);
            f32 hi = kFlagSwingLimit;
            f32 angle = point->mFlagSwingAngle + swing;
            {  // the upper bound as a select on hi - angle
                f32 d = hi - angle;
                angle = d >= 0.0f ? angle : hi;
            }
            point->mFlagSwingSpeed = swing * kFlagSwingDamping;
            {   // the lower bound likewise, a select on angle - lo
                f32 d = angle - lo;
                angle = d >= 0.0f ? angle : lo;
            }
            point->mFlagSwingAngle = angle;
            sVector4 forward;
            forward.x = point->mRight.x;
            forward.y = point->mRight.y;
            forward.z = point->mRight.z;
            forward.w = point->mRight.w;
            turnXZ(forward, point->mFlagSwingAngle);
            matrixBuildRightUpForward(placement.mRow, &forward);
        } else {
            psCopyMtx44(&placement, &point->mRight);
        }
        sVector4* position = &placement.mRow[3];
        psCopyVec4(position, &point->mFlagPosition);
        placement.mRow[3].y = placement.mRow[3].y + (point->mFlagHeight + point->mPosition.y);
        if (point->mpCurrentEffect) {
            point->mEmitter.setActiveInRange(point, position, 1.0f);
            point->mEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(&placement));
        }
        modelPlaceAtMatrix(point->mpFlagModel, &placement);
    }
}

// the flag height as a fraction of the pole, 0 to 1
extern "C" f32 capturePointGetFlagHeightFraction(cCapturePoint* point) {
    f32 max = point->mFlagHeightMax;
    f32 height = point->mFlagHeight;
    f32 fraction = height / max;
    return clampByOd(fraction, 0.0f, 1.0f);
}

// the flag height in percent while it is the occupants' flag, else 0
extern "C" u8 capturePointGetFlagHeightPercent(cCapturePoint* point) {
    cNodeHierarchy* current = point->mCurrentFlag;
    if (capturePointGetOccupantFlag(point) == current) {
        f32 max = point->mFlagHeightMax;
        f32 height = point->mFlagHeight;
        return 100.0f * (height / max);
    }
    return 0;
}

// the army of the first seat's unit, -1 when the point is empty
extern "C" u32 capturePointGetOccupantArmy(cCapturePoint* point) {
    for (int seat = 0; seat < 10; seat++) {
        cUnit* unit = point->getSeatUnit(seat);
        if (unit) {
            return unit->mOwnerArmy;
        }
    }
    return -1;
}

// a new flag model when the flag changes (the model is made from the flag's node hierarchy)
extern "C" void capturePointSetFlagModel(cCapturePoint* point, cNodeHierarchy* flag) {
    if (point->mpFlagModel && point->mpFlagModel->mpResource != flag) {
        delete point->mpFlagModel;
        point->mpFlagModel = 0;
    }
    if (!point->mpFlagModel && flag) {
        point->mpFlagModel = new cModelInstance(flag, point, 1);
    }
}

// a radio mast (type other than 0) starts its army's mast effect
extern "C" void capturePointStartMastEffect(cCapturePoint* point, int army) {
    if (point->mpCurrentEffect) {
        point->mEmitter.clear();
        point->mpCurrentEffect = 0;
    }
    if (army >= 0 && army < 7 && point->getCapturePointBase()->mCapturePointType != 0) {
        cTequilaEffect* effect = point->getCapturePointBase()->mastEffectOf(army);
        if (effect) {
            point->mEmitter.init(reinterpret_cast<const cEffectDef*>(effect), 0, 0, 0);
            point->mpCurrentEffect = effect;
        }
    }
}

// the top effect of the army that holds the point (a radio mast's light)
extern "C" void capturePointStartTopEffect(cCapturePoint* point, int army) {
    if (army >= 0 && army < 7) {
        cTequilaEffect* effect = point->getCapturePointBase()->topEffectOf(army);
        if (effect != point->mpCurrentEffect) {
            if (point->mpCurrentEffect) {
                point->mEmitter.clear();
            }
            if (effect) {
                point->mEmitter.init(reinterpret_cast<const cEffectDef*>(effect), 0, 0, 0);
            }
            point->mpCurrentEffect = effect;
        }
    }
}

void cCapturePoint::draw() {
    cBuildingImp::draw();
    if (State && mpFlagModel && !(mFlags & 0x100000)) {
        mpFlagModel->placeJoints();
        modelDrawJoints(static_cast<cAnimatedModel*>(mpFlagModel), 0, 0);
    }
}

void cCapturePoint::onKilled(cUnit* unit, int a, int b) {
    cBuildingImp::onKilled(unit, a, b);
    if (mpScript) {
        mpScript->update(reinterpret_cast<const sScriptTick*>(this));
    }
}

// the facing row of the placement (of the body getBody returns)
static inline sTransform* getPose(cCapturePoint* point) {
    return (sTransform*)point->getBody();
}

inline cStopAndGuardOrderMessage::cStopAndGuardOrderMessage() : mPos(gOrigin), mScale(0.0f) {}

inline cFollowObjectOrderMessage::cFollowObjectOrderMessage(cOrderUnit* target) : mTime(-1.0f) {
    mpTarget = target;
}

// each occupant is told to turn away from the point's facing (cExitCarrierMessage); a local player's unit other than
// the one that took the point also gets an order towards it (cStopAndGuardOrderMessage for a character with a flag set, else
// cFollowObjectOrderMessage with the unit's slot 172 time); with report set the point tells the holder (unitTransferPlayer)
extern "C" void capturePointNotifyOccupants(cCapturePoint* point, int report) {
    cUnit* holder = point->mpPlayerPassenger;
    cOrderUnit* playerUnit;
    cUnit* unit;
    int seat;
    sVector4 direction;
    psCopyVec4(&direction, &getPose(point)->mMatrix.mRow[2]);
    direction.y = 0.0f;
    for (seat = 0; seat < 10; seat++) {
        unit = point->getSeatUnit(seat);
        if (unit) {
            sVector4 negated;
            psNeg3(&negated, unit->mForward);
            psCopyVec4(&direction, &negated);
            direction.y = 0.0f;
            cExitCarrierMessage turn(&direction.x, 0.0f, false, 0.0f, 1);
            turn.send(&static_cast<cMsgQueue&>(*unit));
            cPlayerController* player = unitFindLocalPlayer(static_cast<cOrderUnit*>(static_cast<cReflect*>(unit)));
            if (player && unit != holder) {
                playerUnit = player->mpOwnUnit;
                if (playerUnit) {
                    if (unit->isKindOf(&cCharacter::sClass) && static_cast<cCharacter*>(unit)->mbGuardingCapturePoint) {
                        cStopAndGuardOrderMessage order;
                        order.mpOwner = reinterpret_cast<cOrderOwner*>(playerUnit);
                        order.mpTarget = static_cast<cOrderUnit*>(static_cast<cReflect*>(point));
                        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &order, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
                    } else {
                        cFollowObjectOrderMessage order(playerUnit);
                        order.mTime = unit->getFollowDistance();
                        order.mpOwner = reinterpret_cast<cOrderOwner*>(playerUnit);
                        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &order, getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId));
                    }
                }
            }
        }
    }
    if (report) {
        if (!unitTransferPlayer(point, holder, 1, 5, 1)) {
            unitNotifyPlayer(point);
        }
    }
}

// a unit of the point's army joins while the flag is not up, any other one only into an empty point
int cCapturePoint::getBoardingSeat(cOrderUnit* other) {
    if (other) {
        int army = static_cast<cUnit*>(static_cast<cReflect*>(other))->mOwnerArmy;
        if ((army == mOwnerArmy && !mActive) || (!getPassengerCount() && army != mOwnerArmy)) {
            return chooseSeatForUnit(static_cast<cUnit*>(static_cast<cReflect*>(other)), 1);
        }
    }
    return -1;
}

// the free seat nearest to the unit that is not held for another unit (a seat is held 3 seconds for the unit
// that took it, unless this one is within 0.9 of that unit's squared distance); -1 for none
int cCapturePoint::chooseSeatForUnit(cUnit* unit, int force) {
    int best = -1;
    f32 now;
    f32 bestDistance = 3.402823466e+38f;
    now = gGameTime;
    u32 count = getCount();
    if (getPassengerCount() < count) {
        for (u32 i = 0; i < 10; i++) {
            sSeat* seat = getSeat(i);
            if (seatIsActive(seat)) {
                const sVector4& attach = seat->mpAttach->mPosition;
                sVector4 offset = psSub3Pairs(unit->mPosition, attach);
                f32 distance = psLengthSq3(&offset);
                bool nearer = false;
                if (mpSeatReservedFor[i]) {
                    sVector4 heldOffset = psSub3(mpSeatReservedFor[i]->mPosition, attach);
                    if (distance < 0.9f * psLengthSq3(&heldOffset)) {
                        nearer = true;
                    }
                }
                if (!seat->mpUnit && (force || mSeatReservedUntil[i] <= now || mpSeatReservedFor[i] == unit || nearer)) {
                    if (best < 0 || distance < bestDistance) {
                        bestDistance = distance;
                        best = i;
                    }
                }
            }
        }
    }
    if (best >= 0) {
        mSeatReservedUntil[best] = 3.0f + now;
        mpSeatReservedFor[best] = unit;
    }
    return best;
}

// a usable empty seat whose hold time has passed
bool cCapturePoint::hasFreeSeat() {
    f32 now = gGameTime;
    for (u32 i = 0; i < 10; i++) {
        sSeat* seat = getSeat(i);
        if (seatIsActive(seat) && !seat->mpUnit && mSeatReservedUntil[i] <= now) {
            return true;
        }
    }
    return false;
}

// the type's sound of the event (NeutralFlagCapturedByEnemy and on, by index) in the first free of the three voices
extern "C" void capturePointPlayEvent(cCapturePoint* point, int event) {
    u32* voice;
    for (u32 i = 0; i < 3; i++) {
        if (!point->mVoices[i]) {
            cSoundBase* sound = point->getCapturePointBase()->eventSoundOf(event);
            if (sound) {
                voice = &point->mVoices[i];
                *voice = soundPlay(sound, 'CAP0', voice, &point->mPosition, soundClearOwnerHandle, 0, 0, 0);
                return;
            }
        }
    }
}

// the pulley loop while the flag moves (a looped sample needs no owner handle)
extern "C" void capturePointStartPulleySound(cCapturePoint* point) {
    if (!point->mPulleyVoice) {
        cSoundBase* pulley = point->getCapturePointBase()->mPulleyLoopSound;
        if (pulley) {
            if (pulley->mHasLoop) {
                point->mPulleyVoice = soundPlay(pulley, 'CAP1', 0, &point->mPosition, 0, 0, 0, 0);
            } else {
                point->mPulleyVoice = soundPlay(pulley, 'CAP2', &point->mPulleyVoice, &point->mPosition, soundClearOwnerHandle, 0, 0, 0);
            }
        }
    }
}

extern "C" void capturePointStopPulleySound(cCapturePoint* point) {
    soundHandleReleaseMutingUnlooped(&point->mPulleyVoice);
}

// the capture order's message (cCapturePointOrder): event 8 when the last seated unit is allied with the local
// player's unit (unitArmiesAreEqualOrArmy5)
extern "C" void capturePointCheckAlliedOccupant(cCapturePoint* point) {
    u32 i;
    cUnit* occupant = 0;
    for (i = 0; i < 10; i++) {
        sSeat* seat = point->getSeats()->getSeat(i);
        if (seat->mpUnit) {
            occupant = seat->mpUnit;
        }
    }
    if (occupant && localPlayer()->mpUnit) {
        if (unitArmiesAreEqualOrArmy5(reinterpret_cast<cOrderUnit*>(occupant), reinterpret_cast<cOrderUnit*>(localPlayer()->mpUnit), 1)) {
            capturePointPlayEvent(point, 8);
        }
    }
}

// a unit starts to take the point (cCapturePointOrder's constructor): the flag counts as down; events 0 / 1 (4 / 5
// once up) by the unit's hostility to the local player
extern "C" void capturePointStartCapture(cCapturePoint* point, cUnit* unit) {
    if (point->mpUnitHolder) {
        installationNotifyHuds(reinterpret_cast<cStrategicInstallation*>(point->mpUnitHolder), 0);
    }
    point->mActive = false;
    point->mbFlagWasLowered = 1;
    if (localPlayer()->mpUnit) {
        if (point->mActive) {
            if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(localPlayer()->mpUnit))) {
                capturePointPlayEvent(point, 4);
            } else {
                capturePointPlayEvent(point, 5);
            }
        } else {
            if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(localPlayer()->mpUnit))) {
                capturePointPlayEvent(point, 0);
            } else {
                capturePointPlayEvent(point, 1);
            }
        }
    }
}

// the health of the unit in seat 0, the point's own without one
s8 cCapturePoint::getHealthPercent() {
    cUnit* unit = carrierGetSeatUnit(this, 0);
    if (unit) {
        return unit->getHealthPercent();
    }
    return sProbeMaterial::getHealthPercent();
}

// a unit leaves its seat (as cBuildingImp's); the pulley stops when the point is left empty
cObjectIdRef cCapturePoint::unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    cUnit* unit = removeUnitFromSeat(seat);
    if (unit) {
        result.mValue = unit->mId;
        if (gGame.mIsNetworkGame && send) {
            gGame.mpSession->mpMessages->sendSlotVacateForUnit((cNetObject*)unit, (cNetObject*)this, seat, 0);   // units are net objects
        }
    }
    if (isEmpty()) {
        capturePointStopPulleySound(this);
    }
    return result;
}

// the first seated unit is of the other side ((army == 0) against the point's army), active and unitIsCommandable
extern "C" int capturePointHasActiveEnemyOccupant(cCapturePoint* point) {
    if (!point->isManned()) {
        return 0;
    }
    cUnit* unit = point->getSeatUnit(point->findOccupiedSeat(0));
    if (!unit || (unit->mOwnerArmy == 0) == point->mOwnerArmy || !unitIsActive(unit) || !unitIsCommandable(unit)) {
        return 0;
    }
    return 1;
}

// the model gets back the shape flags onRemoveFromWorld saved
void cCapturePoint::onAddToWorld() {
    if (mSavedShapeFlags) {
        modelSetShapeFlags(mpModel, mSavedShapeFlags);
    }
}

void cCapturePoint::onRemoveFromWorld() {
    capturePointNotifyOccupants(this, mpPlayer != 0);
    capturePointStopPulleySound(this);
    mSavedShapeFlags = mpModel->mShapeFlags;
    cBuildingImp::onRemoveFromWorld();
}

// the aim position is 2.5 above the point
int cCapturePoint::getAimPoint(sVector4* position, cAttachedWeapon*, int) {
    psCopyVec4(position, &mPosition);
    position->y += 2.5f;
    return 1;
}

// a unit of another army than the holder's takes a seat: the flag no longer counts as up
void cCapturePoint::onSeatTaken(sSeat* seat) {
    int army = seat->mpUnit->mOwnerArmy;
    int holder = capturePointGetHolderArmy(this);
    if (holder != army) {
        mActive = false;
        mbFlagWasLowered = 1;
    }
}

cSprite* cCapturePoint::getSprite() {
    return cUnit::getSprite();
}

int cCapturePoint::isRadarFlashing() {
    int result = 0;
    if ((mFlags & 0x40) || mFlagState != 2) {
        result = 1;
    }
    return result;
}

// a point of a type captured only once can no longer be taken after its first capture
extern "C" bool capturePointCanBeCaptured(cCapturePoint* point) {
    if (point->getCapturePointBase()->mCaptureOnceOnly && point->mbHasBeenCaptured) {
        return false;
    }
    return true;
}

// the unit holds the entry (its index, -1 for none)
extern "C" bool capturePointIsEntryHeldBy(cCapturePoint* point, int entry, cUnit* unit) {
    if (entry != -1 && point->mEntries[entry].mpUnit == unit) {
        return true;
    }
    return false;
}

// the unit lets the entry go (kept for it one more second)
extern "C" void capturePointReleaseEntry(cCapturePoint* point, int entry, cUnit* unit) {
    if (entry >= 0) {
        sCapturePointEntry* place = &point->mEntries[entry];
        f32 hold = 1.0f;
        place->mbClaimed = 0;
        place->mpUnit = unit;
        f32 now = gGameTime;
        place->mExpireTime = hold + now;
    }
}

// the unit takes the entry
extern "C" void capturePointClaimEntry(cCapturePoint* point, int entry, cUnit* unit) {
    if (entry >= 0) {
        sCapturePointEntry* place = &point->mEntries[entry];
        f32 hold = 1.0f;
        place->mbClaimed = 1;
        place->mpUnit = unit;
        f32 now = gGameTime;
        place->mExpireTime = hold + now;
    }
}

inline f32 lengthSq(sVector2 v) {
    return v.x * v.x + v.y * v.y;
}

// The offset across the ground from one entry to another
static inline sVector2 entryOffset(const sCapturePointEntry& a, const sCapturePointEntry& b) {
    sVector2 d;
    d.x = a.mX - b.mX;
    d.y = a.mZ - b.mZ;
    return d;
}

// the entry the unit should go to (held for it 1 second), -1 for none. An entry held by another unit is
// skipped unless its hold has run out or the unit is within 0.9 of that unit's squared distance. With no entry held,
// the nearest; else the lowest score: the distance from the point's centre (5 less for a vehicle beyond 15), plus a
// tenth of the distance to the entry (at least 10), plus a tenth of 100 less the distance to the nearest held entry.
extern "C" int capturePointFindEntry(cCapturePoint* point, cUnit* unit) {
    f32 now;
    f32 bestScore;
    sVector4 place;
    place.y = point->mPosition.y;
    int best = -1;
    bestScore = 3.402823466e+38f;
    int held = 0;
    now = gGameTime;
    for (int i = 0; i < 24; i++) {
        if (point->mEntries[i].mpUnit) {
            held++;
        }
    }
    for (int i = 0; i < 24; i++) {
        if (!point->mEntries[i].mbActive) {
            continue;
        }
        place.z = point->mEntries[i].mZ;
        place.x = point->mEntries[i].mX;
        sVector4 offset = psSub3Pairs(unit->mPosition, place);
        f32 distance = lengthSqXZ(offset);
        bool nearer = false;
        if (!point->mEntries[i].mbClaimed && point->mEntries[i].mpUnit && point->mEntries[i].mExpireTime >= now) {
            sVector4 heldOffset = psSub3Pairs(point->mEntries[i].mpUnit->mPosition, place);
            if (distance < 0.9f * lengthSqXZ(heldOffset)) {
                nearer = true;
            }
        }
        if (point->mEntries[i].mpUnit != unit
            && (point->mEntries[i].mbClaimed || !(point->mEntries[i].mExpireTime < now || nearer))) {
            continue;
        }
        if (held == 0) {
            if (best == -1 || distance < bestScore) {
                bestScore = distance;
                best = i;
            }
            continue;
        }
        f32 nearest = 3.402823466e+38f;
        int nearestEntry = -1;
        if (held > 0) {
            for (int j = 0; j < 24; j++) {
                if (point->mEntries[j].mpUnit) {
                    f32 apart = lengthSq(entryOffset(point->mEntries[i], point->mEntries[j]));
                    if (nearestEntry == -1 || apart < nearest) {
                        nearestEntry = j;
                        nearest = apart;
                    }
                }
            }
        }
        sVector4 centreOffset = psSub3Pairs(point->mPosition, place);
        f32 score = squareRoot(lengthSqXZ(centreOffset));
        if (unit->isKindOf(&cVehicle::sClass) && score > 15.0f) {
            score -= 5.0f;
        }
        f32 range = psSqrtNewton(distance);
        f32 d = range - 10.0f;
        score += 0.1f * (d >= 0.0f ? range : 10.0f);
        if (held > 0) {
            score += 0.1f * (100.0f - psSqrtNewton(nearest));
        }
        if (best == -1 || score < bestScore) {
            bestScore = score;
            best = i;
        }
    }
    if (best != -1) {
        point->mEntries[best].mExpireTime = 1.0f + now;
        point->mEntries[best].mpUnit = unit;
        return best;
    }
    return -1;
}

// the place of an entry at the point's height; the point's position for -1
extern "C" void capturePointGetEntryPosition(cCapturePoint* point, int entry, sVector4* out) {
    if (entry < 0) {
        psCopyVec4(out, &point->mPosition);
        return;
    }
    sCapturePointEntry* place = &point->mEntries[entry];
    out->x = place->mX;
    out->y = point->mPosition.y;
    out->z = place->mZ;
}

// the army of the point: its holder's, else its own once the flag is fully up, else 5 (none)
int cCapturePoint::getEffectiveArmy() {
    int army = 5;
    if (getUnitHolder()) {
        army = getUnitHolder()->mArmy;
    } else if (capturePointGetFlagHeightPercent(this) >= 100.0f) {
        army = mOwnerArmy;
    }
    return army;
}

// Lua's release of the point's three event voices
extern "C" void capturePointReleaseVoices(cCapturePoint* point) {
    for (u32 i = 0; i < 3; i++) {
        if (point->mVoices[i]) {
            soundReleaseVoice(point->mVoices[i], 1);
            point->mVoices[i] = 0;
        }
    }
}

void cCapturePointTakenMessage::visit(cMsgQueue* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gCapturePointTakenMessageTypeIdGuard, gCapturePointTakenMessageTypeId));
}

int cCapturePoint::getUpdateKey() {
    return 0x60000000;
}

int cCapturePoint::getDrawKey() {
    return 0x60000000;
}

int cCapturePoint::getCaptureState() {
    return 0;
}

u32 cCapturePoint::getTypeFlags() {
    return getBase()->mShapeFlags;
}

cBuildingImpBase* cCapturePoint::getBase() const {
    return mBase;
}

cUnitCarrierBase* cCapturePoint::getCarrierBase() {
    return mBase;
}

cUnitBase* cCapturePoint::getInfo() {
    return mBase;
}

int cCapturePoint::getUnitSortKey() {
    return 0x50000000;
}

// ---- reflection statics and property tables ----

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// How the flag goes up (mRaiseAnimType) and what the point is (mCapturePointType).
static cEnumDescriptor sRaiseAnimType("eRaiseAnimType",
    cEnumValue("eRaiseAnim_PullFlag", 0) | cEnumValue("eRaiseAnim_TurnHandle", 1)
    | cEnumValue("eRaiseAnim_Spare3", 2) | cEnumValue("eRaiseAnim_Spare4", 3)
    | cEnumValue("eRaiseAnim_Spare5", 4) | cEnumValue("eRaiseAnim_Spare6", 5)
    | cEnumValue("eRaiseAnim_Spare7", 6) | cEnumValue("eRaiseAnim_Spare8", 7));

static cEnumDescriptor sCapturePointType("eCapturePointType",
    cEnumValue("eFlag", 0) | cEnumValue("eHelipad", 1) | cEnumValue("eDetonator", 2));

// cCapturePointBase
cFxString cCapturePointBase::sClassName("cCapturePointBase");
cTypeList cCapturePointBase::sBaseTypes((cTypeLink(0)));
cClassDescriptor cCapturePointBase::sClass(cFxString("cCapturePointBase"), cFxString("cBuildingImpBase"),
                                           cCapturePointBase::create, &cCapturePointBase::sBaseTypes, 0);
static cPropertyGroup sCapturePointBaseGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cCapturePointBase::sClass);

#define BASE_PROPERTY(DefClass, TypeName, Member) \
    REFLECT_PROPERTY(DefClass, cCapturePointBase, TypeName, Member, 1, 4)

REFLECT_REGISTRAR(cCapturePointBaseRegistrar, sCapturePointBaseRegistrar)

inline cCapturePointBaseRegistrar::cCapturePointBaseRegistrar() {
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagGood);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagBad);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagTundran);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagSolar);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagUnderWorld);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mFlagAnglo);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mRaiseLowerSpeed);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mNaturalFallSpeed);
    BASE_PROPERTY(cEnumPropertyDef, "eRaiseAnimType", mRaiseAnimType);
    BASE_PROPERTY(cEnumPropertyDef, "eCapturePointType", mCapturePointType);
    BASE_PROPERTY(cEnumPropertyDef, "eBoolean", mWindBlowFlag);
    BASE_PROPERTY(cEnumPropertyDef, "eBoolean", mCaptureOnceOnly);

    static cPropertyGroup sSounds(cFxString("sound"), cFxStringBuf("Sounds"), &cCapturePointBase::sClass);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", NeutralFlagCapturedByEnemy);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", NeutralFlagCapturedByAllied);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", NeutralFlagOwnedByEnemy);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", NeutralFlagOwnedByAllied);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", CapturedFlagOccupiedByEnemy);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", CapturedFlagOccupiedByAllied);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", CapturedFlagTakenByEnemy);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", CapturedFlagTakenByAllied);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", NeutralFlagBeingCapturedByAlliedUnderAttack);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", mPulleyLoopSound);
    static cPropertyGroupEnd sSoundsEnd;

    static cPropertyGroup sRadioEffects(cFxString("RadioEffects"), cFxStringBuf("Radio Effects"),
                                        &cCapturePointBase::sClass);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_WesternFrontier);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_Xylvanian);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_TundranTerritories);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_SolarEmpire);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_UnderWorld);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioMastEffect_AngloIsles);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_WesternFrontier);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_Xylvanian);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_TundranTerritories);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_SolarEmpire);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_UnderWorld);
    BASE_PROPERTY(cTequilaEffectResource, "cTequilaEffect", RadioTopEffect_AngloIsles);
    static cPropertyGroupEnd sRadioEffectsEnd;
}

// cCapturePoint
cFxString cCapturePoint::sClassName("cCapturePoint");
cTypeList cCapturePoint::sBaseTypes((cTypeLink("cCapturePointBase")));
cClassDescriptor cCapturePoint::sClass(cFxString("cCapturePoint"), cFxString("cBuildingImp"), cCapturePoint::create,
                                       &cCapturePoint::sBaseTypes, 0);
static cPropertyGroup sCapturePointGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cCapturePoint::sClass);

REFLECT_REGISTRAR(cCapturePointRegistrar, sCapturePointRegistrar)

inline cCapturePointRegistrar::cCapturePointRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cCapturePoint, "cCapturePointBase", mBase, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cCapturePoint, "cNodeHierarchy", mCurrentFlag, 1, 4);
}
