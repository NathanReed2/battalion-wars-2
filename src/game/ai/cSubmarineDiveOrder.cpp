// cSubmarineDiveOrder: a submarine's dive / surface behaviour and the static initialiser that registers its one message handler.
#include "game/net/cSubmarineDiveOrder.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cSoundBase.h"
#include "game/cEffectManager.h"
#include "game/sVector4.h"
#include "game/msl_math_calls.h"
#include "game/cWaterVehicleSounds.h"
#include "game/vec_ops.h"
#include "game/cHandleBaseSetters.h"

extern "C" {
f32 objectQueryGroundHeight(cOrderUnit* unit);                           // cWorldObject: ground height under the unit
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

bool cSubmarineDiveOrder::onSubmarineDiveMessage(cSubmarineDiveMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cSubmarineDiveOrder::cSubmarineDiveOrder(cOrderUnit* owner, u8 dive) : cOrder(owner, 5, 0), mDiving(dive) {
    mStarted = 0;
    f32 submerged = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner))->mSubmerged;
    mAngle = 3.1415927f * submerged;
}

bool cSubmarineDiveOrder::update(f32 time) {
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
            f32 x = -0.5f * c + 0.5f;
            f32 submerged = clampByOd(x, 0.0f, 1.0f);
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
            f32 x = -0.5f * c + 0.5f;
            f32 submerged = clampByOd(x, 0.0f, 1.0f);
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

void cSubmarineDiveOrder::updateEffect() {
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    if (!mStarted) {
        if (mDiving) {
            if (submarine->mBase->mpOneShotDivingEffect) {
                gEffectManager->start((const cEffectDef*)submarine->mBase->mpOneShotDivingEffect, &mHandle, 0, 0, 0);
            }
            cSoundBase* diving = submarine->mBase->mpDivingSound;
            if (diving && !diving->mHasLoop) {
                soundPlay(diving, 'ACT0', 0, &mpOwner->mPosition, 0, 0, 0, 1);
            }
        } else {
            if (submarine->mBase->mpOneShotSurfacingEffect) {
                gEffectManager->start((const cEffectDef*)submarine->mBase->mpOneShotSurfacingEffect, &mHandle, 0, 0, 0);
            }
            cSoundBase* surfacing = submarine->mBase->mpSurfacingSound;
            if (surfacing && !surfacing->mHasLoop) {
                soundPlay(surfacing, 'ACT1', 0, &mpOwner->mPosition, 0, 0, 0, 1);
            }
            cSoundBase* alarm = submarine->mBase->mpSurfacingAlarm;
            if (alarm && !alarm->mHasLoop) {
                soundPlay(alarm, 'ACT2', 0, &mpOwner->mPosition, 0, 0, 0, 1);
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

int cSubmarineDiveOrder::getLinkGroup() {
    return 1;
}

int cSubmarineDiveOrder::getOrderType() const {
    return 31;
}

void* cSubmarineDiveOrder::getClassId() {
    return &gSubmarineDiveOrderMsgClassId;
}

cSubmarineDiveOrder::~cSubmarineDiveOrder() {}

// the static initialiser registers the one handler
cMsgClassId gSubmarineDiveOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cSubmarineDiveOrder, cSubmarineDiveMessage> sSubmarineDiveMessageNode(gSubmarineDiveOrderMsgClassId, &cSubmarineDiveOrder::onSubmarineDiveMessage);
