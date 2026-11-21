// cAnimationStretchBlend's pool, the key sets and key times, and the scene lights.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimChannel.h"
#include "game/sLight.h"
#include "game/skinning_calls.h"
#include "game/msl_math_calls.h"
#include "game/net/libc.h"
#include "game/sprite_calls.h"
#include "game/texture_layer_calls.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cRenderTarget.h"
#include "game/cFrustum.h"
#include "game/cTextureRenderTarget.h"
#include "game/cTextureCopy.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/tree_walks.h"
#include "game/cPolynode.h"
#include "game/cSkydome.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cJoint.h"
#include "game/cCollisionMesh.h"
#include "game/sDrawFlags.h"
#include "game/cAnimatedModel.h"
#include "game/sPointLight.h"
#include "game/sVector4.h"
#include "game/cCompoundFileLoader.h"
#include "game/gx_fifo.h"
#include "game/sLockedCache.h"
#include "game/sprite_unit_calls.h"
#include "revolution/OS.h"
#include "game/net/sVec2.h"
#include "game/sQuatInterp.h"
#include "game/cBucketSortQueue.h"
#include "game/sHeapArena.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sKeyTrack.h"
#include "game/cAnimJoint.h"
#include "game/cBlendNode.h"
#include "game/cAnimationStretchBlend.h"
#include "game/cModelInstance.h"

extern "C" {
void PSMTXMultVecSR(const void* matrix, const void* source, void* destination);
}

extern cViewer* gCurrentView;                  // the current view

// A key of the table: its time and its value.
struct sKeyPair {
  f32 mTime;
  u32 mValue;
};

// the step is stretched
void cAnimationStretchBlend::advancePhase(f32 delta) {
    cBlendAnimation::advancePhase(delta * mStretch);
}

extern "C" void animationStretchBlendInit(cAnimationStretchBlend* node, f32 duration, f32 phase, f32 maxTime, f32 stretch, int animId, u32 flags) {
    node->mStretch = stretch;
    blendAnimationInit(node, animId, duration, phase, maxTime, flags);
}

// ---- cAnimationStretchBlend: the pool of its nodes (0x28 bytes each) ----

u32 gAnimationStretchBlendPoolSize;

cFreelist* gAnimationStretchBlendPool;

u32 gAnimationStretchBlendInUse[2];                                // [0]: nodes in use

extern "C" void animationStretchBlendCreateFreelist(u32 count) {
    gAnimationStretchBlendPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x28, count, gCurrentMemoryFrame, "cAnimationStretchBlend", 10);
    }
    gAnimationStretchBlendPool = pool;
}

extern "C" void animationStretchBlendDestroyFreelist() {
    gAnimationStretchBlendPoolSize = 0;
    if (gAnimationStretchBlendPool) {
        freelistDestroy(gAnimationStretchBlendPool, 1);
        gAnimationStretchBlendPool = 0;
    }
}

void* cAnimationStretchBlend::operator new(unsigned long) {
    void* node = freelistTake(gAnimationStretchBlendPool, 0);
    if (node) {
        gAnimationStretchBlendInUse[0]++;
        return node;
    }
    return 0;
}

void cAnimationStretchBlend::operator delete(void* node) {
    gAnimationStretchBlendInUse[0]--;
    freelistRelease(gAnimationStretchBlendPool, node);
}

cAnimationStretchBlend::~cAnimationStretchBlend() {}

extern "C" sKeyTimes* keySetCreateFromData(const u8* __restrict source) {
    sKeyTimes* copy = new sKeyTimes;
    copy->mPeriod = *(const f32*)(source + 4);
    copy->mCount = *(const u32*)(source + 8);
    copy->mpKeys = (f32*)(source + 0xC);
    return copy;
}

extern "C" void keyTimesFindFirstAfter(sKeyTimes* keys, u32* index, f32 time) {
    u32 count = keys->mCount;
    for (u32 i = 0; i < count; i++) {
        if (keys->mpKeys[i * 2] > time) {
            *index = i;
            return;
        }
    }
    *index = count;
}

// the callback of keyTimesAdvanceTime gets the owner, its data and the key's value
typedef void (*KeyCallback)(void* owner, void* data, u32 value);

extern "C" void keyTimesAdvanceTime(sKeyTimes* keys, int loop, u8* pending, u32* index, f32* time, KeyCallback callback, void* data, void* owner, f32 delta) {
    if (*pending) {
        *index = *index + 1;
    }
    *time = *time + delta;
    u32 i;
    u32 j;
    const sKeyPair* key;
    u32 wraps = (u32)(*time / keys->mPeriod);
    *time = *time - (f32)wraps * keys->mPeriod;
    if (wraps != 0 && loop == 0) {
        wraps = 0;
        *time = keys->mPeriod;
    }
    if (*index == keys->mCount && wraps != 0 && loop != 0) {
        wraps--;
        *index = 0;
    }
    for (i = 0; i < wraps; i++) {
        for (j = *index; j < keys->mCount; j++) {
            key = (const sKeyPair*)keys->mpKeys + j;
            if (callback) {
                callback(owner, data, key->mValue);
            }
        }
        *index = 0;
    }
    while (*index != keys->mCount && ((const sKeyPair*)keys->mpKeys)[*index].mTime < *time) {
        if (callback) {
            callback(owner, data, ((const sKeyPair*)keys->mpKeys)[*index].mValue);
        }
        *index = *index + 1;
    }
    *pending = 0;
}

sKeyTimes::sKeyTimes() {
    memset(this, 0, sizeof(*this));
}

// only the lights' __sinit and array destructor take it
sLight::~sLight() {}

extern "C" void lightMarkPositionDirty(sLight* light) {
    light->mFlags |= 2;
}

extern "C" void lightCalcViewDirection(sLight* light, f32* out) {
    out[0] = light->mDirection[0];
    out[1] = light->mDirection[1];
    out[2] = light->mDirection[2];
    out[3] = 1.0f;
    PSMTXMultVecSR((const u8*)gCurrentView + 0x200, out, out);
}

extern "C" void lightLoadToGX(sLight* light, int index) {
    if (light->mFlags & 1) {
        GXColor colour = light->mColour;
        psScaleColourRgb(&colour, 2.0f);
        GXInitLightColor(&light->mObject, colour);
        light->mFlags &= ~1;
    }
    if ((light->mFlags & 2) && gCurrentView) {
        Vec position;
        position.x = 12345.0f * -light->mDirection[0];
        position.y = 12345.0f * -light->mDirection[1];
        position.z = 12345.0f * -light->mDirection[2];
        PSMTXMultVec(gCurrentView->mViewMatrix, &position, &position);
        GXInitLightPos(&light->mObject, position.x, position.y, position.z);
        light->mFlags &= ~2;
    }
    GXLoadLightObjImm(&light->mObject, (GXLightID)(1 << index));
}

extern "C" void lightInitUnattenuated(sLight* light) {
    GXInitLightAttn(&light->mObject, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    GXInitLightPos(&light->mObject, 0.0f, 0.0f, 0.0f);
    GXInitLightColor(&light->mObject, light->mColour);
}
