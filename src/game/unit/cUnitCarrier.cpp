// The seats of units that carry others: cSeatBase (a seat of a unit type), cUnitCarrierBase (the type data with ten
// seats), cUnitCarrier (the unit: ten sSeat, put in / take out, the seat weapons, the burn timer, revive) and
// the effect pool's slot (cTroopVoiceMessageQueueItem).
#include "game/cSeatBase.h"
#include "game/cUnitCarrierBase.h"
#include "game/cScriptManager.h"
#include "game/msgQueue.h"
#include "game/cUnitCarrier.h"
#include "game/net/cPlayerController.h"
#include "game/net/sProbe.h"
#include "game/gNoObject.h"
#include "game/cMovingUnit.h"
#include "game/cLuaScriptThread.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cWeapon.h"
#include "game/cWeaponTable.h"
#include "game/cCapturePoint.h"
#include "game/cSurfaceVehicle.h"
#include "game/cCharacter.h"
#include "game/cAirVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/cWorld.h"
#include "game/cCamera.h"
#include "game/cMatrix4x4.h"
#include "game/kuju_ps.h"
#include "game/net/cGameLoop.h"
#include "game/frame_time.h"
#include "game/sNodeTagQuery.h"
#include "game/sReviveSpot.h"
#include "game/net/sTreeNode.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cControlTransferMessage.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cUnitRevivedMessage.h"
#include "game/net/cMsgQueue.h"
#include "game/net/event_ids.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cClassDescriptor.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/script_calls.h"
#include "game/cWorldQuadtree.h"
#include "game/cUnit.h"
#include "game/cCubicCurve.h"
#include "game/cArmyAllegiance.h"

// The seat flag tests; seatIsLocked as script_calls.h has it. Other units declare them locally.
extern "C" {
bool seatHasNoExit(sSeat* seat);                // SEATFLAG_NO_EXIT
bool seatHasMaster(sSeat* seat);                // mMasterSeat >= 0
bool seatIsOccupied(sSeat* seat);               // active and holding a unit, or automatic, or phantom
}

extern "C" {
void unitSetContainer(cUnit* unit, cObjectIdRef* carrier, int seat);  // the unit's carrier and seat (-1: none)
void unitStopBottomAction(cUnit* unit);
int unitIsInvulnerable(cUnit* unit);
void unitStartPlayerRumble(cPhysicsObject* unit, f32 strength);
void unitSetRotationAngles(cPhysicsObject* unit, const sVector4* angles);
void cameraStartStep(cCamera* camera, cReflect* target, int, f32);
int unitHasBuildingGroupType(cUnit* unit);
void interactionForwardToBottomActions(void* commandBar, cUnit* unit, cUnit* carrier, int);
bool unitIsCommandedByLocalPlayer(sPlayerManager* playerManager, cPhysicsObject* unit);   // as physics_calls.h
int interactionOrderUnitToFollow(void* port, cUnit* unit, int a, int b);
}

extern cMemTag gLevelTag;
extern s32 gNoObject[2];
extern "C" double atan2(double, double);

// the type id of cPassengerEnteredMessage (the message putInSeat sends)
s32 gPassengerEnteredMessageTypeId;
s8 gPassengerEnteredMessageTypeIdGuard;

cTroopVoiceMessageQueueItem::cTroopVoiceMessageQueueItem() {
    mMessageId = 0x30;
    mExpireTime = 0.0f;
    mpNext = 0;
}

cTroopVoiceMessageQueueItem::cTroopVoiceMessageQueueItem(int arg) {
    mMessageId = arg;
    mExpireTime = 0.0f;
    mpNext = 0;
}

// ---- cSeatBase ----

REFLECT_REGISTER_PROPERTY(cSeatBase)

REFLECT_SAVE(cSeatBase)

REFLECT_CREATE(cSeatBase)

REFLECT_ISKINDOF(cSeatBase, cBase)

REFLECT_RESOLVE(cSeatBase, cBase)

REFLECT_GET_CLASS(cSeatBase)

REFLECT_PROPERTIES(cSeatBase, cBase)

// ---- cUnitCarrierBase ----

REFLECT_SUPER_RESOLVE(cUnitCarrierBase)

REFLECT_REGISTER_PROPERTY(cUnitCarrierBase)

REFLECT_SUPER_PROPERTIES(cUnitCarrierBase)

REFLECT_SAVE(cUnitCarrierBase)

// no pool (the constructor is not inlined)
cReflect* cUnitCarrierBase::create(const cObjectCreateArgs* args) {
    cUnitCarrierBase* object = new (gReflectedTag, 0) cUnitCarrierBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    return object;
}

REFLECT_ISKINDOF(cUnitCarrierBase, cUnitBase)

REFLECT_RESOLVE(cUnitCarrierBase, cUnitBase)

REFLECT_GET_CLASS(cUnitCarrierBase)

REFLECT_PROPERTIES(cUnitCarrierBase, cUnitBase)

// ---- cUnitCarrier ----

REFLECT_SUPER(cUnitCarrier)

REFLECT_SAVE(cUnitCarrier)

REFLECT_ISKINDOF(cUnitCarrier, cUnit)

REFLECT_RESOLVE(cUnitCarrier, cUnit)

REFLECT_GET_CLASS(cUnitCarrier)

REFLECT_PROPERTIES(cUnitCarrier, cUnit)

int cSeatBase::getPool() {
    return 0;
}

void cSeatBase::endCreate() {
}

// ---- sSeat ----

void sSeat::reset() {
    mFlags = 0;
    mpAttachParent = 0;
    mpAttach = 0;
    mpUnit = 0;
    mpView = 0;
    mpViewParent = 0;
    mpData = 0;
    mpPlayerWeapon = 0;
    mOccupantId = 0;
    mExitDelay = 0;
    mMasterSeat = -1;
}

sSeat::sSeat() {
    mFlags = 0;
    mpAttachParent = 0;
    mpAttach = 0;
    mpUnit = 0;
    mpView = 0;
    mpViewParent = 0;
    mpData = 0;
    mpPlayerWeapon = 0;
    mOccupantId = 0;
    mExitDelay = 0;
    mMasterSeat = -1;
}

sSeat::~sSeat() {
}

extern "C" bool seatIsOccupied(sSeat* seat) {
    if ((seatIsActive(seat) && seat->mpUnit) || seatIsAutomatic(seat) || seatIsPhantom(seat)) {
        return true;
    }
    return false;
}

extern "C" bool seatIsActive(sSeat* seat) {
    return seat->mFlags & 1;
}

extern "C" int seatIsLocked(sSeat* seat) {
    return !(seat->mFlags & 0x80);
}

extern "C" bool seatHasNoExit(sSeat* seat) {
    return (seat->mFlags >> 8) & 1;
}

extern "C" bool seatIsAutomatic(sSeat* seat) {
    return (seat->mFlags >> 5) & 1;
}

extern "C" bool seatIsPhantom(sSeat* seat) {
    return (seat->mFlags >> 6) & 1;
}

extern "C" bool seatIsForVehicle(sSeat* seat) {
    return (seat->mFlags >> 2) & 1;
}

extern "C" bool seatHasMaster(sSeat* seat) {
    return !(seat->mMasterSeat < 0);
}

// ---- cUnitCarrierBase ----

cUnitCarrierBase::cUnitCarrierBase() {
    mCatchFireHealth = 0;
    mBurnToDeathTime = 0.0f;
    mSeatDataCount = 0;
    for (int i = 0; i < 10; i++) {
        mSeatData[i] = 0;
    }
}

void cUnitCarrierBase::onLevelLoaded() {
}

// ---- cUnitCarrier ----

cUnitCarrier::cUnitCarrier() {
    mSeatCheckIndex = 0;
    for (u32 i = 0; i < 10; i++) {
        getSeat(i)->reset();
    }
    mSeatCount = 0;
    mPassengerCount = 0;
    mAutomaticSeatCount = 0;
    mBurnTimer = 0.0f;
    mpSeatBases = 0;
    mSurfaceVehicleCount = 0;
    mVehicleSeatCount = 0;
    mpPlayerPassenger = 0;
    mbPassengersSeated = 0;
}

// the seats, then ~cUnit
cUnitCarrier::~cUnitCarrier() {
}

// each seat's weapon goes into the unit's weapon table; the free attack flags of all of them go to the type data
void cUnitCarrier::addSeatWeapons() {
    u32 flags = 0;
    for (int i = 0; i < 10; i++) {
        sSeat* seat = getSeat(i);
        if (seat->mpData) {
            weaponTableAddWeapon(static_cast<cWeaponTable*>(unitGetWeapons(this)),
                                 reinterpret_cast<cAttachedWeapon*>(seat->mpData), reinterpret_cast<sWeaponSlotMount*>(seat));
            flags |= seat->mpData->mpType->mFreeAttackFlags;
        }
    }
    weaponTableLinkSlotsToSeats(static_cast<cWeaponTable*>(unitGetWeapons(this)));
    getInfo()->mFreeAttackFlags = flags;
}

void cUnitCarrier::removeSeatWeapons() {
    for (int i = 0; i < 10; i++) {
        sSeat* seat = getSeat(i);
        if (seat->mpData) {
            weaponTableRemoveWeapon(static_cast<cWeaponTable*>(unitGetWeapons(this)),
                                    reinterpret_cast<cAttachedWeapon*>(seat->mpData), reinterpret_cast<sWeaponSlotMount*>(seat));
        }
    }
}

// the node below a seat node (its first child) and the seat node itself as the tree walks see them
static inline sTreeNode* childOf(sSeatAttach* node) {
    return reinterpret_cast<sTreeNode**>(node)[1];
}

static inline sTreeNode* treeNodeOf(sSeatAttach* node) {
    return reinterpret_cast<sTreeNode*>(node);
}

// the seats from the type data: each seat base with a flag of 0x61 finds its model nodes (tag 10 + seat), its
// view node (tag 0x17 below it), its weapons; the counts of seats, phantom, automatic and vehicle seats follow
void cUnitCarrier::initSeats(cSeatBase** seatBases) {
    sNodeTagQuery query;
    const u8 skipIds[10] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    mSeatCount = 0;
    mPassengerCount = 0;
    mAutomaticSeatCount = 0;
    mSeatRefreshTimer = 0.0f;
    mpSeatBases = seatBases;
    removeSeatWeapons();
    for (u32 i = 0; i < 10; i++) {
        if (seatBases[(u8)i] && (seatBases[(u8)i]->SeatFlags & 0x61)) {
            query.mType = i + 10;
            query.mMaximum = 1;
            query.mpNodes = reinterpret_cast<cModelNode**>(&mSeatArray[(u8)i].mpAttach);
            query.mCount = 0;
            query.mpParents = &mSeatArray[(u8)i].mpAttachParent;
            if (mpModel) {
                modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
            }
            if (mSeatArray[(u8)i].mpAttach && mSeatArray[(u8)i].mpAttachParent) {
                mSeatCount++;
                mSeatArray[(u8)i].mFlags = seatBases[(u8)i]->SeatFlags;
                mSeatArray[(u8)i].mMasterSeat = seatBases[(u8)i]->MasterSeatIndex;
                mSeatArray[(u8)i].mpUnit = 0;
                if (seatBases[(u8)i]->DisplayType == 0) {
                    mSeatArray[(u8)i].mpView = 0;
                    mSeatArray[(u8)i].mpViewParent = 0;
                } else {
                    query.mMaximum = 1;
                    query.mCount = 0;
                    if (childOf(mSeatArray[(u8)i].mpAttach)) {
                        query.mType = 0x17;
                        query.mpNodes = reinterpret_cast<cModelNode**>(&mSeatArray[(u8)i].mpView);
                        query.mpParents = &mSeatArray[(u8)i].mpViewParent;
                        collectNodes(childOf(mSeatArray[(u8)i].mpAttach), treeNodeOf(mSeatArray[(u8)i].mpAttach),
                                     reinterpret_cast<sNodeCollect*>(&query), skipIds, 10);
                    }
                    if (query.mCount == 0) {
                        mSeatArray[(u8)i].mpView = mSeatArray[(u8)i].mpAttach;
                        mSeatArray[(u8)i].mpViewParent = mSeatArray[(u8)i].mpAttachParent;
                    }
                }
                if (seatBases[(u8)i]->WeaponType) {
                    if (mSeatArray[(u8)i].mpData) {
                        weaponResetToTypeDefaults(mSeatArray[(u8)i].mpData, childOf(mSeatArray[(u8)i].mpAttach), treeNodeOf(mSeatArray[(u8)i].mpAttach));
                    } else {
                        mSeatArray[(u8)i].mpData = new (gLevelTag, 0) cWeapon(seatBases[(u8)i]->WeaponType, this,
                                                                          childOf(mSeatArray[(u8)i].mpAttach),
                                                                          treeNodeOf(mSeatArray[(u8)i].mpAttach));
                    }
                    if (!mSeatArray[(u8)i].mpData->mpBarrelNode) {
                        mSeatArray[(u8)i].mpData = 0;
                    } else {
                        mSeatArray[(u8)i].mpData->mSeatIndex = i;
                    }
                }
                if (seatBases[(u8)i]->PlayerWeaponType) {
                    mSeatArray[(u8)i].mpPlayerWeapon = weaponCreateFromType(seatBases[(u8)i]->PlayerWeaponType, this,
                                                                childOf(mSeatArray[(u8)i].mpAttach), treeNodeOf(mSeatArray[(u8)i].mpAttach));
                    if (!mSeatArray[(u8)i].mpPlayerWeapon->mpBarrelNode) {
                        mSeatArray[(u8)i].mpPlayerWeapon = 0;
                    }
                }
                if (seatIsPhantom(&mSeatArray[(u8)i])) {
                    mPassengerCount++;
                }
                if (seatIsAutomatic(&mSeatArray[(u8)i])) {
                    mAutomaticSeatCount++;
                }
            }
            if (seatBases[(u8)i] && (seatBases[(u8)i]->SeatFlags & 4)) {
                mVehicleSeatCount++;
            }
        }
    }
    if (getSeat(0)->mpPlayerWeapon) {
        mpPlayerWeapon = reinterpret_cast<sPlayerWeaponData*>(getSeat(0)->mpPlayerWeapon);
    } else {
        mpPlayerWeapon = 0;
    }
    addSeatWeapons();
    if (mSeatCount && !seatIsActive(&mSeatArray[0]) && !seatIsPhantom(&mSeatArray[0])) {
        seatIsAutomatic(&mSeatArray[0]);
    }
}

// a random seat among the active ones that have an exit, 0 for none
sSeat* cUnitCarrier::getRandomExitSeat() {
    int count = 0;
    int i;
    for (i = 0; i < 10; i++) {
        sSeat* seat = &mSeatArray[i];
        if (seatIsActive(seat) && !seatHasNoExit(seat)) {
            count++;
        }
    }
    int pick = randomU32Below(count);
    for (i = 0; i < 10; i++) {
        sSeat* seat = &mSeatArray[i];
        if (seatIsActive(seat) && !seatHasNoExit(seat) && --pick <= 0) {
            return &mSeatArray[i];
        }
    }
    return 0;
}

// the model back in the world under the unit's army, unless the unit is a capture point
static inline void placeEmptyModel(cUnitCarrier* carrier) {
    if (!carrier->isKindOf(&cCapturePoint::sClass) && carrier->isEmpty() && objectIsLive(carrier)
        && !(carrier->mMaterialFlags & 0x40) && (carrier->mUnitFlags & 0x100000)) {
        unitSetArmy(carrier, carrier->getInfo()->mArmy);
        worldPlaceModel(gWorld, carrier->mpModel, &carrier->mRight, !(carrier->mUnitFlags & 0x80));
    }
}

// takes the unit out of the seat and returns it
cUnit* cUnitCarrier::removeUnitFromSeat(u8 index) {
    sSeat* seat = &mSeatArray[index];
    cUnit* unit = seat->mpUnit;
    if (unit) {
        onSeatVacated(seat);
        seat->mpUnit = 0;
        cObjectIdRef none;
        none.mValue = gNoObject[0];
        unitSetContainer(unit, &none, -1);
        unitStopBottomAction(unit);
        mPassengerCount--;
        placeEmptyModel(this);
        if (unit->isKindOf(&cSurfaceVehicle::sClass)) {
            mSurfaceVehicleCount--;
        }
        if (unit == mpPlayerPassenger) {
            mpPlayerPassenger = 0;
        }
    }
    return unit;
}

void cUnitCarrier::onSeatVacated(sSeat*) {
}

// the seat's unit is let go without telling it (the update finds it in another carrier)
cUnit* cUnitCarrier::clearSeat(u8 index) {
    cUnit* unit = mSeatArray[index].mpUnit;
    if (unit) {
        mSeatArray[index].mpUnit = 0;
        mPassengerCount--;
        placeEmptyModel(this);
        if (unit->isKindOf(&cSurfaceVehicle::sClass)) {
            mSurfaceVehicleCount--;
        }
    }
    return unit;
}

// the first free seat, -1 for none
int cUnitCarrier::findFreeSeat() {
    if (mPassengerCount < mSeatCount) {
        for (u32 i = 0; i < 10; i++) {
            sSeat* seat = &mSeatArray[i];
            if (seatIsActive(seat) && !mSeatArray[i].mpUnit && !seatIsAutomatic(seat) && !seatIsPhantom(seat)) {
                return i;
            }
        }
    }
    return -1;
}

bool cUnitCarrier::isSeatFree(int index) {
    if (index >= 0 && index < 10) {
        sSeat* seat = &mSeatArray[index];
        if (seatIsActive(seat) && !mSeatArray[index].mpUnit && !seatIsAutomatic(seat) && !seatIsPhantom(seat)) {
            return true;
        }
    }
    return false;
}

// the first seat for a vehicle
int cUnitCarrier::findVehicleSeat() {
    for (u32 i = 0; i < 10; i++) {
        sSeat* seat = &mSeatArray[i];
        if (seatIsActive(seat) && seatIsForVehicle(seat)) {
            return i;
        }
    }
    return -1;
}

int cUnitCarrier::findFreeSeatForVehicle() {
    if (mSurfaceVehicleCount < mVehicleSeatCount) {
        return findFreeSeat();
    }
    return -1;
}

// 0 when seat 0 can be taken
int cUnitCarrier::getBoardingSeat(cOrderUnit*) {
    if (seatIsActive(&mSeatArray[0]) && !seatIsAutomatic(&mSeatArray[0]) && !seatIsLocked(&mSeatArray[0])) {
        return 0;
    }
    return -1;
}

// the first seat from `first` that holds a unit
int cUnitCarrier::findOccupiedSeat(int first) {
    if (mPassengerCount) {
        for (u32 i = first; i < 10; i++) {
            sSeat* seat = &mSeatArray[i];
            if (seatIsActive(seat) && mSeatArray[i].mpUnit) {
                return i;
            }
        }
    }
    return -1;
}

// the unit takes the seat (1), or the seat is not active or taken (0)
bool cUnitCarrier::putInSeat(u8 index, cUnit* unit, void* seatData) {
    cWorld* world;
    sSeat* seat = &mSeatArray[index];
    if (seatIsActive(seat) && !mSeatArray[index].mpUnit) {
        mSeatArray[index].mpUnit = unit;
        cObjectIdRef self;
        self.mValue = mId;
        unitSetContainer(unit, &self, index);
        mPassengerCount++;
        onSeatTaken(seat);
        if (!isKindOf(&cCapturePoint::sClass)) {
            world = gWorld;
            worldRemoveEntry(world, unit->getModel()->mWorldEntry);
        }
        if (unit->isKindOf(&cSurfaceVehicle::sClass)) {
            mSurfaceVehicleCount++;
            static_cast<cSurfaceVehicle*>(unit)->getPhysicsController()->release();
            unit->clearTaggedEffects();
            unit->mAlpha = mAlpha;
        }
        cPassengerEnteredMessage message(reinterpret_cast<cOrderUnit*>(unit), reinterpret_cast<cOrderUnit*>(this));
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId));
        if (mUnitFlags & 0x100000) {
            unitSetArmy(this, unit->mOwnerArmy);
            worldPlaceModel(gWorld, mpModel, &mRight, !(mUnitFlags & 0x80));
        }
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &message, getEventTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId));
        unitStopBottomAction(unit);
        if (unit->mpPlayer) {
            mpPlayerPassenger = unit;
        }
        return true;
    }
    return false;
}

void cUnitCarrier::onSeatTaken(sSeat*) {
}

void cUnitCarrier::onOccupied() {
}

void cUnitCarrier::refreshSeats(cSeatBase**) {
}

// the carrier's update (the vehicles' and buildings' updates call it): one seat a frame checks that its unit
// is still carried here; the burn timer; burning while above the type's threshold; the local player's seat
extern "C" void unitCarrierUpdate(cUnitCarrier* carrier) {
#if BUILD_VERSION >= BW2_EU
    // EU: retries a network revive that failed (unitSetRevivePending)
    if (carrier->mbRevivePending && gGameTime > carrier->mReviveRetryTime) {
        if (!carrierRevive(carrier, carrier->mpReviveSpot, carrier->mReviveCount, carrier->mRevivePassengers)) {
            f32 now = gGameTime;
            carrier->mReviveRetryTime = now + 0.3f;
        }
    }
#endif
    unitUpdate(carrier);
    carrier->mSeatCheckIndex++;
    if (carrier->mSeatCheckIndex >= carrier->getCount()) {
        carrier->mSeatCheckIndex = 0;
    }
    cUnit* unit = carrier->mSeatArray[carrier->mSeatCheckIndex].mpUnit;
    if (unit) {
        cObjectId id;
        id.mValue = unit->mContainerId;
        cObjectHeader* container = cReflectionManager::get().findObject(id);
        if ((container ? container : 0) != static_cast<cObjectHeader*>(carrier)) {
            carrier->clearSeat(carrier->mSeatCheckIndex);
        }
    }
    if (objectIsLive(carrier)) {
        if (!carrier->isKindOf(&cCapturePoint::sClass) && carrier->mSeatRefreshTimer > 0.0f) {
            f32 frame = gFrameTime;
            carrier->mSeatRefreshTimer -= frame;
            if (carrier->mSeatRefreshTimer <= 0.0f) {
                carrier->mSeatRefreshTimer = 0.0f;
                carrier->refreshSeats(carrier->getCarrierBase()->mSeatData);
            }
        }
        carrier->updateSeatWeapons();
        if (carrier->isCatchingFire() && !unitIsInvulnerable(carrier)) {
            f32 threshold = carrier->getInfo()->mBurningThreshold;
            f32 current = carrier->mHeat;
            f32 heat = 2.0f * threshold - current;
            if (heat > 0.5f) {
                carrier->mHeat = 0.25f * heat + current;
            }
            f32 health = (f32)carrier->getCarrierBase()->mMaxHealth;
            f32 fraction = (f32)carrier->getCarrierBase()->mCatchFireHealth / 100.0f;
            f32 burn = fraction * health;
            f32 frame = gFrameTime;
            f32 perSecond = burn / carrier->getCarrierBase()->mBurnToDeathTime;
            f32 rate = perSecond * frame;
            s16 damage = (u16)(0.5f + rate);
            s16 amount = 1;
            if (damage > 1) {
                amount = damage;
            }
            carrier->reduceHealth(amount, carrier->mpLastAttacker);
            unitStartPlayerRumble(reinterpret_cast<cPhysicsObject*>(carrier), amount);
        }
        carrier->updateLocalPlayerSeat();
        carrier->releaseUnseatedPlayer();
    }
}

// mpPlayerPassenger is the unit in the first taken seat while it is of the local player's army
void cUnitCarrier::updateLocalPlayerSeat() {
    if (mpPlayer) {
        if (!mpPlayerPassenger) {
            mpPlayerPassenger = getSeatUnit(findOccupiedSeat(0));
            if (mpPlayerPassenger && mpPlayerPassenger->mOwnerArmy != mpPlayer->mArmy) {
                mpPlayerPassenger = 0;
            }
        }
    } else {
        mpPlayerPassenger = 0;
    }
}

// seats 1-9 with a weapon pass it slot 346 of the carrier
void cUnitCarrier::updateSeatWeapons() {
    for (u32 i = 1; i < 10; i++) {
        sSeat* seat = getSeat(i);
        if (seat && seat->mpData) {
            seat->mpData->update(isSeatTaken(i));
        }
    }
}

// a seat from 1 on with a weapon is occupied
bool cUnitCarrier::hasOccupiedGunSeat() {
    for (u32 i = 1; i < 10; i++) {
        sSeat* seat = getSeat(i);
        if (seat->mpData && seatIsOccupied(seat)) {
            return true;
        }
    }
    return false;
}

// the unit of seat 0 moves to the first free seat; false when there is none
bool cUnitCarrier::moveDriverToFreeSeat(cSeatBase** seatBases) {
    if (getSeat(0)->mpUnit) {
        int seat = findFreeSeat();
        if (seat >= 0) {
            putInSeat(seat, removeUnitFromSeat(0), seatBases);
        } else {
            return false;
        }
    }
    return true;
}

// the unit gets in (a capture point picks its seat, else seat 0 is made free): the carrier turns to its
// facing, the unit's player follows it with the camera, both hear of it (cControlTransferMessage)
int cUnitCarrier::takeAboard(cUnit* unit) {
    if ((mOwnerArmy == 0) == unit->mOwnerArmy && isManned()) {
        return 0;
    }
    sScriptPlayerController* player;
    cCamera* camera;
    int entered = 0;
    int seat = -1;
    if (isKindOf(&cCapturePoint::sClass)) {
        seat = chooseSeatForUnit(unit, 1);
        if (seat >= 0) {
            entered = 1;
        }
    } else if (moveDriverToFreeSeat(mpSeatBases)) {
        entered = 1;
        seat = 0;
    }
    if (entered) {
        f32 z = mForward.z;
        f32 heading = atan2(mForward.x, z);
        sVector4 angles = mRotationAngles;
        angles.y = heading;
        unitSetRotationAngles(reinterpret_cast<cPhysicsObject*>(this), &angles);
        sVector4 saved = mAimAngles;
        saved.y = heading;
        psCopyVec4(&mAimAngles, &saved);
        player = unit->mpPlayer;
        if (player) {
            camera = player->mpCamera;
            cameraSetTarget(camera, this, 1, 1);
            cameraStartStep(camera, this, 1, 2.0f);
        }
        unitStopBottomAction(this);
        putInSeat(seat, unit, mpSeatBases);
        cControlTransferMessage message;
        message.mpReleased = reinterpret_cast<cOrderUnit*>(unit);
        message.mpUnit = reinterpret_cast<cOrderUnit*>(this);
        message.mpController = reinterpret_cast<cPlayerController*>(player);
        message.mMode = 5;
        if (unitHasBuildingGroupType(this) && player) {
            player->mCommandBar[0x17F1 - 0x1D0] = 1;      // a byte of the command bar
        }
        msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &message, getEventTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId));
        interactionForwardToBottomActions(mpPlayer->mCommandBar, unit, this, 1);
        onPlayerEntered();
    }
    return entered;
}

// the passengers take the free seats that suit them (a vehicle while the vehicle seats last, or a character);
// a local player's unit gets in through slot 264; the count seated
int cUnitCarrier::seatPassengers(cUnit** passengers, cSeatBase** seatData) {
    u32 i;
    int seated = 0;
    for (i = 0; i < 10; i++) {
        cUnit* unit = passengers[i];
        if (unit && unit->mSeatIndex == -1) {
            sSeat* seat = getSeat(i);
            if (seatIsActive(seat) && !seatIsAutomatic(seat) && !seatIsPhantom(seat) && !seat->mpUnit) {
                if ((unit->isKindOf(&cSurfaceVehicle::sClass) && mSurfaceVehicleCount < mVehicleSeatCount)
                    || unit->isKindOf(&cCharacter::sClass)) {
                    if (unitIsCommandedByLocalPlayer(reinterpret_cast<sPlayerManager*>(gPlayerControllers), reinterpret_cast<cPhysicsObject*>(unit))) {
                        takeAboard(unit);
                        seated++;
                    } else {
                        putInSeat(i, unit, seatData);
                        seated++;
                    }
                }
            }
        }
    }
    mbPassengersSeated = 1;
    return seated;
}

// the seat's view node, else its weapon's turret node (at the seat's position), else the seat node; the
// identity and false when the seat has none
bool cUnitCarrier::getSeatMatrix(int index, cMatrix4x4* matrix) {
    sSeatAttach* view = mSeatArray[index].mpView;
    if (view) {
        psCopyMtx44(matrix, view->mMatrix);
        return true;
    }
    cWeapon* weapon = mSeatArray[index].mpData;
    if (weapon && weapon->mpTurretNode) {
        psCopyMtx44(matrix, reinterpret_cast<sSeatAttach*>(weapon->mpTurretNode)->mMatrix);
        psCopyVec4(matrix->m[3], &mSeatArray[index].mpAttach->mPosition);
        return true;
    }
    sSeatAttach* attach = mSeatArray[index].mpAttach;
    if (attach) {
        psCopyMtx44(matrix, attach->mMatrix);
        return true;
    }
    const sVector4* identity = reinterpret_cast<const sVector4*>(&gIdentityMatrix);
    psCopyMtx44(matrix, identity);
    return false;
}

cObjectIdRef cUnitCarrier::getSeatUnitId(int index) {
    if (index >= 0 && index < 10 && mSeatArray[index].mpUnit) {
        cObjectIdRef id;
        id.mValue = mSeatArray[index].mpUnit->mId;
        return id;
    }
    cObjectIdRef none;
    none.mValue = gNoObject[0];
    return none;
}

cUnit* cUnitCarrier::getSeatUnit(int index) {
    if (index >= 0 && index < 10) {
        return mSeatArray[index].mpUnit;
    }
    return 0;
}

// the same as slot 356, called directly (cCapturePoint::getHealthPercent)
extern "C" cUnit* carrierGetSeatUnit(cUnitCarrier* carrier, int index) {
    if (index >= 0 && index < 10) {
        return carrier->mSeatArray[index].mpUnit;
    }
    return 0;
}

// the position of seat `index`; false when it has none
extern "C" int unitGetPointPosition(cUnitCarrier* carrier, int index, sVector4* point) {
    if (index >= 0 && index < 10 && carrier->mSeatArray[index].mpAttach) {
        psCopyVec4(point, &carrier->mSeatArray[index].mpAttach->mPosition);
        return 1;
    }
    return 0;
}

// the player asks the carrier's driver to let its unit in: the driver turns towards the player's unit and the
// player's port answers (2 when the player has no unit); a carrier with no passengers left is emptied
extern "C" int carrierAskDriverToBoard(cUnitCarrier* carrier, cPlayerController* player) {
    int result = 2;
    if (player->mpOwnUnit) {
        sProbeBody* body = carrier->getBody();
        sVector4 offset = psSub3(*(sVector4*)reinterpret_cast<cUnit*>(player->mpOwnUnit)->getBody()->mTransform[3], *(sVector4*)body->mTransform[3]);
        cUnit* driver = carrier->getSeatUnit(0);
        if (driver) {
            cExitCarrierMessage turn(&offset.x, 1.0f, false, 0.0f, 1);
            turn.send(&static_cast<cMsgQueue&>(*driver));
            result = interactionOrderUnitToFollow(&player->port(), driver, 0, 0);
            if (!carrier->getSeats()->getPassengerCount()) {
                carrier->onEmptied();
                unitStopBottomAction(carrier);
            }
        }
    }
    return result;
}

// the order goes to the unit in seat 0 (a phantom seat 0: the type data is asked instead)
void cUnitCarrier::queueVoice(int order) {
    if (hasDriver()) {
        sSeat* seat = getSeat(0);
        if (seat) {
            if (seatIsPhantom(seat)) {
                getCarrierBase();
            } else if (seat->mpUnit) {
                seat->mpUnit->queueVoice(order);
            }
        }
    }
}

// the units get out (from seat 1 unless `all`; the locked seats only when `force`): each turns to the
// carrier's facing; the local player's unit is handed back to the player; the seat weapons are stopped
void cUnitCarrier::unloadPassengers(int all, int force) {
    cUnit* unit;
    u32 i;
    cUnit* holder = mpPlayerPassenger;
    for (i = (all == 0); i < 10; i++) {
        sSeat* seat = getSeats()->getSeat(i);
        bool leave;
        if (force) {
            leave = true;
        } else {
            leave = !seatIsLocked(seat);
        }
        unit = seat->mpUnit;
        if (unit && leave) {
            f32 speed = isKindOf(&cCapturePoint::sClass) ? 0.0f : 1.0f;
            cExitCarrierMessage turn(&unit->mForward.x, speed, false, 0.0f, 1);
            if (seat->mpUnit == holder) {
                onPlayerLeaving();
                turn.mPlayerController = reinterpret_cast<u32>(mpPlayer);
                turn.send(&static_cast<cMsgQueue&>(*unit));
                unitTransferPlayer(this, holder, 1, 5, 1);
            } else {
                turn.send(&static_cast<cMsgQueue&>(*unit));
            }
            getSeats()->removeUnitFromSeat(i);
            if (gGame.mIsNetworkGame) {
                gGame.mpSession->mpMessages->sendSlotVacateForUnit((cNetObject*)unit, (cNetObject*)this, i,
                                                               (mMaterialFlags >> 6) & 1);
            }
        }
        if (seat->mpData) {
            seat->mpData->stopFiringEffects();
        }
        if (seat->mpPlayerWeapon) {
            seat->mpPlayerWeapon->stopFiringEffects();
        }
    }
}

// the seated unit nearest to the position
extern "C" cUnit* carrierFindNearestPassenger(cUnitCarrier* carrier, const sVector4* position) {
    u32 i;
    f32 best = 3.402823466e+38f;
    cUnit* nearest = 0;
    for (i = 0; i < carrier->mSeatCount; i++) {
        cUnit* unit = carrier->getSeatUnit(i);
        if (unit) {
            sVector4 offset = psSub3(*position, unit->mPosition);
            f32 distance = psLengthSq3(&offset);
            if (!nearest || distance < best) {
                best = distance;
                nearest = unit;
            }
        }
    }
    return nearest;
}

// seat 0's unit's slot 202, false with none
bool cUnitCarrier::isRadioLineActive() {
    cUnit* unit = getSeat(0)->mpUnit;
    if (unit) {
        return unit->isRadioLineActive();
    }
    return false;
}

// the model goes back to the world under the army of the first passenger of another army than the model's
void cUnitCarrier::onAddToWorld() {
    int army = armyFromMask(getModel()->mShapeFlags);
    for (u32 i = 0; i < 10; i++) {
        sSeat* seat = getSeats()->getSeat(i);
        if (seat && seat->mpUnit && seat->mpUnit->mOwnerArmy != army) {
            unitSetArmy(this, seat->mpUnit->mOwnerArmy);
            worldPlaceModel(gWorld, mpModel, &mRight, !(mUnitFlags & 0x80));
        }
    }
}

// the passengers' models leave the world, then the unit's slot 291
void cUnitCarrier::onRemoveFromWorld() {
    cWorld* world;
    for (u32 i = 0; i < 10; i++) {
        cUnit* unit = getSeats()->getSeat(i)->mpUnit;
        if (unit) {
            world = gWorld;
            worldRemoveEntry(world, unit->getModel()->mWorldEntry);
        }
    }
    unitStopWeapons(this);
}

// the passengers' models follow the carrier's (their seat matrix), faded (half when a player commands it)
extern "C" void carrierPlacePassengers(cUnitCarrier* carrier, int fade, int alpha) {
    if (!(carrier->mFlags & 0x1000) && carrier->getSeats()->getPassengerCount()) {
        for (u32 i = 0; i < 10; i++) {
            sSeat* seat = carrier->getSeats()->getSeat(i);
            if (seat->mpUnit) {
                cMatrix4x4 matrix;
                if (carrier->getSeatMatrix(i, &matrix)) {
                    seat->mpUnit->adjustPlacement(&matrix);
                    if (fade) {
                        f32 strength = carrier->mCameraDistance;
                        if (carrier->mpPlayer) {
                            strength *= 0.5f;
                        }
                        seat->mpUnit->drawCarried(alpha, strength);
                    }
                }
            }
        }
    }
}

// a passenger is of the army
extern "C" bool carrierHasPassengerOfArmy(cUnitCarrier* carrier, int army) {
    if (carrier->getSeats()->getPassengerCount()) {
        for (u32 i = 0; i < 10; i++) {
            carrier->getSeat(i);
            if (carrier->getSeatUnit(i) && army == carrier->getSeatUnit(i)->mOwnerArmy) {
                return true;
            }
        }
    }
    return false;
}

// the seats that are neither automatic nor phantom
u32 cUnitCarrier::getSeatCount() {
    u32 count = 0;
    for (u32 i = 0; i < getCount(); i++) {
        sSeat* seat = &mSeatArray[i];
        if (!seatIsAutomatic(seat) && !seatIsPhantom(seat)) {
            count++;
        }
    }
    return count;
}

// the dead carrier comes back (at the spot when one is given) with its passengers; false when it cannot
extern "C" bool carrierRevive(cUnitCarrier* carrier, const sReviveSpot* spot, u32 count, cUnit** passengers) {
    if (unitCanRevive(carrier)) {
        cUnitRevivedMessage message;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*carrier), &message, cUnitRevivedMessage::typeId());
        if (objectIsLive(carrier)) {
            if (spot) {
                carrier->teleport(0, const_cast<sVector3*>(&spot->mPosition), spot->mHeading, 1);   // the spot is read-only; teleport takes sVector3*
                if (carrier->getMoveController()) {
                    carrier->getMoveController()->stop();
                }
            }
            cUnit* unit;
            for (u32 i = 0; i < count; i++) {
                unit = passengers[i];
                if (unit) {
                    unit->revive(0);
                    unit->boardCarrier(carrier, -1);
                    if (unit->mpScript) {
                        unit->mpScript->stop();
                    }
                }
            }
            if (carrier->isKindOf(&cAirVehicle::sClass)) {
                static_cast<cAirVehicle*>(static_cast<cUnit*>(carrier))->getAirController()->resetState();
            }
            if (gGame.mIsNetworkGame && !carrier->mRemote) {
                gGame.mpSession->mpMessages->sendCarrierRevive((cNetObject*)carrier, (const sNetVec4*)spot, count,
                                                             (cNetObject**)passengers);
            }
#if BUILD_VERSION >= BW2_EU
            carrier->mbRevivePending = false;
#endif
            return true;
        }
    }
    return false;
}

void cPassengerEnteredMessage::send(cMsgQueue* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId));
}

// the static initialiser: the seat enums, then the reflection data of cSeatBase, cUnitCarrierBase and
// cUnitCarrier
static cFlagsDescriptor sSeatFlags("eSeatFlags",
    cFlagValue("SEATFLAG_ACTIVE", 0x1) | cFlagValue("SEATFLAG_SOLDIER", 0x2) | cFlagValue("SEATFLAG_VEHICLE", 0x4)
    | cFlagValue("SEATFLAG_AUTOMATIC", 0x20) | cFlagValue("SEATFLAG_PHANTOM", 0x40)
    | cFlagValue("SEATFLAG_UNLOCKED", 0x80) | cFlagValue("SEATFLAG_NO_EXIT", 0x100));

static cEnumDescriptor sSeatDisplayType("eSeatDisplayType",
    cEnumValue("SEATDISPLAY_SOLDER_INVISIBLE", 0) | cEnumValue("SEATDISPLAY_SOLDER_HEADONLY", 1)
    | cEnumValue("SEATDISPLAY_SOLDER_TOSHOULDERS", 2) | cEnumValue("SEATDISPLAY_SOLDER_STANDING", 3)
    | cEnumValue("SEATDISPLAY_SOLDER_SITTING", 4));

// cSeatBase
cFxString cSeatBase::sClassName("cSeatBase");
cTypeList cSeatBase::sBaseTypes((cTypeLink(0)));
cClassDescriptor cSeatBase::sClass(cFxString("cSeatBase"), cFxString("cBase"), cSeatBase::create,
                                   &cSeatBase::sBaseTypes, 0);
static cPropertyGroup sSeatBaseGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cSeatBase::sClass);

REFLECT_REGISTRAR(cSeatBaseRegistrar, sSeatBaseRegistrar)

inline cSeatBaseRegistrar::cSeatBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cSeatBase, "sWeaponBase", WeaponType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cSeatBase, "sWeaponBase", PlayerWeaponType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cSeatBase, "sUInt32", SeatFlags, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cSeatBase, "eSeatDisplayType", DisplayType, 1, 4);
    REFLECT_PROPERTY(cSInt8PropertyDef, cSeatBase, "sInt8", MasterSeatIndex, 1, 1);
}

// cUnitCarrierBase
cFxString cUnitCarrierBase::sClassName("cUnitCarrierBase");
cTypeList cUnitCarrierBase::sBaseTypes(cTypeLink("cSeatBase") | cTypeLink("cCharacterBase"));
cClassDescriptor cUnitCarrierBase::sClass(cFxString("cUnitCarrierBase"), cFxString("cUnitBase"),
                                          cUnitCarrierBase::create, &cUnitCarrierBase::sBaseTypes, 0);
static cPropertyGroup sUnitCarrierBaseGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cUnitCarrierBase::sClass);

REFLECT_REGISTRAR(cUnitCarrierBaseRegistrar, sUnitCarrierBaseRegistrar)

inline cUnitCarrierBaseRegistrar::cUnitCarrierBaseRegistrar() {
    static cPropertyGroup sSeatData(cFxString("SeatData"), cFxStringBuf("Seats"), &cUnitCarrierBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cUnitCarrierBase, "cSeatBase", mSeatData, 10, 4);
    static cPropertyGroupEnd sSeatDataEnd;
    REFLECT_PROPERTY(cSUInt8PropertyDef, cUnitCarrierBase, "sUInt8", mCatchFireHealth, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cUnitCarrierBase, "sFloat", mBurnToDeathTime, 1, 4);
}

// cUnitCarrier
cFxString cUnitCarrier::sClassName("cUnitCarrier");
cTypeList cUnitCarrier::sBaseTypes((cTypeLink(0)));
cClassDescriptor cUnitCarrier::sClass(cFxString("cUnitCarrier"), cFxString("cUnit"), 0, &cUnitCarrier::sBaseTypes, 0);
static cPropertyGroup sUnitCarrierGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cUnitCarrier::sClass);
