// The animated joints cAnimJoint and their pools "Anim Joints" / "FW Anim Joints"; cJoint is game/anim/cJoint.cpp.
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
#include "game/cAnimationStretchBlend.h"
#include "game/video.h"
#include "game/drawState.h"
#include "game/fxMath.h"
#include "game/cModelInstance.h"

extern sGraphicsState gGraphicsState;

extern cViewer* gCurrentView;                  // the current view

extern u8* gTargetPassVertices;                            // 0x40 vertex blocks of 0xC30 bytes

extern u32 gTargetPassDisplayListSize;                            // size of the display list

extern void* gTargetPassDisplayList;                          // the display list

extern u32 gRenderTargetTexture;

extern cViewer* gTargetPassView;

extern cViewer* gTargetPassSavedView;

extern u8 gJointViewPlaneTest;

extern const sVec2 kVec2Zero;
// What the definition holds per animation (sContactInfo::mpTracks): the keys of one track.
struct sPoseTrack {
  sPoseKey* mpKeys;
};

// a value read again through a reference
template <class T> static inline T valueOf(const T& value) { return value; }

extern cFreelist* gJointFreelists[4];                  // cJoint.cpp
extern u32 gAnimJointIdCounter;
extern u32 gJointIdCounter;

// ---- the animated joints (freelists "Anim Joints", 0x1C0 bytes, and "FW Anim Joints", 0xA0 bytes) ----

void* cAnimJoint::operator new(unsigned long) {
    return freelistTake(gJointFreelists[1], 0);
}

void cAnimJoint::operator delete(void* joint) {
    freelistRelease(gJointFreelists[1], joint);
}

cAnimJoint::cAnimJoint(sContactInfo* def) : cJoint(def) {
    mJointType = 1;
    mFlags = 0;
}

cAnimJoint::cAnimJoint(cJoint& other) : cJoint(other) {
    mJointType = 1;
    mFlags = 0;
}

cAnimJoint::~cAnimJoint() {}

extern "C" int animJointCreateFreelist(u32 count) {
    gJointIdCounter = 0;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x1C0, count, 1, "Anim Joints", 10);
    }
    gJointFreelists[1] = pool;
    if (pool) {
        return 1;
    }
    return 0;
}

extern "C" void animJointDeleteCallback(cAnimJoint* joint) {
    delete joint;
}

extern "C" void animJointDestroyFreelist() {
    if (gJointFreelists[1]) {
        freelistForEach(gJointFreelists[1], (cFreelistVisitor)animJointDeleteCallback, 0);
        freelistDestroy(gJointFreelists[1], 1);
        gJointFreelists[1] = 0;
    }
}

static inline f32 clampUnit(f32 value, f32 low, f32 high) {
    value = value > high ? high : value;
    value = value < low ? low : value;
    return value;
}

// the clamp is unitClamp
extern "C" void animJointInterpolateKeys(cAnimJoint* joint, f32 time) {
    f32 fraction = joint->mPartA.mTimes[1];
    f32 before = joint->mPartA.mTimes[0];
    if (fraction != before) {
        fraction = (time - before) / (fraction - before);
    }
    fraction = unitClamp(fraction);
    u32 flags = joint->mPartA.mpKeys[1]->mFlags & joint->mPartA.mKeyMask;
    switch (flags & 5) {
    case 1:
    case 4:
    case 5:
        quaternionInterpEvaluate(&joint->mPartA.mRotation, reinterpret_cast<sQuatInterp*>(joint->mPartA.mInterp), fraction);
        joint->mRotationX = joint->mPartA.mRotation.x;
        joint->mRotationY = joint->mPartA.mRotation.y;
        joint->mRotationZ = joint->mPartA.mRotation.z;
        joint->mRotationW = joint->mPartA.mRotation.w;
        break;
    }
    switch (flags & 0xA) {
    case 2:
    case 8:
    case 0xA: {
        const sPoseKey* low = joint->mPartA.mpKeys[0];
        const sPoseKey* high = joint->mPartA.mpKeys[1];
        psLerp3XyFirst(&joint->mPartA.mPosition, &low->mPosition, &high->mPosition, fraction);
        psCopyVec4(&joint->mLocalPosition, &joint->mPartA.mPosition);
        break;
    }
    }
}

extern "C" void animJointSeekTime(cAnimJoint* joint, f32 time, f32 offset) {
    sContactInfo* info = joint->mpInfo;
    if (info && (info->mAnimFlags & 4) && joint->mPartA.mpKeys[0] && joint->mPartA.mpKeys[1]) {
        int moved = 0;
        if (time < joint->mPartA.mTimes[1]) {
            if (time < joint->mPartA.mTimes[0]) {
                moved = 1;
                while (time < joint->mPartA.mTimes[0]) {
                    joint->mPartA.mpKeys[0] = joint->mPartA.mpKeys[0] - 1;
                    if (joint->mPartA.mpKeys[0]) {
                        joint->mPartA.mpKeys[0] = 0;
                    }
                    joint->mPartA.mTimes[0] = joint->mPartA.mpKeys[0]->mTime - offset;
                    if (joint->mPartA.mpKeys[1] == &joint->mPartA.mKey) {
                        joint->mPartA.mpKeys[1] = joint->mPartA.mpNextKey;
                        joint->mPartA.mpNextKey = 0;
                    } else {
                        joint->mPartA.mpKeys[1] = joint->mPartA.mpKeys[1] - 1;
                    }
                    joint->mPartA.mTimes[1] = joint->mPartA.mpKeys[1]->mTime - offset;
                }
            }
        } else if (time > joint->mPartA.mTimes[1]) {
            moved = 1;
            while (time > joint->mPartA.mTimes[1]) {
                joint->mPartA.mpKeys[0] = joint->mPartA.mpKeys[1];
                joint->mPartA.mTimes[0] = joint->mPartA.mpKeys[1]->mTime + offset;
                if (joint->mPartA.mpKeys[1] == &joint->mPartA.mKey) {
                    joint->mPartA.mpKeys[1] = joint->mPartA.mpNextKey;
                    joint->mPartA.mpNextKey = 0;
                } else {
                    joint->mPartA.mpKeys[1] = joint->mPartA.mpKeys[1] + 1;
                }
                joint->mPartA.mTimes[1] = joint->mPartA.mpKeys[1]->mTime + offset;
            }
        }
        if (moved) {
            if (joint->mPartA.mpKeys[0]->mFlags & 5) {
                quaternionInterpInit(&joint->mPartA.mpKeys[0]->mRotation, &joint->mPartA.mpKeys[1]->mRotation, reinterpret_cast<sQuatInterp*>(joint->mPartA.mInterp));
            }
        }
        animJointInterpolateKeys(joint, time);
    }
}

// The key that holds the joint's present pose in front of a track's first key (its time is where the track is entered).
static inline void holdPose(sJointPartA& part, const sPoseTrack* track, f32 time) {
    part.mRest.mFlags = track->mpKeys->mFlags;
    part.mRest.mTrackFlags = track->mpKeys->mTrackFlags;
    part.mRest.mTime = time;
    part.mRest.mRotation.x = part.mRotation.x;
    part.mRest.mRotation.y = part.mRotation.y;
    part.mRest.mRotation.z = part.mRotation.z;
    part.mRest.mRotation.w = part.mRotation.w;
    psCopyVec4(&part.mRest.mPosition, &part.mPosition);
    part.mpKeys[0] = &part.mRest;
}

// The rotations of the two held keys are interpolated when the first key has a rotation.
static inline void startRotation(sJointPartA& part) {
    switch (part.mpKeys[0]->mFlags & 5) {
    case 1:
    case 4:
        quaternionInterpInit(&part.mpKeys[0]->mRotation, &part.mpKeys[1]->mRotation, reinterpret_cast<sQuatInterp*>(part.mInterp));
        break;
    case 5:
        break;
    }
}

extern "C" void animJointStartTrack(cJoint* base, int index, f32 start, f32 time, f32 span) {
    cAnimJoint* joint = static_cast<cAnimJoint*>(base);
    sJointPartA& part = joint->mPartA;
    memset(part.mpKeys, 0, 8);
    memset(part.mTimes, 0, 8);
    sContactInfo* info = joint->mpInfo;
    if (index < info->mTrackCount) {
        sPoseTrack* track = info->mpTracks[(u16)index];
        if (track) {
            holdPose(part, track, time - span);
            if (time == 0.0f) {
                part.mpKeys[1] = track->mpKeys;
            } else {
                sPoseKey* before = valueOf(track->mpKeys);
                sPoseKey* after = track->mpKeys + 1;
                while (after->mTime < time && !(after->mTrackFlags & 0x80000000)) {
                    before++;
                    after++;
                }
                if (after->mTime == time) {
                    part.mpKeys[1] = after;
                } else {
                    sQuatInterp interp;
                    part.mKey.mFlags = track->mpKeys->mFlags;
                    part.mKey.mTrackFlags = track->mpKeys->mTrackFlags;
                    part.mKey.mTime = time;
                    quaternionInterpInit(&before->mRotation, &after->mRotation, &interp);
                    f32 fraction = (time - before->mTime) / (after->mTime - before->mTime);
                    fraction = clampByOd(fraction, 0.0f, 1.0f);
                    quaternionInterpEvaluate(&part.mKey.mRotation, &interp, fraction);
                    psLerp3XyFirst(&part.mKey.mPosition, &before->mPosition, &after->mPosition, fraction);
                    part.mpNextKey = after;
                    part.mpKeys[1] = &part.mKey;
                }
            }
            part.mTimes[0] = start;
            part.mTimes[1] = start + span;
            startRotation(part);
            animJointInterpolateKeys(joint, start);
        }
    }
}

extern "C" void animJointStartModelTrack(cJoint* base, cAnimatedModel* __restrict model) {
    sJointPartA& part = static_cast<cAnimJoint*>(base)->mPartA;
    memset(part.mpKeys, 0, 8);
    memset(part.mTimes, 0, 8);
    sContactInfo* info = base->mpInfo;
    int index = model->mQueuedAnimIndex;
    if (index < info->mTrackCount) {
        sPoseTrack* track = info->mpTracks[(u16)index];
        if (track) {
            holdPose(part, track, -model->mBlendTime);
            part.mpKeys[1] = track->mpKeys;
            part.mTimes[0] = model->mWindowEnd;
            part.mTimes[1] = model->mQueuedWindowStart;
            startRotation(part);
            f32 offset = model->mClipOffset;
            animJointSeekTime(static_cast<cAnimJoint*>(base), model->mAnimTime, offset);
        }
    }
}

// without a blend time the track is played from its first two keys
extern "C" void animJointStartCurrentModelTrack(cJoint* base, cAnimatedModel* __restrict model) {
    f32 first;
    f32 limit;
    f32 overshoot;
    sJointPartA& part = static_cast<cAnimJoint*>(base)->mPartA;
    memset(part.mpKeys, 0, 8);
    memset(part.mTimes, 0, 8);
    sContactInfo* info = base->mpInfo;
    int index = model->mAnimationState;
    if (index < info->mTrackCount) {
        sPoseTrack* track = info->mpTracks[(u16)index];
        if (track) {
            f32 blend = model->mBlendTime;
            if (blend == 0.0f) {
                part.mpKeys[0] = track->mpKeys;
                part.mpKeys[1] = track->mpKeys + 1;
            } else {
                holdPose(part, track, -blend);
                part.mpKeys[1] = track->mpKeys;
            }
            f32 offset = model->mClipOffset;
            first = part.mpKeys[0]->mTime + offset;
            part.mTimes[0] = first;
            limit = model->mAnimTime;
            overshoot = first - limit;
            f32 clipped = overshoot >= 0.0f ? limit : first;
            f32 second = part.mpKeys[1]->mTime + offset;
            part.mTimes[0] = clipped;
            part.mTimes[1] = second;
            startRotation(part);
            animJointSeekTime(static_cast<cAnimJoint*>(base), model->mAnimTime, valueOf(model->mClipOffset));
        }
    }
}

sJointPartA::sJointPartA() {
    memset(mpKeys, 0, 8);
    memset(mTimes, 0, 8);
    mKeyMask = 15;
    mpNextKey = 0;
}

sJointPartA::~sJointPartA() {}

sJointPartB::sJointPartB() {
    memset(mKeyIndices, 0, 8);
    memset(mKeyCounts, 0, 8);
}

sJointPartB::~sJointPartB() {}

extern sVector4 gZeroVector4;
