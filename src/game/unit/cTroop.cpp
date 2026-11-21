// Troops: the type data sTroopBase and the unit cTroop (reflection, constructors, the type data accessors, the damage
// tables and the static initialiser).
#include "game/sTroopBase.h"
#include "game/cScriptManager.h"
#include "game/gNoObject.h"
#include "game/msgQueue.h"
#include "game/cTroop.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/ReflectBoilerplate.h"
#include "game/cVehicleNetState.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/cReflectionManager.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cFxString8PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cTypeLink.h"
#include "game/cMovingUnit.h"
#include "game/cUnitBase.h"
#include "game/net/cOrder.h"
#include "game/cAnimatedModel.h"
#include "game/sBounds.h"
#include "game/sSegment.h"
#include "game/kuju_ps.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/script_calls.h"
#include "game/cUnitNetSender.h"
#include "game/cUnit.h"

extern "C" {
void* unitGetActions(cUnit* unit);                         // the unit's actions (a cActionStack)
int unitFindCoverAgainst(cUnit* unit, const sVector4* position);
}
extern s32 gNoObject[2];                       // word 0 is the "no object" id

// the troop animation that raises each kind of capture point (cOccupyCapturePointOrder, cRemoteCharacterOrder)
u32 kCapturePointRaiseAnimations[8] = {0x26, 0x51, 0x26, 0x26, 0x26, 0x26, 0x26, 0x26};

extern "C" void unitStateFillMessage(cVehicleNetState* state, cNetSurfaceVehicleStateMessage* message) {
    message->mObjectId = state->mpOwner->mObjectId;
    message->mMode = unitIsActive(state->mpOwner) ? state->mValueKind : 3;
    switch (static_cast<int>(state->mValueKind)) {
    case 1: {
        cObjectHeader* header = cReflectionManager::get().findObject(*reinterpret_cast<const cObjectId*>(&state->mObjectId));
        cUnit* target = static_cast<cUnit*>(header ? static_cast<cReflect*>(header) : 0);
        if (target) {
            message->mTargetObjectId = target->mObjectId;
        } else {
            message->mTargetObjectId = 0xFF;
        }
        break;
    }
    case 2:
        message->mElevation = state->mFloatValue;
        message->mAimYaw = state->mAimYaw;
        break;
    case 0:                                     // no target
        break;
    }
    message->mHealthStep = unitGetHealthSteps(state->mpOwner, 15);
    message->mbFiredThisFrame = state->mbFiredThisFrame;
    stateFillMessageBytes(state, &message->mBytes);
    // a unit the map view skips, or one whose current action is 0x2F
    if ((state->mpOwner->mFlags2E8 & 3) == 1 || (static_cast<cActionStack*>(unitGetActions(state->mpOwner))->mpCurrent && static_cast<cActionStack*>(unitGetActions(state->mpOwner))->mpCurrent->getOrderType() == 0x2F)) {
        message->mbOnCarrier = 1;
    } else {
        message->mbOnCarrier = 0;
    }
    message->mSequence = state->mpOwner->mSpawnCounter;
}

extern "C" void unitStateSetFloat(cVehicleNetState* state, f32 value) {
    state->mAimYaw = value;
    state->mValueKind = 2;
    state->mObjectId = gNoObject[0];
}

// ---- sTroopBase ----

REFLECT_REGISTER_PROPERTY(sTroopBase)
REFLECT_SAVE(sTroopBase)

REFLECT_CREATE(sTroopBase)
REFLECT_ISKINDOF(sTroopBase, cCharacterBase)
REFLECT_RESOLVE(sTroopBase, cCharacterBase)
REFLECT_GET_CLASS(sTroopBase)
REFLECT_PROPERTIES(sTroopBase, cCharacterBase)

int sTroopBase::getPool() {
    return 0;
}

void sTroopBase::endCreate() {
}

void sTroopBase::onLevelLoaded() {
    cCharacterBase::onLevelLoaded();
    buoyancy = 0.25f;
}

sTroopBase::sTroopBase() {
    mfBlockedHorseImpactImpulseScale = 1.0f;
    mfCollisionSphereScale = 1.0f;
    mfCollisionSphereOffsetY = 0.0f;
    for (int i = 0; i < 10; i++) {
        mCoverDamageType[i] = 0;
        mCoverDamageFactor[i] = 1.0f;
    }
    mDefaultCoverDamageFactor = 0.0f;
}

// ---- cTroop ----

REFLECT_REGISTER_PROPERTY(cTroop)
REFLECT_SAVE(cTroop)
REFLECT_CREATE(cTroop)
REFLECT_ISKINDOF(cTroop, cCharacter)

REFLECT_RESOLVE(cTroop, cCharacter)
REFLECT_GET_CLASS(cTroop)
REFLECT_PROPERTIES(cTroop, cCharacter)

cTroop::cTroop()
    : mBase(0),
      mController(this) {
}

void cTroop::onLevelLoaded() {
    cCharacter::onLevelLoaded();
}

// the segment hits the unit: a box from the model's bounds, widened to +-0.35 in x and z (by the animation state, getAnimationStateMachine()->mState)
// the hit goes to the model's frame, then to the world; it also shortens the segment (mEnd)
bool cTroop::hitsSegment(const sSegment* __restrict segment, const void*, bool flag, sVector4* hit) {
    const sVector4& low = mpModel->mpResource->mMin;
    const sVector4& high = mpModel->mpResource->mMax;
    sBounds box;
    box.mMin.x = low.x;
    box.mMin.y = low.y;
    box.mMin.z = low.z;
    box.mMin.w = low.w;
    box.mMax.x = high.x;
    box.mMax.y = high.y;
    box.mMax.z = high.z;
    box.mMax.w = high.w;
    sVector4 local;
    f32 baseY;
    if (mCharacterFlags & 0x80000000) {
        sVector4Ret top = getHeadPosition();
        baseY = top.y;
    } else {
        baseY = 0.925f + mpModel->mWorldEntry[1];
    }
    switch (getAnimationStateMachine()->mState) {
    case 16:
    case 28:
    case 29:
        box.mMax.z = 0.35f;
        box.mMax.x = 0.35f;
        box.mMin.z = -0.35f;
        box.mMin.x = -0.35f;
        box.mMax.y = 0.25f + (baseY - mPosition.y);
        break;
    case 14:
        if (psLengthSq3(&mVelocity) < 0.25f) {
            box.mMax.z = 0.35f;
            box.mMax.x = 0.35f;
            box.mMin.z = -0.35f;
            box.mMin.x = -0.35f;
            box.mMax.y = 0.25f + (baseY - mPosition.y);
            break;
        }
        // fall through
    case 15:
    case 24: {
        box.mMax.z = box.mMax.y;
        box.mMin.z = box.mMin.y;
        box.mMax.x = 0.35f;
        box.mMin.x = -0.35f;
        box.mMax.y = 0.35f;
        box.mMin.y = -0.35f;
        break;
    }
    default:
        box.mMax.z = 0.35f;
        box.mMax.x = 0.35f;
        box.mMin.z = -0.35f;
        box.mMin.x = -0.35f;
        break;
    }
    if (boundsIntersectSegment(&box, segment, reinterpret_cast<const sMatrix*>(&mRight), &local)) {
        psXformDirInPlace(&local, &local, &mpModel->mpNode->mRight);
        psAddVec3(&local, &local, &mpModel->mpNode->mPosition);
        psCopyVec4(const_cast<sVector4*>(&segment->mEnd), &local);   // mEnd is written (cUnit.h declares const sSegment*)
        if (hit) {
            psCopyVec4(hit, &local);
        }
        return true;
    }
    return false;
}

cTroopAnimationStateMachine* cTroop::getAnimationStateMachine() {
    return &mAnimation;
}

int cTroop::getSpecialState() {
    return 0;
}

int cTroop::getTargetGroupType(cWorldObject* other) {
    if (unitFindCoverAgainst(this, &other->mPosition)) {
        return 26;
    }
    if (mFlags2E8 & 2) {
        return 27;
    }
    return cUnit::getGroupType();
}

const u32* cTroop::getDamageTypes(int cover) {
    if (cover) {
        return mBase->mCoverDamageType;
    }
    return mBase->mDamageType;
}

const f32* cTroop::getDamageFactors(int cover) {
    if (cover) {
        return mBase->mCoverDamageFactor;
    }
    return mBase->mDamageFactor;
}

f32 cTroop::getDefaultDamageFactor(int cover) {
    if (cover) {
        return mBase->mDefaultCoverDamageFactor;
    }
    return reinterpret_cast<sTroopBase*>(getTypeData())->mDefaultDamageFactor;
}

sUnitTypeData* cTroop::getTypeData() const {
    return reinterpret_cast<sUnitTypeData*>(mBase);
}

cTroop::~cTroop() {
}

int cTroop::getUpdateKey() {
    return 0x50000000;
}

int cTroop::getDrawKey() {
    return 0x50000000;
}

f32 cTroop::getCollisionSphereOffsetY() {
    return mBase->mfCollisionSphereOffsetY;
}

f32 cTroop::getCollisionSphereRadius() {
    return mpModel->mBoundingRadius * mBase->mfCollisionSphereScale;
}

f32 cTroop::getFollowDistance() {
    return 4.0f;
}

cTroopMovementController* cTroop::getTroopController() {
    return &mController;
}

cTroopMovementController* cTroop::getActiveTroopController() {
    return &mController;
}

cUnitSensor* cTroop::getMovementSensor() {
    return reinterpret_cast<cUnitSensor*>(&mController);
}

cUnitSensor* cTroop::getSteeringSensor() {
    return reinterpret_cast<cUnitSensor*>(&mController);
}

cUnitSensor* cTroop::getMoveController() {
    return reinterpret_cast<cUnitSensor*>(&mController);
}

cUnitSensor* cTroop::getNavigationController() {
    return reinterpret_cast<cUnitSensor*>(&mController);
}

cFxString8 cTroop::getName() {
    return mName;
}

cUnitBase* cTroop::getInfo() {
    return mBase;
}

int cTroop::getUnitSortKey() {
    return 0x20000000;
}

sTroopBase::~sTroopBase() {
}

// ---- static initialiser: sTroopBase's descriptor and properties, then cTroop's ----

#define DESCRIPTION(text) cFxStringBuf(text)

REFLECT_STATICS(sTroopBase, cCharacterBase, sTroopBase::create,
                cTypeLink("cTroopAnimationSet") | cTypeLink("cMeleeWeaponBase") | cTypeLink("cSimpleTequilaTaggedEffectBase")
                    | cTypeLink("cImpactTableTaggedEffectBase") | cTypeLink("cTroopVoiceManagerBase") | cTypeLink("cSprite")
                    | cTypeLink("sWeaponBase"))

REFLECT_REGISTRAR(sTroopBaseRegistrar, sSTroopBaseRegistrar)

inline sTroopBaseRegistrar::sTroopBaseRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mfBlockedHorseImpactImpulseScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mfCollisionSphereScale, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mfCollisionSphereOffsetY, 1, 4);

    static cPropertyGroup sNormal(cFxString("NormalControls"), DESCRIPTION("Normal Scroll Region Controls"),
                                  &sTroopBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mRevConCameraAngleUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sNormalEnd;

    static cPropertyGroup sAdvanced(cFxString("AdvancedControls"), DESCRIPTION("Advanced Scroll Region Controls"),
                                    &sTroopBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, sTroopBase, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedEnd;

    static cPropertyGroup sHealth(cFxString("Health_And_Damage"), DESCRIPTION("Collision and Health"),
                                  &sTroopBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, sTroopBase, "eDamageType", mCoverDamageType, 10, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mCoverDamageFactor, 10, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sTroopBase, "sFloat", mDefaultCoverDamageFactor, 1, 4);
    static cPropertyGroupEnd sHealthEnd;
}

REFLECT_STATICS(cTroop, cCharacter, cTroop::create,
                cTypeLink("sTroopBase") | cTypeLink("cCharacterBase") | cTypeLink("cDestroyableObject"))

REFLECT_REGISTRAR(cTroopRegistrar, sCTroopRegistrar)

inline cTroopRegistrar::cTroopRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cTroop, "cFxString8", mName, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cTroop, "sTroopBase", mBase, 1, 4);
}
