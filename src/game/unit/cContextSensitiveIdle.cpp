// The idle behaviours of the characters.
#include "game/cContextSensitiveIdle.h"
#include "game/cFollowerList.h"
#include "game/cContextSensitiveIdleList.h"
#include "game/ReflectObject.h"
#include "game/ReflectBoilerplate.h"
#include "game/cAnimationResource.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/sControlOrder.h"
#include "game/vec_ops.h"
#include "game/turn_rate.h"
#include "game/cMovingUnit.h"
#include "game/cGroundVehicleController.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cGroundVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/cSceneRenderer.h"
#include "game/sFlat.h"
#include "MSL/cmath"                      // std::fabs (float)
#include "game/net/sProbe.h"
#include "game/cWorld.h"
#include "game/cGroundVehicleNetState.h"
#include "game/net/cGame.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/cWorldFreeListSizeLoader.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObject.h"
#include "game/cTroop.h"
#include "game/cRunOverWarningMessage.h"
#include "game/cDestroyableObject.h"
#include "game/cAirVehicle.h"
#include "game/cSceneryCluster.h"
#include "game/cCamera.h"
#include "game/cCapturePoint.h"
#include "game/sVector2.h"
#include "game/ground_height_calls.h"
#include "game/sHeapArena.h"
#include "game/collision_box_calls.h"
#include "game/net/relation_calls.h"
#include "game/cPickup.h"
#include "game/scalar_ops.h"
#include "game/cWeapon.h"

extern "C" {
int recordTableAddAnimation(int model, cAnimationResource* anim, int arg, int flags);
// the pool slot's constructor cTroopVoiceMessageQueueItem(int) (cUnitCarrier), called on the slot as it is
}
extern int gCurrentMemoryFrame;

inline cTroopVoiceMessageQueueItemList::~cTroopVoiceMessageQueueItemList() {
    if (mpNodes) {
        deleteAll();
    }
}

// squared length of an xz vector, passed by value
inline f32 lengthSquaredXZ(sVectorXZ v) {
    return v.x * v.x + v.z * v.z;
}
inline f32 lengthSquaredXZ(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

// sVector4(x, y, z, w) through the out-of-line constructor, which returns the object it built; the shared sVector4
// header's constructor is inline, so the call is made by hand on the temporary
static inline sVector4* temporaryAddress(const sVector4& temporary) {
    return const_cast<sVector4*>(&temporary);
}

// ---- cContextSensitiveIdle, cContextSensitiveIdleList ----

REFLECT_REGISTER_PROPERTY(cContextSensitiveIdle)
REFLECT_SAVE(cContextSensitiveIdle)
REFLECT_CREATE(cContextSensitiveIdle)
REFLECT_ISKINDOF(cContextSensitiveIdle, cEntity)

REFLECT_RESOLVE(cContextSensitiveIdle, cEntity)
REFLECT_GET_CLASS(cContextSensitiveIdle)
REFLECT_PROPERTIES(cContextSensitiveIdle, cEntity)

REFLECT_REGISTER_PROPERTY(cContextSensitiveIdleList)
REFLECT_SAVE(cContextSensitiveIdleList)
REFLECT_CREATE(cContextSensitiveIdleList)
REFLECT_ISKINDOF(cContextSensitiveIdleList, cEntity)

REFLECT_RESOLVE(cContextSensitiveIdleList, cEntity)
REFLECT_GET_CLASS(cContextSensitiveIdleList)
REFLECT_PROPERTIES(cContextSensitiveIdleList, cEntity)

cContextSensitiveIdleList::cContextSensitiveIdleList() {
    mFirstIndex = 0;
    for (int i = 0; i < 64; i++) {
        mContextIdle[i] = 0;
    }
}

int cContextSensitiveIdleList::getPool() {
    return 0;
}

void cContextSensitiveIdleList::endCreate() {
}

void cContextSensitiveIdleList::onLevelLoaded() {
    mCount = 0;
    for (int i = 0; i < 64; i++) {
        if (mContextIdle[i]) {
            if (!mContextIdle[mCount]) {
                mContextIdle[mCount] = mContextIdle[i];
                mContextIdle[i] = 0;
            }
            mCount++;
        }
    }
}

void cContextSensitiveIdleList::apply(int model, int arg) {
    u32 i;
    int flags = gCurrentMemoryFrame;
    for (i = 0; i < mCount; i++) {
        cContextSensitiveIdle* idle = getIdle(i);
        if (idle) {
            recordTableAddAnimation(model, idle->mAnim, arg, flags);
        }
    }
}

cContextSensitiveIdle* cContextSensitiveIdleList::getIdle(u32 index) {
    return mContextIdle[index];
}

int cContextSensitiveIdleList::collect(const sIdleContext* context, cContextSensitiveIdle** idles, u32* indices,
                                       u32* count, u32 maxCount, f32 idleTime) {
    u32 i;
    int total = 0;
    for (i = 0; i < mCount; i++) {
        if (*count >= maxCount) {
            break;
        }
        cContextSensitiveIdle* idle = getIdle(i);
        if (idle && idle->matches(context, idleTime)) {
            idles[*count] = idle;
            indices[*count] = i + mFirstIndex;
            (*count)++;
            total += idle->mProbability;
        }
    }
    return total;
}

cContextSensitiveIdle::cContextSensitiveIdle() {
    mAnim = 0;
    mIncidentalModel = 0;
    mMinIdleTime = 1.0f;
    mMaxIdleTime = 0.0f;
    mProbability = 100;
    mMinHealthPercent = 0;
    mMaxHealthPercent = 100;
    mAllowedActionFlags = -1;
    for (int i = 0; i < 4; i++) {
        mSurfaceType[i] = -1;
    }
}

int cContextSensitiveIdle::getPool() {
    return 0;
}

void cContextSensitiveIdle::endCreate() {
}

bool cContextSensitiveIdle::matches(const sIdleContext* context, f32 idleTime) {
    if (idleTime >= mMinIdleTime && (idleTime <= mMaxIdleTime || mMaxIdleTime == 0.0f)
        && context->mHealthPercent >= mMinHealthPercent && context->mHealthPercent <= mMaxHealthPercent
        && ((context->mInWater == 1 && (mAllowedActionFlags & IDLE_INWATER))
            || (context->mInWater == 0 && (mAllowedActionFlags & IDLE_OUTOFWATER)))
        && (!context->mIsPow || (mAllowedActionFlags & IDLE_ACTIONPOW))) {
        for (int i = 0; i < 4; i++) {
            int surface = mSurfaceType[i];
            if (surface != -1 && surface != context->mSurfaceType) {
                return false;
            }
        }
        switch (context->mAction) {
        case 9:
        case 10:
            return (mAllowedActionFlags & IDLE_ACTIONFOLLOW) != 0;
        case 2:
        case 14:
        case 15:
            return (mAllowedActionFlags & IDLE_ACTIONGUARD) != 0;
        case 1:
            return (mAllowedActionFlags & IDLE_ACTIONWAIT) != 0;
        case 18:
        case 23:
            if (context->mpVehicle) {
                if (context->mSeat == 0) {
                    return (mAllowedActionFlags & IDLE_VEHICLEDRIVER) != 0;
                }
                if (context->mpVehicle->getSeat(context->mSeat)->mpData) {
                    return (mAllowedActionFlags & IDLE_VEHICLEGUNNER) != 0;
                }
                return (mAllowedActionFlags & IDLE_VEHICLEPASSENGER) != 0;
            }
            break;
        case 24:
            return (mAllowedActionFlags & IDLE_PLAYER) != 0;
        case 31:
        default:
            return false;
        }
    }
    return false;
}

cContextSensitiveIdleList::~cContextSensitiveIdleList() {
}

cContextSensitiveIdle::~cContextSensitiveIdle() {
}

// ---- static initialiser: the flags type, then each class's name, descriptor, group and properties ----

// cAnimationResource and cNodeHierarchyResource as the members' definitions.
inline cAnimationResource::cAnimationResource(const char* typeName, const char* name,
                                              void (*registerFn)(cPropertyDef*), int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define IDLE_FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sIdleActionStateFlags("eIdleActionStateFlags",
    IDLE_FLAG("IDLE_INWATER", IDLE_INWATER) | IDLE_FLAG("IDLE_OUTOFWATER", IDLE_OUTOFWATER)
    | IDLE_FLAG("IDLE_ACTIONWAIT", IDLE_ACTIONWAIT) | IDLE_FLAG("IDLE_ACTIONFOLLOW", IDLE_ACTIONFOLLOW)
    | IDLE_FLAG("IDLE_ACTIONGUARD", IDLE_ACTIONGUARD) | IDLE_FLAG("IDLE_ACTIONPOW", IDLE_ACTIONPOW)
    // the names as BW2 spells them ("VEHCILE")
    | IDLE_FLAG("IDLE_PLAYER", IDLE_PLAYER) | IDLE_FLAG("IDLE_VEHCILEDRIVER", IDLE_VEHICLEDRIVER)
    | IDLE_FLAG("IDLE_VEHCILEPASSENGER", IDLE_VEHICLEPASSENGER) | IDLE_FLAG("IDLE_VEHCILEGUNNER", IDLE_VEHICLEGUNNER));

REFLECT_STATICS(cContextSensitiveIdle, cEntity, cContextSensitiveIdle::create, cTypeLink(0))

REFLECT_REGISTRAR(cContextSensitiveIdleRegistrar, sContextSensitiveIdleRegistrar)

inline cContextSensitiveIdleRegistrar::cContextSensitiveIdleRegistrar() {
    REFLECT_PROPERTY(cAnimationResource, cContextSensitiveIdle, "cAnimation", mAnim, 1, 4);
    REFLECT_PROPERTY(cNodeHierarchyResource, cContextSensitiveIdle, "cNodeHierarchy", mIncidentalModel, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cContextSensitiveIdle, "eSurfaceType", mSurfaceType, 4, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cContextSensitiveIdle, "sFloat", mMinIdleTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cContextSensitiveIdle, "sFloat", mMaxIdleTime, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cContextSensitiveIdle, "sUInt8", mMinHealthPercent, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cContextSensitiveIdle, "sUInt8", mMaxHealthPercent, 1, 1);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cContextSensitiveIdle, "sUInt32", mAllowedActionFlags, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cContextSensitiveIdle, "sUInt8", mProbability, 1, 1);
}

REFLECT_STATICS(cContextSensitiveIdleList, cEntity, cContextSensitiveIdleList::create, cTypeLink("cContextSensitiveIdle"))

REFLECT_REGISTRAR(cContextSensitiveIdleListRegistrar, sContextSensitiveIdleListRegistrar)

inline cContextSensitiveIdleListRegistrar::cContextSensitiveIdleListRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cContextSensitiveIdleList, "cContextSensitiveIdle", mContextIdle, 64, 4);
}
