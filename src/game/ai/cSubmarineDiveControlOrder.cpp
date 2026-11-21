// cSubmarineDiveControlOrder: a submarine's dive / surface order (the sibling of cSubmarineDiveOrder), and the static initialiser that registers its one message handler.
#include "game/net/cSubmarineDiveControlOrder.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cSoundBase.h"
#include "game/cEffectManager.h"
#include "game/sVector4.h"
#include "game/msl_math_calls.h"
#include "game/net/cSubmarineDiveMessage.h"

extern "C" {

f32 objectQueryGroundHeight(cOrderUnit* unit);                       // cWorldObject
void effectHandleSetOrientation(cHandleBase* handle, const sVector4* rotationRows);
void effectHandleSetPositionXyz(cHandleBase* handle, const sVector4* position);

}

// the clamp to [0, 1] as two selects
static inline f32 clampIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d >= 0.0f) {
        hi = x;
    }
    d = hi - lo;
    if (d < 0.0f) {
        hi = lo;
    }
    return hi;
}

// the type id of the message class (the statics live with the message senders)
extern s8 gSubmarineDiveMessageTypeIdGuard;
extern s32 gSubmarineDiveMessageTypeId;

template <class M>
s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cSubmarineDiveMessage>() { return getMsgTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId); }

// the base's destructor is empty: the derived destructor calls the order base's directly
inline cSurfaceVehicleControlOrder::~cSurfaceVehicleControlOrder() {}

bool cSubmarineDiveControlOrder::onSubmarineDiveMessage(cSubmarineDiveMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cSubmarineDiveControlOrder::cSubmarineDiveControlOrder(cOrderUnit* owner, u8 dive) : cSurfaceVehicleControlOrder(owner, 5), mDiving(dive) {
    mStarted = 0;
    f32 submerged = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner))->mSubmerged;
    mAngle = 3.1415927f * submerged;
}

// the base controller runs first when the unit has one; then as cSubmarineDiveOrder::update with this class's effect
bool cSubmarineDiveControlOrder::update(f32 time) {
    if (mpOwner->mpController) {
        cSurfaceVehicleControlOrder::update(time);
    }
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    f32 step = 3.1415927f;
    f32 diveTime = submarine->mBase->mDiveTime;
    if (diveTime >= 0.0f) {
        step *= time / diveTime;
    }
    if (mDiving) {
        if (waterVehicleCanDive(submarine)) {
            updateEffect();
            mAngle += step;
            f32 c = (f32)cos(mAngle);
            f32 t = -0.5f * c + 0.5f;
            f32 submerged = clampIf(t, 0.0f, 1.0f);
            submarine->mSubmerged = submerged;
            submarine->mDiveFlag = 1;
            if (submerged >= 0.99f) {
                return true;
            }
        } else {
            mDiving = 0;
        }
    } else {
        if (waterVehicleCanSurface(submarine)) {
            updateEffect();
            mAngle -= step;
            f32 c = (f32)cos(mAngle);
            f32 t = -0.5f * c + 0.5f;
            f32 submerged = clampIf(t, 0.0f, 1.0f);
            submarine->mSubmerged = submerged;
            submarine->mDiveFlag = 0;
            if (submerged <= 0.001f) {
                return true;
            }
        } else {
            mDiving = 1;
        }
    }
    return false;
}

// starts the one-shot effect and sounds once, then fades the effect with the depth and moves it with the unit
void cSubmarineDiveControlOrder::updateEffect() {
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    if (!mStarted) {
        if (mDiving) {
            if (submarine->mBase->mpOneShotDivingEffect) {
                gEffectManager->start((const cEffectDef*)submarine->mBase->mpOneShotDivingEffect, &mHandle, 0, 0, 0);
            }
            cSoundBase* diving = submarine->mBase->mpDivingSound;
            if (diving && !diving->mHasLoop) {
                soundPlayWithDefaultTag(diving, 0, &mpOwner->mPosition, 0, 0, 0, 0);
            }
        } else {
            if (submarine->mBase->mpOneShotSurfacingEffect) {
                gEffectManager->start((const cEffectDef*)submarine->mBase->mpOneShotSurfacingEffect, &mHandle, 0, 0, 0);
            }
            cSoundBase* surfacing = submarine->mBase->mpSurfacingSound;
            if (surfacing && !surfacing->mHasLoop) {
                soundPlayWithDefaultTag(surfacing, 0, &mpOwner->mPosition, 0, 0, 0, 0);
            }
            cSoundBase* alarm = submarine->mBase->mpSurfacingAlarm;
            if (alarm && !alarm->mHasLoop) {
                soundPlayWithDefaultTag(alarm, 0, &mpOwner->mPosition, 0, 0, 0, 0);
            }
        }
        mStarted = 1;
    }
    f32 submerged = submarine->mSubmerged;
    mHandle.setIntensity(0, 100.0f * (f32)sin(3.1415927f * submerged));
    effectHandleSetOrientation(&mHandle, &mpOwner->mRight);
    sVector4 position = mpOwner->mPosition;
    position.y = objectQueryGroundHeight(mpOwner) + 0.25f;
    effectHandleSetPositionXyz(&mHandle, &position);
}

cSubmarineDiveControlOrder::~cSubmarineDiveControlOrder() {}

// the static initialiser
cMsgClassId gSubmarineDiveControlOrderMsgClassId(&gSurfaceVehicleControlOrderMsgClassId);
static cMsgNode<cSubmarineDiveControlOrder, cSubmarineDiveMessage> sSubmarineDiveMessageNode(gSubmarineDiveControlOrderMsgClassId, &cSubmarineDiveControlOrder::onSubmarineDiveMessage);

