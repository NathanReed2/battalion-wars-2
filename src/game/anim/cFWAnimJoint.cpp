// The "FW Anim Joints" pool and the joint tree's poses from the model's clips.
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
#include "game/scalar_ops.h"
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
#include "game/fxMath.h"
#include "game/cModelInstance.h"
#include "game/cFWAnimJoint.h"

// defined in the other animation files
extern cFreelist* gJointFreelists[4];
extern u32 gJointIdCounter;
extern u32 gAnimJointIdCounter;

extern cViewer* gCurrentView;                  // the current view

// a value read again through a reference
template <class T> static inline T valueOf(const T& value) { return value; }

extern "C" {
int animJointPoseFromClip(sModelAnim* anim, u32 id, int a, f32 t, u32 first, u8* blockA, u8* blockB);
}

void* cFWAnimJoint::operator new(unsigned long) {
    return freelistTake(gJointFreelists[2], 0);
}

void cFWAnimJoint::operator delete(void* joint) {
    freelistRelease(gJointFreelists[2], joint);
}

cFWAnimJoint::cFWAnimJoint(sContactInfo* def) : cJoint(def) {
    mJointType = 2;
    mFlags = 0;
    mId = gAnimJointIdCounter;
    gAnimJointIdCounter++;
    mKind = def->mKind;
    mUserWord = 0;
    mpBlockA = def->mBlockA;
    mpBlockB = (u8*)&def->mOffset;
}

cFWAnimJoint::cFWAnimJoint(cJoint& other) : cJoint(other) {
    mJointType = 2;
    mFlags = 0;
    mId = 0;
    mUserWord = 0;
}

cFWAnimJoint::~cFWAnimJoint() {}

extern "C" int fwAnimJointCreateFreelist(u32 count) {
    gJointIdCounter = 0;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0xA0, count, 1, "FW Anim Joints", 10);
    }
    gJointFreelists[2] = pool;
    if (pool) {
        return 1;
    }
    return 0;
}

extern "C" void fwAnimJointDeleteCallback(cFWAnimJoint* joint) {
    delete joint;
}

extern "C" void fwAnimJointDestroyFreelist() {
    if (gJointFreelists[2]) {
        freelistForEach(gJointFreelists[2], (cFreelistVisitor)fwAnimJointDeleteCallback, 0);
        freelistDestroy(gJointFreelists[2], 1);
        gJointFreelists[2] = 0;
    }
}

extern "C" void fwAnimJointPoseFromCurrentClip(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelAnim* anim = model->getModelAnim();
    if (model->mAnimationState < anim->mpPose->mClipIndices) {
        f32 b = model->mClipOffset;
        f32 a = model->mAnimTime;
        f32 t = a - b;
        animJointPoseFromClip(anim, joint->mId, model->mAnimationState, t >= 0.0f ? t : 0.0f, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
    }
}

extern "C" sModelAnim* animatedModelGetAnim(cAnimatedModel* model) {
    return model->mpAnim;
}

extern "C" void fwAnimJointPoseFromModelClip(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelPose* pose = model->mpPose;
    sModelAnim* anim = model->getModelAnim();
    animJointPoseFromClip(anim, joint->mId, pose->mClipIndices, pose->mClipTimes, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
}

extern "C" void fwAnimJointPoseBlendModelTwoClips(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelPose* pose = model->mpPose;
    sModelAnim* anim = model->getModelAnim();
    animJointPoseBlendTwoClips(anim, joint->mId, pose->mClipIndices, pose->mSecondClipIndex, pose->mClipTimes, pose->mSecondClipTime, pose->mClipWeights, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
}

extern "C" void fwAnimJointPoseBlendModelClips(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelPose* pose = model->mpPose;
    sModelAnim* anim = model->getModelAnim();
    animJointPoseBlendClips(anim, joint->mId, pose->mType, &pose->mClipIndices, &pose->mClipTimes, &pose->mClipWeights, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
}

extern "C" void fwAnimJointPoseBlendModelTwoClipsKeepFirst(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelPose* pose = model->mpPose;
    sModelAnim* anim = model->getModelAnim();
    animJointPoseBlendTwoClipsKeepFirst(anim, joint->mId, pose->mClipIndices, pose->mSecondClipIndex, pose->mClipTimes, pose->mSecondClipTime, pose->mClipWeights, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
}

extern "C" void fwAnimJointPoseBlendModelClipsSkipMissing(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelPose* pose = model->mpPose;
    sModelAnim* anim = model->getModelAnim();
    animJointPoseBlendClipsSkipMissing(anim, joint->mId, pose->mType, &pose->mClipIndices, &pose->mClipTimes, &pose->mClipWeights, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
}

// the time inside the clip of that number
static inline f32 clampToClip(f32 time, const sModelAnim* anim, const u16* pindex) {
    if (time < 0.0f) {
        time = 0.0f;
    } else {
        const sModelPose* pose = anim->mpPose;
        u32 index = *pindex;
        if (time > poseClipLength(pose, pose->mClipIndices, index)) {
            time = poseClipLength(pose, valueOf(pose->mClipIndices), index);
        }
    }
    return time;
}

// Case 2 sets no blend weight and then plays the one clip as case 1 does; the weight is read only by case 3.
extern "C" void jointPlayModelAnimation(cFWAnimJoint* joint, cAnimatedModel* model) {
    sModelAnim* anim = model->getModelAnim();
    f32 start = model->mClipOffset;
    f32 now = model->mAnimTime;
    f32 elapsed = clampToClip(now - start, anim, &model->mAnimationState);
    f32 weight;
    switch (model->mPlayState) {
    case 3: {
        weight = 1.0f;
        f32 blend = model->mBlendTime;
        if (blend > 0.0f) {
            weight = (model->mAnimTime - model->mQueuedStartTime) / blend;
            f32 low = maxSelect(0.0f, weight);
            f32 d = low - 1.0f;
            weight = d >= 0.0f ? 1.0f : low;
        }
        f32 elapsedNext = clampToClip(model->mAnimTime - model->mQueuedOffset, anim, &model->mQueuedAnimIndex);
        animJointPoseBlendTwoClips(anim, joint->mId, model->mAnimationState, model->mQueuedAnimIndex, elapsed, elapsedNext, weight, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
        break;
    }
    case 5:
        animJointPoseBlendClips(anim, joint->mId, model->mPoseClipCount, model->mpPoseClipIndices, model->mpPoseClipTimes, model->mpPoseClipWeights, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
        break;
    case 2:
        weight = 0.0f;
    case 1:
    default:
        if (model->mAnimationState < anim->mpPose->mClipIndices) {
            animJointPoseFromClip(anim, joint->mId, model->mAnimationState, elapsed, anim->mFirst, joint->mpBlockA, joint->mpBlockB);
        }
        break;
    }
}

extern "C" void jointPlaceFromAnimPose(cJoint* joint, const void* parent, const void* mapping) {
    const sModelAnim* anim = static_cast<const sModelAnim*>(mapping);
    const sMatrix* parentMatrix = static_cast<const sMatrix*>(parent);
    const sJointPose* pose = &anim->mpJoints[static_cast<cFWAnimJoint*>(joint)->mId];
    if (pose->mIdentity) {
        psCopyRows3XformRow(&joint->mTransform, &pose->mMatrix.mRow[3], parentMatrix);
    } else {
        matrixMultiply(&joint->mTransform, &pose->mMatrix, parentMatrix);
    }
    jointUpdateWorldSphere(joint);
}

// ---- point lights of the scene renderer ----

extern "C" void jointTreePlaceFromAnimPose(cJoint* head, const void* parent, const void* mapping) {
    cJoint* joint = head;
    for (; joint; joint = joint->next()) {
        jointPlaceFromAnimPose(joint, parent, mapping);
        if (joint->child()) {
            jointTreePlaceFromAnimPose(joint->child(), &joint->mTransform, mapping);
        }
    }
}

extern "C" void jointTreePlaceFromAnimPoseLimited(cJoint* head, const void* parent, const void* mapping, u32 limit, u32* counter) {
    cJoint* joint = head;
    while (joint && *counter < limit) {
        (*counter)++;
        jointPlaceFromAnimPose(joint, parent, mapping);
        if (joint->child()) {
            jointTreePlaceFromAnimPoseLimited(joint->child(), &joint->mTransform, mapping, limit, counter);
        }
        joint = joint->next();
    }
}

sPointLight::~sPointLight() {}

extern "C" f32 pointLightCalcReachMinusDistance(sPointLight* light, const sVector4* point) {
    sVector4 d = psSub3(*point, light->mPosition);
    return light->mRange - psSqrtNewton(vecLengthSq(&d));
}

extern "C" void pointLightLoadToGX(sPointLight* light, int index) {
    Vec pos;
    PSMTXMultVec(gCurrentView->mViewMatrix, (const Vec*)light, &pos);
    GXInitLightPos(&light->mObject, pos.x, pos.y, pos.z);
    GXInitLightColor(&light->mObject, light->mColour);
    GXInitLightAttn(&light->mObject, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    GXInitLightDistAttn(&light->mObject, 0.3f * light->mRange, 0.45f, GX_DA_MEDIUM);
    GXLoadLightObjImm(&light->mObject, (GXLightID)(1 << index));
}

extern "C" int modelAddLightCallback(u8* entry, sPointLight* light) {
    modelAddLight((cAnimatedModel*)(entry - 0x50), light);
    return 1;
}

extern "C" void pointLightSetUp(sPointLight* light, const sVector4* position, const u8* colour, f32 range, f32 falloff) {
    light->mPosition.x = position->x;
    light->mPosition.y = position->y;
    light->mPosition.z = position->z;
    light->mPosition.w = position->w;
    light->mColour.r = colour[0];
    light->mColour.g = colour[1];
    light->mColour.b = colour[2];
    light->mColour.a = colour[3];
    light->mRange = range;
    light->mFalloff = falloff;
    light->mOn = 1;
}
