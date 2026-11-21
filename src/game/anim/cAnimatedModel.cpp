// The animated models ("Object Anim Instances") and their animation, the draw queue, the GX state cache, and the pose
// blending of the model's slot sets.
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
#include "game/animKeyTracks.h"
#include "game/cFWAnimJoint.h"
#include "game/cModelInstance.h"
#include "game/drawState.h"
#include "game/cNodeHierarchy.h"

// defined in the other animation files
extern "C" void* __ct__14cModelInstanceFPC14cNodeHierarchyPvi(void* memory, const cNodeHierarchy* resource, void* owner, int flag);   // the base constructor called as a C function
extern "C" void modelDrawJoints(cAnimatedModel* model, int (*filter)(cJoint*, void*), void* data);

extern cViewer* gCurrentView;                  // the current view

extern volatile int gFogMode;

extern u8 gJointViewPlaneTest;

extern u8 gAlphaLevel;

// the colour by reference
static inline void tevSetKColour(u32 id, const GXColor& colour) {
    if (*(u32*)&colour != gGraphicsState.mTevKColor[(int)id]) {
        gGraphicsState.mTevKColor[(s32)id] = *(s32*)&colour;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

sGraphicsState gGraphicsState;

cFreelist* gObjectAnimInstancePool;

u32 gAnimInstancePoolUnused;                                   // not referenced

u8 gDrawQueueTablesReady;

u8 gDrawQueueDrawing;

u32 gDrawQueueCount;

u32 gDrawQueueCapacity;

void* gDrawQueueRecords;

void* gDrawQueueKeys;

u32 gDrawQueueUnused;                                   // not referenced

u8 gGxStateDefaultsSet;

u32 gGxStateUnused;                                   // not referenced

extern u8 gAlphaCompareReference;

extern "C" void quaternionToRotationMatrix(sVector4* m, const sQuaternion* q);

extern u8 gJointViewPlaneTest;

extern "C" {
int animJointPoseFromClip(sModelAnim* anim, u32 id, int a, f32 t, u32 first, u8* blockA, u8* blockB);
}

extern u8 gDrawPass;

extern u8 gAlphaLevel;

extern u8 gDrawQueueDrawing;

extern u32 gDrawQueueCapacity;

extern u8 gDrawQueueDrawing;

extern u8 gDrawQueueTablesReady;

extern u32 gDrawQueueCount;

extern void* gDrawQueueRecords;

extern void* gDrawQueueKeys;

extern cFreelist* gObjectAnimInstancePool;                     // "Object Anim Instances"

extern void* __vt__14cAnimatedModel[12];                      // the vtable of cAnimatedModel (defined at the end of the file)

extern "C" void* animatedModelAllocate(unsigned long) {
    return freelistTake(gObjectAnimInstancePool, 0);
}

extern "C" void animatedModelRelease(void* model) {
    freelistRelease(gObjectAnimInstancePool, model);
}

extern "C" cAnimatedModel* animatedModelConstruct(cAnimatedModel* model, cNodeHierarchy* resource, void* owner, int flag) {
    __ct__14cModelInstanceFPC14cNodeHierarchyPvi(model, resource, owner, flag);
    f32 zero = 0.0f;
    *(void**)((u8*)model + 0x90) = __vt__14cAnimatedModel;
    model->mPoseClipCount = 0;
    model->mpPoseClipIndices = 0;
    model->mpPoseClipTimes = 0;
    model->mpPoseClipWeights = 0;
    model->mpAnim = 0;
    model->mpPose = 0;
    model->mPlayState = 0;
    model->mAnimationState = 0;
    model->mQueuedAnimIndex = 0;
    model->mAnimTime = zero;
    model->mWindowEnd = zero;
    model->mWindowStart = zero;
    model->mQueuedWindowEnd = zero;
    model->mQueuedWindowStart = zero;
    model->mBlendTime = zero;
    model->mClipOffset = zero;
    model->playAnimation(0, zero);
    return model;
}

extern "C" cAnimatedModel* animatedModelDestruct(cAnimatedModel* model, int flag) {
    if (model) {
        objectInstanceDestruct(model, 0);
        if (flag > 0) {
            animatedModelRelease(model);
        }
    }
    return model;
}

extern "C" int objectAnimInstanceCreateFreelist(u32 count) {
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0xE0, count, 1, "Object Anim Instances", 10);
    }
    gObjectAnimInstancePool = pool;
    if (pool) {
        return 1;
    }
    return 0;
}

extern "C" void animatedModelDeleteCallback(cAnimatedModel* model) {
    delete model;
}

extern "C" void objectAnimInstanceDestroyFreelist() {
    if (gObjectAnimInstancePool) {
        freelistForEach(gObjectAnimInstancePool, (cFreelistVisitor)animatedModelDeleteCallback, 0);
        freelistDestroy(gObjectAnimInstancePool, 1);
        gObjectAnimInstancePool = 0;
    }
}

// Joints of kind 1 need nothing here.
static inline void updateKind1Joint(cJoint*, cAnimatedModel*) {}

extern "C" void fwAnimJointTreePoseFromCurrentClip(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            updateKind1Joint(joint, model);
        } else if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseFromCurrentClip((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseFromCurrentClip(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void animJointTreeStartTrack(cJoint* joint, cAnimatedModel* model, int a, f32 x, f32 y) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            animJointStartTrack(joint, a, model->mAnimTime, x, y);
        }
        animJointTreeStartTrack(joint->child(), model, a, x, y);
        joint = joint->next();
    }
}

static inline f32 clampByOdIf(f32 x, f32 lo, f32 hi) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }

// starts the animation 'index' on the model; 'keep' keeps the one it plays as the second (blended out), 'fraction' is how far into the clip it starts, 'blend'
// the time the change takes. A model that has an animation object restarts its joints with the pose calls, else the joints are entered at the clip position. Returns 0x40 when it started
extern "C" int animatedModelStartAnimation(cAnimatedModel* model, u32 index, int keep, f32 fraction, f32 blend) {
    f32 end;
    f32 start;
    cNodeHierarchy* resource = model->mpResource;
    if (resource && model->mpAnim) {
        if (keep) {
            model->mAnimationState = index;
        } else {
            model->mQueuedAnimIndex = index;
            model->mAnimationState = index;
        }
        f32 now = model->mAnimTime;
        model->mBlendTime = blend;
        model->mClipOffset = now;
        model->mWindowStart = now;
        sModelPose* pose = model->mpAnim->mpPose;
        int count = pose->mClipIndices;
        int state = model->mAnimationState;
        if (state < count) {
            model->mWindowEnd = model->mClipOffset + poseClipLength(pose, count, state);
        } else {
            model->mWindowEnd = now;
        }
        fwAnimJointTreePoseFromCurrentClip((cJoint*)model->mpNode, model);
    } else {
        if (index >= resource->mAnimationCount) {
            return 0;
        }
        f32 zero = 0.0f;
        fraction = clampByOdIf(fraction, zero, 1.0f);
        if (!(index < resource->mAnimationCount)) {
            return 0;
        }
        f32 position = fraction * resource->mAnimLength[(u16)index];
        model->mAnimationState = index;
        start = blend + (model->mAnimTime - position);
        model->mClipOffset = start;
        end = start + model->mpResource->mAnimLength[(u16)index];
        model->mWindowStart = start;
        model->mWindowEnd = end;
        if (keep) {
            end = end + model->mBlendTime;
            model->mQueuedWindowStart = end;
            model->mQueuedWindowEnd = end + model->mpResource->mAnimLength[model->mQueuedAnimIndex];
        } else {
            model->mBlendTime = 0.0f;
            model->mQueuedAnimIndex = index;
            model->mQueuedWindowStart = end;
            model->mQueuedWindowEnd = end + model->mpResource->mAnimLength[(u16)index];
        }
        animJointTreeStartTrack((cJoint*)model->mpNode, model, index, position, blend);
    }
    return 0x40;
}

extern "C" void fwAnimJointTreePoseFromModelClipLimited(cJoint* joint, cAnimatedModel* model, u32 limit, u32* counter) {
    while (joint && *counter < limit) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            (*counter)++;
            fwAnimJointPoseFromModelClip((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseFromModelClipLimited(joint->child(), model, limit, counter);
        joint = joint->next();
    }
}

extern "C" void fwAnimJointTreePoseFromModelClip(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseFromModelClip((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseFromModelClip(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void fwAnimJointTreePoseBlendModelTwoClips(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseBlendModelTwoClips((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseBlendModelTwoClips(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void fwAnimJointTreePoseBlendModelClips(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseBlendModelClips((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseBlendModelClips(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void fwAnimJointTreePoseBlendModelTwoClipsKeepFirst(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseBlendModelTwoClipsKeepFirst((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseBlendModelTwoClipsKeepFirst(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void fwAnimJointTreePoseBlendModelClipsSkipMissing(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 2 && joint->mpInfo) {
            fwAnimJointPoseBlendModelClipsSkipMissing((cFWAnimJoint*)joint, model);
        }
        fwAnimJointTreePoseBlendModelClipsSkipMissing(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void modelPoseFwAnimJoints(cAnimatedModel* model, int flag) {
    sModelPose* pose = model->mpPose;
    if (pose == 0) {
        return;
    }
    u32 type = pose->mType;
    if (type == 1) {
        fwAnimJointTreePoseFromModelClip((cJoint*)model->mpNode, model);
    } else if (flag == 0) {
        if (type == 2) {
            fwAnimJointTreePoseBlendModelTwoClips((cJoint*)model->mpNode, model);
        } else {
            fwAnimJointTreePoseBlendModelClips((cJoint*)model->mpNode, model);
        }
    } else {
        if (type == 2) {
            fwAnimJointTreePoseBlendModelTwoClipsKeepFirst((cJoint*)model->mpNode, model);
        } else {
            fwAnimJointTreePoseBlendModelClipsSkipMissing((cJoint*)model->mpNode, model);
        }
    }
}

extern "C" void modelPoseFirstThreeJointsFromClip(cAnimatedModel* model) {
    if (model->mpPose) {
        u32 counter = 0;
        fwAnimJointTreePoseFromModelClipLimited((cJoint*)model->mpNode, model, 3, &counter);
    }
}

extern "C" void fwAnimJointTreePlayModelAnimation(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            updateKind1Joint(joint, model);
        } else if (type == 2 && joint->mpInfo) {
            jointPlayModelAnimation(static_cast<cFWAnimJoint*>(joint), model);
        }
        fwAnimJointTreePlayModelAnimation(joint->child(), model);
        joint = joint->next();
    }
}

extern "C" void animJointTreeSeekTime(cJoint* joint, f32 x, f32 y) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            animJointSeekTime(static_cast<cAnimJoint*>(joint), x, y);
        }
        animJointTreeSeekTime(joint->child(), x, y);
        joint = joint->next();
    }
}

extern "C" void animJointTreeStartModelTrack(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            animJointStartModelTrack(joint, model);
        }
        animJointTreeStartModelTrack(joint->child(), model);
        joint = joint->next();
    }
}

// Moves the window of the clip (start mWindowStart, end mWindowEnd) in steps of its length until the model's time lies in it.
static inline void wrapClipWindow(cAnimatedModel* model) {
    if (model->mWindowEnd > model->mWindowStart) {
        while (model->mAnimTime < model->mClipOffset) {
            model->mClipOffset -= model->mWindowEnd - model->mWindowStart;
        }
        while (model->mAnimTime > model->mClipOffset + (model->mWindowEnd - model->mWindowStart)) {
            model->mClipOffset += model->mWindowEnd - model->mWindowStart;
        }
    }
}

// and the same for the second window (mQueuedWindowStart, mQueuedWindowEnd) with its base mQueuedOffset
static inline void wrapSecondWindow(cAnimatedModel* model) {
    if (model->mQueuedWindowEnd > model->mQueuedWindowStart) {
        while (model->mAnimTime < model->mQueuedOffset) {
            model->mQueuedOffset -= model->mQueuedWindowEnd - model->mQueuedWindowStart;
        }
        while (model->mAnimTime > model->mQueuedOffset + (model->mQueuedWindowEnd - model->mQueuedWindowStart)) {
            model->mQueuedOffset += model->mQueuedWindowEnd - model->mQueuedWindowStart;
        }
    }
}

// advances the model's time by 'delta' and moves the joints. The result has bit 0 when a window ended, 1 or 2 (4 for another animation than the
// one started) when the end of the clip was reached, 8 when the walk ran. A model without animation data steps its joints backwards only.
extern "C" u32 animatedModelAdvanceAnimation(cAnimatedModel* model, f32 delta) {
    u32 result = 0;
    f32 remaining = delta;
    if (model->mpResource && model->mpAnim) {
        model->mAnimTime += delta;
        int state = model->mPlayState;
        if (state == 0) {
            wrapClipWindow(model);
            f32 base = model->mClipOffset;
            f32 length = base + model->mWindowEnd - model->mWindowStart;
            model->mWindowStart = base;
            model->mWindowEnd = length;
            fwAnimJointTreePlayModelAnimation((cJoint*)model->mpNode, model);
        } else if (state == 2) {
            if (model->mWindowEnd > model->mWindowStart) {
                while (model->mAnimTime < model->mClipOffset) {
                    model->mClipOffset -= model->mWindowEnd - model->mWindowStart;
                }
                while (model->mAnimTime > model->mClipOffset + (model->mWindowEnd - model->mWindowStart)) {
                    model->mPlayState = 3;
                    model->mClipOffset += model->mWindowEnd - model->mWindowStart;
                }
            }
            f32 base = model->mClipOffset;
            f32 length = base + model->mWindowEnd - model->mWindowStart;
            model->mWindowStart = base;
            model->mWindowEnd = length;
            fwAnimJointTreePlayModelAnimation((cJoint*)model->mpNode, model);
        } else if ((u32)(state - 3) <= 1) {
            wrapClipWindow(model);
            f32 base = model->mClipOffset;
            f32 length = base + model->mWindowEnd - model->mWindowStart;
            model->mWindowStart = base;
            model->mWindowEnd = length;
            wrapSecondWindow(model);
            f32 base2 = model->mQueuedOffset;
            f32 end2 = base2 + model->mQueuedWindowEnd;
            model->mQueuedWindowEnd = end2 - model->mQueuedWindowStart;
            model->mQueuedWindowStart = base2;
            if (model->mPlayState == 3 && model->mAnimTime > model->mQueuedStartTime + model->mBlendTime) {
                model->mPlayState = 0;
                model->mAnimationState = model->mQueuedAnimIndex;
                model->mClipOffset = base2;
                model->mWindowEnd = model->mQueuedWindowEnd;
                model->mWindowStart = base2;
            }
            fwAnimJointTreePlayModelAnimation((cJoint*)model->mpNode, model);
        }
    } else if (model->mpNode && model->mpResource && model->mAnimationState < model->mpResource->mAnimationCount) {
        if (remaining < 0.0f) {
            f32 time = model->mAnimTime + remaining;
            while (time < model->mClipOffset) {
                model->mClipOffset -= model->mWindowEnd - model->mWindowStart;
            }
            model->mAnimTime = time;
            animJointTreeSeekTime((cJoint*)model->mpNode, time, model->mClipOffset);
        } else while (remaining > 0.0f) {
            f32 time = model->mAnimTime + remaining;
            f32 limit = model->mQueuedWindowStart;
            if (time >= limit) {
                remaining = time - limit;
                result |= 1;
                model->mAnimTime = limit;
                u32 kind = 4;
                if (model->mAnimationState == model->mQueuedAnimIndex) {
                    kind = 2;
                }
                result |= kind;
                model->playAnimation(model->mQueuedAnimIndex, 0.0f);
            } else if (model->mAnimTime < model->mWindowEnd) {
                if (time < model->mWindowEnd) {
                    model->mAnimTime = time;
                    result |= 1;
                    remaining = 0.0f;
                    animJointTreeSeekTime((cJoint*)model->mpNode, time, model->mClipOffset);
                } else {
                    model->mAnimTime = time;
                    remaining = 0.0f;
                    result |= 9;
                    animJointTreeStartModelTrack((cJoint*)model->mpNode, model);
                }
            } else {
                model->mAnimTime = time;
                result |= 9;
                remaining = 0.0f;
                animJointTreeSeekTime((cJoint*)model->mpNode, time, model->mClipOffset);
            }
        }
    }
    return result;
}

extern "C" void animJointTreeStartCurrentModelTrack(cJoint* joint, cAnimatedModel* model) {
    while (joint) {
        int type = joint->mJointType;
        if (type == 1 && joint->mpInfo) {
            animJointStartCurrentModelTrack(joint, model);
        }
        animJointTreeStartCurrentModelTrack(joint->child(), model);
        joint = joint->next();
    }
}

// starts the animation 'index' 'blend' seconds from now; the end of the clip is its start plus its length (the walk for a model with
// animation data, for one that takes the resource's lengths)
extern "C" void animatedModelStartAnimationDelayed(cAnimatedModel* model, u32 index, f32 blend) {
    cModelNode* node;
    cNodeHierarchy* resource = model->mpResource;
    if (resource && model->mpAnim) {
        f32 start = model->mAnimTime + blend;
        u16 idx = index;
        model->mQueuedAnimIndex = index;
        model->mAnimationState = index;
        model->mBlendTime = blend;
        model->mClipOffset = start;
        model->mWindowStart = start;
        sModelPose* pose = model->mpAnim->mpPose;
        if (idx < pose->mClipIndices) {
            f32 length;
            sPoseClip* clip;
            if (idx < (u32)pose->mClipIndices && (clip = pose->mpRecords[idx].mpClip) != 0) {
                if (clip->mpTracks == 0) {
                    length = 0.0f;
                } else {
                    length = clip->mLength;
                }
            } else {
                length = 1.0f;
            }
            model->mWindowEnd = model->mClipOffset + length;
        } else {
            model->mWindowEnd = start;
        }
        fwAnimJointTreePoseFromCurrentClip((cJoint*)model->mpNode, model);
    } else {
        node = model->mpNode;
        if (node && resource && index < resource->mAnimationCount) {
            model->mQueuedAnimIndex = index;
            model->mAnimationState = index;
            model->mBlendTime = blend;
            f32 blendTime = model->mBlendTime;
            f32 start = model->mAnimTime + blendTime;
            model->mClipOffset = start;
            if (blendTime == 0.0f) {
                model->mWindowStart = start;
                f32 end = start + model->mpResource->mAnimLength[(u16)model->mAnimationState];
                model->mWindowEnd = end;
                f32 second = end + blendTime;
                model->mQueuedWindowStart = second;
                model->mQueuedWindowEnd = second + model->mpResource->mAnimLength[(u16)index];
                animJointTreeStartCurrentModelTrack((cJoint*)node, model);
            } else {
                model->mQueuedWindowStart = start;
                f32 before = start - blendTime;
                model->mWindowEnd = before;
                model->mWindowStart = before;
                model->mQueuedWindowEnd = start + model->mpResource->mAnimLength[(u16)index];
                animJointTreeStartCurrentModelTrack((cJoint*)node, model);
            }
        }
    }
}

extern "C" void animatedModelQueueAnimation(cAnimatedModel* model, u32 index, f32 blend) {
    cNodeHierarchy* resource = model->mpResource;
    if (resource && model->mpAnim) {
        f32 start = model->mWindowEnd;
        u16 idx = index;
        model->mQueuedAnimIndex = index;
        model->mBlendTime = blend;
        model->mQueuedStartTime = start;
        model->mQueuedOffset = start;
        model->mQueuedWindowStart = start;
        sModelPose* pose = model->mpAnim->mpPose;
        if (idx < pose->mClipIndices) {
            f32 length;
            sPoseClip* clip;
            if (idx < (u32)pose->mClipIndices && (clip = pose->mpRecords[idx].mpClip) != 0) {
                if (clip->mpTracks == 0) {
                    length = 0.0f;
                } else {
                    length = clip->mLength;
                }
            } else {
                length = 1.0f;
            }
            model->mQueuedWindowEnd = model->mQueuedOffset + length;
        } else {
            model->mQueuedWindowEnd = start;
        }
        model->mPlayState = 2;
    } else if (resource) {
        if (index < resource->mAnimationCount) {
            f32 end = model->mWindowEnd + blend;
            model->mQueuedAnimIndex = index;
            model->mBlendTime = blend;
            model->mQueuedWindowStart = end;
            model->mQueuedWindowEnd = end + model->mpResource->mAnimLength[(u16)index];
        }
    }
}

extern "C" void animatedModelGetAnimatedModel() {}

// the second test re-checks the table; its failure arm was a debug check, compiled out
extern "C" void drawQueueAllocTables(int count) {
    gDrawQueueCapacity = count;
    gDrawQueueDrawing = 0;
    gDrawQueueCount = 0;
    gDrawQueueRecords = heapAlloc(count * 0x18, gCurrentMemoryFrame, 10);
    gDrawQueueKeys = heapAlloc(count * 16, gCurrentMemoryFrame, 10);
    if (gDrawQueueKeys) {
        if (!gDrawQueueKeys) {
            0.0f;  // debug check (compiled out)
        } else {
            gDrawQueueTablesReady = 1;
        }
    }
}

// the entries of the draw lists are ordered by: higher layer first, then the greater key first
struct sDrawRecord {
  GXColor mAmbient;                   // gAmbientColour when it was queued
  GXColor mMaterial;                  // gMaterialColour
  u8 mAlpha;                           // gAlphaLevel
  u8 mFlag4;                           // bit 2 of gDrawStateFlags
  u8 mOn;                              // gDrawPass
  u8 mValue;                           // gDrawStateKColor, with the sprite below only while bit 1 of gDrawStateFlags is set
  void* mpSprite;                      // gDrawStateTexture
  int (*mpFilter)(cJoint*, void*);
  void* mpData;
};

struct sDrawKey {
  cAnimatedModel* mpModel;
  sDrawRecord* mpRecord;
  f32 mKey;
  s8 mLayer;
};

extern "C" void drawQueueReset() {
    gDrawQueueCount = 0;
}

extern "C" int drawKeyCompareDescending(const sDrawKey* a, const sDrawKey* b) {
    int y = b->mLayer;
    int x = a->mLayer;
    if (x > y) {
        return -1;
    }
    if (x < y) {
        return 1;
    }
    if (a->mKey > b->mKey) {
        return -1;
    }
    return a->mKey < b->mKey;
}

extern u8 gGxStateDefaultsSet;

#include "game/sU8ColorInit.h"

extern sU8ColorInit gAmbientColour;                   // the ambient and material colour of the draw state

extern sU8ColorInit gMaterialColour;

extern void* gDrawStateTexture;                          // sSprite

extern u8 gDrawStateKColor;

extern u32 gDrawStateFlags;

extern "C" void modelDrawQueued(s8 layer) {
    u32 count = gDrawQueueCount;
    if (count) {
        qsort(gDrawQueueKeys, count, sizeof(sDrawKey), (int (*)(const void*, const void*))drawKeyCompareDescending);
        sDrawKey* entry = static_cast<sDrawKey*>(gDrawQueueKeys);
        gDrawQueueDrawing = 1;
        for (u32 i = 0; i < count; entry++, i++) {
            if (entry->mLayer == layer || layer == -1) {
                sDrawRecord* record = entry->mpRecord;
                gxSetAmbientColour(&record->mAmbient);
                gMaterialColour.r = record->mMaterial.r;
                gMaterialColour.g = record->mMaterial.g;
                gMaterialColour.b = record->mMaterial.b;
                gMaterialColour.a = record->mMaterial.a;
                if (gAlphaLevel != record->mAlpha) {
                    gAlphaLevel = record->mAlpha;
                }
                gDrawPass = record->mOn != 0;
                drawStateSetTextureAndKColor(record->mpSprite, record->mValue);
                if (record->mFlag4) {
                    gDrawStateFlags |= 4;
                } else {
                    gDrawStateFlags &= ~4;
                }
                modelDrawJoints(entry->mpModel, record->mpFilter, record->mpData);
                if (gDrawStateFlags & 2) {
                    gDrawStateFlags &= ~2;
                }
            }
        }
        gDrawStateFlags &= ~4;
        gDrawQueueDrawing = 0;
    }
}

extern "C" void modelQueueDrawRecord(cAnimatedModel* model, int (*filter)(cJoint*, void*), void* data, int layer) {
    if (gDrawQueueCount >= gDrawQueueCapacity) {
        modelDrawQueued(-1);
        drawQueueReset();
    }
    sDrawRecord* record = static_cast<sDrawRecord*>(gDrawQueueRecords) + gDrawQueueCount;
    sDrawKey* entry = static_cast<sDrawKey*>(gDrawQueueKeys) + gDrawQueueCount;
    record->mpFilter = filter;
    record->mpData = data;
    record->mAmbient.r = gAmbientColour.r;
    record->mAmbient.g = gAmbientColour.g;
    record->mAmbient.b = gAmbientColour.b;
    record->mAmbient.a = gAmbientColour.a;
    record->mMaterial.r = gMaterialColour.r;
    record->mMaterial.g = gMaterialColour.g;
    record->mMaterial.b = gMaterialColour.b;
    record->mMaterial.a = gMaterialColour.a;
    record->mAlpha = gAlphaLevel;
    record->mOn = gDrawPass;
    if (gDrawStateFlags & 2) {
        record->mValue = gDrawStateKColor;
        record->mpSprite = gDrawStateTexture;
    } else {
        record->mValue = 0;
        record->mpSprite = 0;
    }
    record->mFlag4 = (gDrawStateFlags >> 2) & 1;
    entry->mpModel = model;
    entry->mpRecord = record;
    cViewer* view = gCurrentView;
    sVector4 offset = psSub3(*(const sVector4*)model->mWorldEntry, view->mAttach.mPosition);
    entry->mKey = psDot3(&offset, &view->mAttach.mForward);
    entry->mLayer = layer;
    gDrawQueueCount++;
}

// The default colours of the reset below: ambient black, material white (both opaque).
extern const GXColor sDefaultAmbient = {0x00, 0x00, 0x00, 0xFF};

extern const GXColor sDefaultMaterial = {0xFF, 0xFF, 0xFF, 0xFF};

// GXSetTevOrder through the cache; the key is chan << 17 | coord << 8 | map
static inline void setTevOrder(int stage, int coord, int map, int chan) {
    u32 key = (chan << 17) | (coord << 8) | map;
    if (gGraphicsState.mStage[stage].mTevOrder != key) {
        gGraphicsState.mStage[stage].mTevOrder = key;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)coord, (GXTexMapID)map, (GXChannelID)chan);
    }
}

// GXSetTexCoordGen2 (matrix 2x4, source TEX0 + id, matrix 0x3C, no normalise, post matrix 0x7D) through the cache
static inline void setTexCoordGen(int id) {
    u32 key = 0x1F47841 + 0x10 * id;
    if (gGraphicsState.mTexCoordGen[id] != key) {
        gGraphicsState.mTexCoordGen[id] = key;
        GXSetTexCoordGen2((GXTexCoordID)id, GX_TG_MTX2x4, (GXTexGenSrc)(4 + id), 0x3C, 0, 0x7D);
    }
}

// GXSetTevSwapMode through the cache
static inline void setTevSwapMode(GXTevStageID stage, GXTevSwapSel ras, GXTevSwapSel tex) {
    if (gGraphicsState.mSwapMode[stage].mRas != ras || gGraphicsState.mSwapMode[stage].mTex != tex) {
        gGraphicsState.mSwapMode[stage].mRas = ras;
        gGraphicsState.mSwapMode[stage].mTex = tex;
        GXSetTevSwapMode(stage, ras, tex);
    }
}

// GXSetTevSwapModeTable through the cache
static inline void setSwapTable(int table, int red, int green, int blue, int alpha) {
    sSwapTableCache& cache = gGraphicsState.mSwapTable[table];
    if (cache.mForce || cache.mChannel[0] != red || cache.mChannel[1] != green || cache.mChannel[2] != blue || cache.mChannel[3] != alpha) {
        cache.mChannel[0] = red;
        cache.mChannel[1] = green;
        cache.mChannel[2] = blue;
        cache.mChannel[3] = alpha;
        GXSetTevSwapModeTable((GXTevSwapSel)table, (GXTevColorChan)red, (GXTevColorChan)green, (GXTevColorChan)blue, (GXTevColorChan)alpha);
        cache.mForce = 0;
    }
}

extern "C" void gxStateSetDefaults() {
    gGxStateDefaultsSet = 1;
    gxCacheInvalidate();
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 2, 2, 4);
    setTevOrder(3, 3, 3, 4);
    setTevOrder(4, 4, 4, 4);
    setTevOrder(5, 5, 5, 4);
    setTevOrder(6, 6, 6, 4);
    setTevOrder(7, 7, 7, 4);
    setTevOrder(8, 0xFF, 0xFF, 0xFF);
    setTevOrder(9, 0xFF, 0xFF, 0xFF);
    setTevOrder(10, 0xFF, 0xFF, 0xFF);
    setTevOrder(11, 0xFF, 0xFF, 0xFF);
    setTevOrder(12, 0xFF, 0xFF, 0xFF);
    setTevOrder(13, 0xFF, 0xFF, 0xFF);
    setTevOrder(14, 0xFF, 0xFF, 0xFF);
    setTevOrder(15, 0xFF, 0xFF, 0xFF);
    for (u32 stage = 0; stage < 16; stage++) {
        if (gGraphicsState.mStage[(int)stage].mTevColorOp != 0x200) {
            gGraphicsState.mStage[(int)stage].mTevColorOp = 0x200;
            GXSetTevColorOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        }
        if (gGraphicsState.mStage[(int)stage].mTevAlphaOp != 0x200) {
            gGraphicsState.mStage[(int)stage].mTevAlphaOp = 0x200;
            GXSetTevAlphaOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        }
    }
    tevStageSetInputsForMode(0, 3);
    setTexCoordGen(0);
    setTexCoordGen(1);
    setTexCoordGen(2);
    setTexCoordGen(3);
    setTexCoordGen(4);
    setTexCoordGen(5);
    setTexCoordGen(6);
    setTexCoordGen(7);
    if (gGraphicsState.mNumChans) {
        gGraphicsState.mNumChans = 0;
        GXSetNumChans(0);
    }
    if (gGraphicsState.mNumTevStages != 1) {
        gGraphicsState.mNumTevStages = 1;
        GXSetNumTevStages(1);
    }
    if (gGraphicsState.mNumTexGens != 1) {
        gGraphicsState.mNumTexGens = 1;
        GXSetNumTexGens(1);
    }
    if (gGraphicsState.mNumIndStages) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    setSwapTable(0, 0, 1, 2, 3);
    setSwapTable(1, 0, 0, 0, 3);
    setSwapTable(2, 1, 1, 1, 3);
    setSwapTable(3, 2, 2, 2, 3);
    for (u32 stage = 0; stage < 16; stage++) {
        setTevSwapMode((GXTevStageID)stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    gGraphicsState.mDirectMask = -1;
    for (u32 stage = 0; stage < 16; stage++) {
        u32 bit = 1 << stage;
        if (!(gGraphicsState.mDirectMask & bit)) {
            GXSetTevDirect((GXTevStageID)stage);
            gGraphicsState.mDirectMask |= bit;
        }
    }
    if (gGraphicsState.mBlendMode != 0xB0) {
        gGraphicsState.mBlendMode = 0xB0;
        GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    }
    if (gGraphicsState.mCull != 2) {
        gGraphicsState.mCull = 2;
        GXSetCullMode(GX_CULL_BACK);
    }
    if (gGraphicsState.mZCompLoc != 1) {
        gGraphicsState.mZCompLoc = 1;
        GXSetZCompLoc(1);
    }
    if (gGraphicsState.mDstAlphaEnable || gGraphicsState.mDstAlpha) {
        gGraphicsState.mDstAlphaEnable = 0;
        gGraphicsState.mDstAlpha = 0;
        GXSetDstAlpha(0, 0);
    }
    if (gGraphicsState.mPixelFmt || gGraphicsState.mZFmt) {
        gGraphicsState.mPixelFmt = 0;
        gGraphicsState.mZFmt = 0;
        GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    }
    gGraphicsState.mDither = 0;
    if (gGraphicsState.mDither != 1) {
        GXSetDither(1);
        gGraphicsState.mDither = 1;
    }
    if (gGraphicsState.mClipMode) {
        gGraphicsState.mClipMode = 0;
        GXSetClipMode(GX_CLIP_ENABLE);
    }
    GXColor ambient = sDefaultAmbient;
    GXColor material = sDefaultMaterial;
    if (gGraphicsState.mChan[0].mCtrl != 0x8004 || gGraphicsState.mChan[2].mCtrl != 0x8004) {
        gGraphicsState.mChan[0].mCtrl = 0x8004;
        gGraphicsState.mChan[2].mCtrl = 0x8004;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    if (gGraphicsState.mChan[0].mAmbient != *(u32*)&ambient || gGraphicsState.mChan[2].mAmbient != *(u32*)&ambient) {
        gGraphicsState.mChan[2].mAmbient = gGraphicsState.mChan[0].mAmbient = *(u32*)&ambient;
        GXSetChanAmbColor(GX_COLOR0A0, ambient);
    }
    if (gGraphicsState.mChan[0].mMaterial != *(u32*)&material || gGraphicsState.mChan[2].mMaterial != *(u32*)&material) {
        gGraphicsState.mChan[2].mMaterial = gGraphicsState.mChan[0].mMaterial = *(u32*)&material;
        GXSetChanMatColor(GX_COLOR0A0, material);
    }
    if (gGraphicsState.mChan[1].mCtrl != 0x8004 || gGraphicsState.mChan[3].mCtrl != 0x8004) {
        gGraphicsState.mChan[1].mCtrl = 0x8004;
        gGraphicsState.mChan[3].mCtrl = 0x8004;
        GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    if (gGraphicsState.mChan[1].mAmbient != *(u32*)&ambient || gGraphicsState.mChan[3].mAmbient != *(u32*)&ambient) {
        gGraphicsState.mChan[3].mAmbient = gGraphicsState.mChan[1].mAmbient = *(u32*)&ambient;
        GXSetChanAmbColor(GX_COLOR1A1, ambient);
    }
    if (gGraphicsState.mChan[1].mMaterial != *(u32*)&material || gGraphicsState.mChan[3].mMaterial != *(u32*)&material) {
        gGraphicsState.mChan[3].mMaterial = gGraphicsState.mChan[1].mMaterial = *(u32*)&material;
        GXSetChanMatColor(GX_COLOR1A1, material);
    }
    u32 zero = 0;
    for (u32 i = 0; i < 4; i++) {
        if (zero != gGraphicsState.mTevColor[(int)i].mColor) {
            gGraphicsState.mTevColor[(int)i].mColor = zero;
            gGraphicsState.mTevColor[(int)i].mMarker0C = 0x12345678;
            gGraphicsState.mTevColor[(int)i].mMarker08 = 0x12345678;
            GXSetTevColor((GXTevRegID)i, *(GXColor*)&zero);
        }
    }
    GXColor black;
    u32 i = 0;
    black.r = 0;
    black.g = 0;
    black.b = 0;
    black.a = 0;
    for (; i < 4; i++) {
        tevSetKColour(i, black);
    }
    gxStateResetIndirect();
    gxStateResetFog();
}

// the order of the stages' colour and alpha inputs: a | b << 8 | c << 16 | d << 24
// GXSetTevColorIn through the cache
static inline void setTevColorIn(int stage, int a, int b, int c, int d) {
    u32 key = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevColorIn != key) {
        gGraphicsState.mStage[stage].mTevColorIn = key;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

// GXSetTevAlphaIn through the cache
static inline void setTevAlphaIn(int stage, int a, int b, int c, int d) {
    u32 key = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevAlphaIn != key) {
        gGraphicsState.mStage[stage].mTevAlphaIn = key;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

extern "C" void gxCacheInvalidate() {
    gGraphicsState.mDirectMask = -1;
    for (u32 i = 0; i < 16; i++) {
        gGraphicsState.mStage[(int)i].mTevOrder = -1;
        gGraphicsState.mStage[(int)i].mTevColorIn = -1;
        gGraphicsState.mStage[(int)i].mTevAlphaIn = -1;
    }
    for (u32 i = 0; i < 8; i++) {
        gGraphicsState.mTexCoordGen[i] = -1;
    }
    gGraphicsState.mNumChans = 0xFF;
    gGraphicsState.mNumTevStages = 0xFF;
    gGraphicsState.mNumTexGens = 0xFF;
    gGraphicsState.mBlendMode = 0xFFFF;
    gGraphicsState.mCull = 0xFF;
    gGraphicsState.mZCompLoc = 0xFF;
    gGraphicsState.mDstAlphaEnable = 0xFF;
    gGraphicsState.mDstAlpha = 0x34;
    gGraphicsState.mPixelFmt = 0xFF;
    gGraphicsState.mZFmt = 0xFF;
    gGraphicsState.mClipMode = 0xFF;
    for (u32 i = 0; i < 9; i++) {
        GXChannelID chan = (GXChannelID)i;
        gGraphicsState.mChan[chan].mCtrl = 0xFFFF;
        gGraphicsState.mChan[chan].mAmbient = 0x12345678;
        gGraphicsState.mChan[chan].mMaterial = 0x12345678;
    }
    for (int i = 0; i < 4; i++) {
        gGraphicsState.mTevColor[(int)i].mColor = 0x12345678;
        gGraphicsState.mTevColor[(int)i].mMarker0C = 0x12345678;
        gGraphicsState.mTevColor[(int)i].mMarker08 = 0x12345678;
    }
    for (int i = 0; i < 4; i++) {
        gGraphicsState.mTevKColor[(int)i] = 0x12345678;
    }
    int table = 1;
    gGraphicsState.mSwapTable[0].mForce = table;
    while (table < 4) {
        gGraphicsState.mSwapTable[table++].mForce = 1;
    }
    for (u32 i = 0; i < 16; i++) {
        sSwapModeCache& mode = gGraphicsState.mSwapMode[(int)i];
        mode.mRas = 4;
        mode.mTex = 4;
    }
    for (int i = 0; i < 4; i++) {
        gGraphicsState.mIndTexOrder[i].mTexCoord = 8;
        gGraphicsState.mIndTexOrder[i].mTexMap = 8;
    }
    for (int i = 0; i < 3; i++) {
        gGraphicsState.mIndTexMtx[i].mOffset = 0;
        gGraphicsState.mIndTexMtx[i].mScaleExp = -0x80;
    }
}

// colour by mode: 0 texture * source, 1 source blended to the texture by its alpha, 2 source * (1 - texture) + texture, 3 texture, 4 source (the raster colour in stage 0,
// else the previous stage); alpha: 0 and 2 texture * source, 1 and 4 source, 3 texture
extern "C" void tevStageSetInputsForMode(int stage, int mode) {
    int color = 0xA;                            // GX_CC_RASC, or GX_CC_CPREV after the first stage
    int alpha = 5;                              // GX_CA_RASA, or GX_CA_APREV
    if (stage != 0) {
        color = 0;
        alpha = 0;
    }
    switch (mode) {
    case 0:
        setTevColorIn(stage, 0xF, 8, color, 0xF);
        setTevAlphaIn(stage, 7, 4, alpha, 7);
        break;
    case 1:
        setTevColorIn(stage, color, 8, 9, 0xF);
        setTevAlphaIn(stage, 7, 7, 7, alpha);
        break;
    case 2:
        setTevColorIn(stage, color, 0xC, 8, 0xF);
        setTevAlphaIn(stage, 7, 4, alpha, 7);
        break;
    case 3:
        setTevColorIn(stage, 0xF, 0xF, 0xF, 8);
        setTevAlphaIn(stage, 7, 7, 7, 4);
        break;
    case 4:
        setTevColorIn(stage, 0xF, 0xF, 0xF, color);
        setTevAlphaIn(stage, 7, 7, 7, alpha);
        break;
    }
    if (gGraphicsState.mStage[stage].mTevColorOp != 0x200) {
        gGraphicsState.mStage[stage].mTevColorOp = 0x200;
        GXSetTevColorOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
    if (gGraphicsState.mStage[stage].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[stage].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
}

// matrix 1, 2, else 3 picks the matrices S and T (5/9, 6/10, 7/11); the third stage has none
extern "C" void gxSetTevIndirectTriple(int stage, int indStage, int matrix) {
    int matrixS;
    int matrixT;
    if (matrix == 1) {
        matrixS = 5;
        matrixT = 9;
    } else if (matrix == 2) {
        matrixS = 6;
        matrixT = 10;
    } else {
        matrixS = 7;
        matrixT = 11;
    }
    gGraphicsState.mDirectMask &= ~(1 << stage);
    GXSetTevIndirect((GXTevStageID)stage, (GXIndTexStageID)indStage, GX_ITF_8, GX_ITB_ST, (GXIndTexMtxID)matrixS, GX_ITW_0, GX_ITW_0, 0, 0, GX_ITBA_OFF);
    gGraphicsState.mDirectMask &= ~(1 << (stage + 1));
    GXSetTevIndirect((GXTevStageID)(stage + 1), (GXIndTexStageID)indStage, GX_ITF_8, GX_ITB_ST, (GXIndTexMtxID)matrixT, GX_ITW_0, GX_ITW_0, 1, 0, GX_ITBA_OFF);
    gGraphicsState.mDirectMask &= ~(1 << (stage + 2));
    GXSetTevIndirect((GXTevStageID)(stage + 2), (GXIndTexStageID)indStage, GX_ITF_8, GX_ITB_NONE, GX_ITM_OFF, GX_ITW_OFF, GX_ITW_OFF, 1, 0, GX_ITBA_OFF);
}

// ---- animation record tables and slot sets (header-less; the callers pass them as plain pointers) ----

class cAnimationResource;

// A table of 0x14-byte records for one model's animations.
struct sRecordTable {
  u8 pad_00[4];
  u8* mpRecords;
  u32 mCapacity;
  u32 mCount;
  u8 pad_10[4];
  int mNodeCount;
};

// Up to six slots with an id, a vector and a weight each (0xA8 bytes).
struct sSlotSet {
  int mFlags;
  int mId[6];
  u8 pad_1C[4];
  sVector4 mVec[6];
  f32 mWeight[6];
  sModelPose* mpPose;                  // the record table of the animation (slotSetInitFromPose's source)
  u8 pad_9C[4];
  sJointPose* mpJoints;                // 0x48 bytes per joint, 64-byte aligned
};

extern "C" {
void slotSetAllocateJointPoses(sSlotSet* set, u32 count, int heap);
void slotSetClear(sSlotSet* set);
}

extern "C" void gxStateResetFog() {}

extern "C" void gxStateResetIndirect() {}

extern "C" void* recordTableClear(void* object) {
    memset(object, 0, 0x18);
    return object;
}

extern "C" sSlotSet* slotSetInit(sSlotSet* set) {
    memset(set, 0, 0xA8);
    set->mFlags = 0;
    slotSetClear(set);
    return set;
}

extern "C" void recordTableInit(sRecordTable* table, u32 count, int heap) {
    memset(table, 0, 0x18);
    table->mCapacity = count;
    table->mCount = 0;
    table->mpRecords = (u8*)heapAlloc(count * 0x14, heap, 10);
}

extern "C" void slotSetInitFromPose(sSlotSet* set, const u8* source, int arg) {
    memset(set, 0, 0xA8);
    *(const u8**)((u8*)set + 0x98) = source;
    int count = *(const int*)(source + 0x14);
    slotSetAllocateJointPoses(set, count, arg);
    slotSetClear(set);
}

extern "C" int recordTableAddAnimation(sRecordTable* table, cAnimationResource* anim, int arg, int flags) {
    int nodes = nodeHierarchyCountNodes((cNodeHierarchy*)arg);
    u32 used = table->mCount;
    table->mNodeCount = nodes;
    if (used < table->mCapacity) {
        if (anim) {
            clipRecordBuildNodeIndex(table->mpRecords + used * 0x14, anim, (cNodeHierarchy*)arg, flags);
        } else {
            *(u32*)(table->mpRecords + used * 0x14) = 0;
        }
        table->mCount++;
        return 1;
    }
    return 0;
}

// ---- the pose of an FW joint from the tracks of one, two or several clips ----

// The track in the clip of that record which animates the joint, or 0.
static inline sKeyTrack* findTrack(const sModelAnim* anim, int record, u32 id) {
    s16 index;
    sPoseClip* clip;
    if ((clip = anim->mpPose->mpRecords[record].mpClip) != 0) {
        index = anim->mpPose->mpRecords[record].mpIndex[id];
        if (index >= 0 && (u32)index < clip->mCount) {
            return &clip->mpTracks[index];
        }
    }
    return 0;
}

// The same lookup in the slot set of an animation (the same object: the pose is shared by both views).
static inline sKeyTrack* findTrack(const sSlotSet* set, int record, u32 id) {
    s16 index;
    sPoseClip* clip;
    if ((clip = set->mpPose->mpRecords[record].mpClip) != 0) {
        index = set->mpPose->mpRecords[record].mpIndex[id];
        if (index >= 0 && (u32)index < clip->mCount) {
            return &clip->mpTracks[index];
        }
    }
    return 0;
}

// The joint's own rotation and position (blockA, blockB of the joint).
static inline void loadDefaultPose(sQuaternion& rotation, sVector4& position, const f32* defaultRotation, const f32* defaultPosition) {
    rotation.x = defaultRotation[0];
    rotation.y = defaultRotation[1];
    rotation.z = defaultRotation[2];
    rotation.w = defaultRotation[3];
    psCopyVec4(&position, defaultPosition);
}

// The rotation and position of the track at 'time'; without a track the joint's own.
static inline void sampleTrack(sKeyTrack* track, u32 first, f32 time, sQuaternion& rotation, sVector4& position, const f32* defaultRotation, const f32* defaultPosition) {
    if (track) {
        keyTrackSamplePose(track, first, &rotation.x, &position.x, time);
    } else {
        loadDefaultPose(rotation, position, defaultRotation, defaultPosition);
    }
}

// The joint's matrix from a rotation (normalised here unless it is the identity, w = 1) and a position.
static inline void storeJointPose(sJointPose* joint, sQuaternion& rotation, const sVector4& position) {
    sQuaternion* q = &rotation;
    if (rotation.w != 1.0f) {
        psNormaliseQuat(q);
    }
    if (rotation.w == 1.0f) {
        psSetIdentity44Z(&joint->mMatrix);
        joint->mIdentity = 1;
    } else {
        quaternionToRotationMatrix(joint->mMatrix.mRow, q);
        joint->mIdentity = 0;
    }
    psCopyVec4HiFirst(&joint->mMatrix.mRow[3], &position);
    joint->mMatrix.mRow[3].w = 1.0f;
}

// storeJointPose's copy psCopyVec4HiFirst
// a mirrored track negates the rotation rows
extern "C" int animJointPoseFromClip(sModelAnim* anim, u32 id, int a, f32 t, u32 first, u8* blockA, u8* blockB) {
    sKeyTrack* track = findTrack(anim, a, id);
    sQuaternion rotation;
    sVector4 position;
    sampleTrack(track, first, t, rotation, position, (const f32*)blockA, (const f32*)blockB);
    sJointPose* joint = &anim->mpJoints[id];
    storeJointPose(joint, rotation, position);
    if (track && (track->mFlags & 1)) {
        joint->mIdentity = 0;
        joint->mMatrix.mRow[0].x = -joint->mMatrix.mRow[0].x;
        joint->mMatrix.mRow[0].y = -joint->mMatrix.mRow[0].y;
        joint->mMatrix.mRow[0].z = -joint->mMatrix.mRow[0].z;
        joint->mMatrix.mRow[1].x = -joint->mMatrix.mRow[1].x;
        joint->mMatrix.mRow[1].y = -joint->mMatrix.mRow[1].y;
        joint->mMatrix.mRow[1].z = -joint->mMatrix.mRow[1].z;
        joint->mMatrix.mRow[2].x = -joint->mMatrix.mRow[2].x;
        joint->mMatrix.mRow[2].y = -joint->mMatrix.mRow[2].y;
        joint->mMatrix.mRow[2].z = -joint->mMatrix.mRow[2].z;
    }
    return 1;
}

extern "C" void animJointPoseBlendTwoClips(sModelAnim* anim, u32 id, int a, int b, f32 x, f32 y, f32 z, u32 first, u8* blockA, u8* blockB) {
    sKeyTrack* trackA = findTrack(anim, a, id);
    sKeyTrack* trackB = findTrack(anim, b, id);
    sQuaternion rotationA, rotationB, rotation;
    sVector4 positionA, positionB, position;
    sampleTrack(trackA, first, x, rotationA, positionA, (const f32*)blockA, (const f32*)blockB);
    sampleTrack(trackB, first, y, rotationB, positionB, (const f32*)blockA, (const f32*)blockB);
    psBlendPose(&rotation, &position, &rotationA, &positionA, &rotationB, &positionB, z);
    storeJointPose(&anim->mpJoints[id], rotation, position);
}

// without a track in the first clip the joint's own pose
extern "C" void animJointPoseBlendClips(sModelAnim* anim, u32 id, u32 count, const int* indices, const f32* times, const f32* weights, u32 first, u8* blockA, u8* blockB) {
    sKeyTrack* track = findTrack(anim, indices[0], id);
    sQuaternion rotation, nextRotation;
    sVector4 position, nextPosition;
    if (track) {
        keyTrackSamplePose(track, first, &rotation.x, &position.x, times[0]);
        for (u32 i = 1; i < count; i++) {
            sKeyTrack* next = findTrack(anim, indices[i], id);
            keyTrackSamplePose(next, first, &nextRotation.x, &nextPosition.x, times[i]);
            f32 weight = weights[i - 1];
            psBlendPose(&rotation, &position, &rotation, &position, &nextRotation, &nextPosition, weight);
        }
    } else {
        loadDefaultPose(rotation, position, (const f32*)blockA, (const f32*)blockB);
    }
    storeJointPose(&anim->mpJoints[id], rotation, position);
}

extern "C" void animJointPoseBlendTwoClipsKeepFirst(sModelAnim* anim, u32 id, int a, int b, f32 x, f32 y, f32 z, u32 first, u8* blockA, u8* blockB) {
    sKeyTrack* trackB = findTrack(anim, b, id);
    if (!trackB) {
        animJointPoseFromClip(anim, id, a, x, first, blockA, blockB);
        return;
    }
    sKeyTrack* trackA = findTrack(anim, a, id);
    sQuaternion rotationA, rotationB, rotation;
    sVector4 positionA, positionB, position;
    sampleTrack(trackA, first, x, rotationA, positionA, (const f32*)blockA, (const f32*)blockB);
    keyTrackSamplePose(trackB, first, &rotationB.x, &positionB.x, y);
    psBlendPose(&rotation, &position, &rotationA, &positionA, &rotationB, &positionB, z);
    storeJointPose(&anim->mpJoints[id], rotation, position);
}

extern "C" void animJointPoseBlendClipsSkipMissing(sModelAnim* anim, u32 id, u32 count, const int* indices, const f32* times, const f32* weights, u32 first, u8* blockA, u8* blockB) {
    if (count > 6) {
        count = 6;
    }
    sKeyTrack* track = findTrack(anim, indices[0], id);
    sQuaternion rotation, nextRotation;
    sVector4 position, nextPosition;
    if (track) {
        keyTrackSamplePose(track, first, &rotation.x, &position.x, times[0]);
    } else {
        loadDefaultPose(rotation, position, (const f32*)blockA, (const f32*)blockB);
    }
    for (u32 i = 1; i < count; i++) {
        sKeyTrack* next = findTrack(anim, indices[i], id);
        if (next) {
            keyTrackSamplePose(next, first, &nextRotation.x, &nextPosition.x, times[i]);
            f32 weight = weights[i - 1];
            psBlendPose(&rotation, &position, &rotation, &position, &nextRotation, &nextPosition, weight);
        }
    }
    storeJointPose(&anim->mpJoints[id], rotation, position);
}

extern "C" void slotSetClear(sSlotSet* set) {
    for (int i = 0; i < 6; i++) {
        set->mVec[i].x = 0.0f;
        set->mVec[i].y = 0.0f;
        set->mVec[i].z = 0.0f;
        set->mVec[i].w = 1.0f;
        set->mId[i] = -1;
        set->mWeight[i] = 0.0f;
    }
}

extern "C" int slotSetFindById(sSlotSet* set, int id) {
    for (int i = 0; i < 6; i++) {
        if (id == set->mId[i]) {
            return i;
        }
    }
    return -1;
}

extern "C" int slotSetFindFree(sSlotSet* set) {
    for (int i = 0; i < 6; i++) {
        if (set->mId[i] == -1) {
            return i;
        }
    }
    return -1;
}

extern "C" void slotSetFreeUnlisted(sSlotSet* set, u32 count, const u32* ids) {
    for (u32 i = 0; i < 6; i++) {
        int found = 0;
        for (u32 j = 0; j < count; j++) {
            if ((u32)set->mId[i] == ids[j]) {
                found = 1;
            }
        }
        if (found == 0) {
            set->mId[i] = -1;
        }
    }
}

// ---- the movement of an animation since the last call, per slot of the slot set ----

extern "C" void slotSetTrackMovement(sSlotSet* set, sKeyTrack* track, int id, u32 flags, sVector4* out, f32 time);

extern "C" void slotSetBlendTrackMovements(sSlotSet* set, u32 node, u32 count, const u32* ids, const f32* times, const f32* weights, sVector4* out) {
    if (count > 6) {
        count = 6;
    }
    slotSetFreeUnlisted(set, count, ids);
    slotSetTrackMovement(set, findTrack(set, ids[0], node), ids[0], 0, out, times[0]);
    for (u32 i = 1; i < count; i++) {
        sKeyTrack* track = findTrack(set, ids[i], node);
        if (track) {
            sVector4 step;
            slotSetTrackMovement(set, track, ids[i], 0, &step, times[i]);
            psBlend4Inverse(out, &step, weights[i - 1], 1.0f);
        }
    }
}

// a track that wrapped round (time went back) adds the way to its end and from its start
extern "C" void slotSetTrackMovement(sSlotSet* set, sKeyTrack* track, int id, u32 flags, sVector4* out, f32 time) {
    int slot = slotSetFindById(set, id);
    if (track) {
        sVector4 position;
        sVector4 last;
        sVector4 first;
        keyTrackSamplePosition(track, flags, &position.x, time);
        if (slot != -1) {
            if (time == set->mWeight[slot]) {
                out->x = 0.0f;
                out->y = 0.0f;
                out->z = 0.0f;
                out->w = 1.0f;
            } else if (time > set->mWeight[slot]) {
                sVector4 moved = psSub3(position, set->mVec[slot]);
                psCopyVec4(out, &moved);
            } else {
                keyTrackUnpackFirstPosition(track, &first.x);
                keyTrackUnpackLastPosition(track, &last.x);
                sVector4 moved = psSub3(psAdd3(psSub3(last, set->mVec[slot]), position), first);
                psCopyVec4(out, &moved);
                if (fastSqrtAssigned(psLengthSq3(out)) > 0.75f) {
                    psCopyVec4(out, &psSub3(position, first));
                }
            }
        } else {
            slot = slotSetFindFree(set);
            set->mId[slot] = id;
            out->x = 0.0f;
            out->y = 0.0f;
            out->z = 0.0f;
            out->w = 1.0f;
        }
        psCopyVec4(&set->mVec[slot], &position);
        set->mWeight[slot] = time;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->w = 1.0f;
        if (slot == -1) {
            slot = slotSetFindFree(set);
            set->mId[slot] = id;
            psCopyVec4(&set->mVec[slot], out);
            set->mWeight[slot] = time;
        }
    }
}

// the identity through psCopyMtx44
extern "C" void slotSetAllocateJointPoses(sSlotSet* set, u32 count, int heap) {
    u32 memory = (u32)heapAlloc(count * 0x48 + 0x40, heap, 10);
    set->mpJoints = (sJointPose*)((memory + 0x3F) & ~0x3F);
    for (u32 i = 0; i < count; i++) {
        sJointPose* joint = &set->mpJoints[i];
        psCopyMtx44(&joint->mMatrix, &gIdentityMatrix);
        joint->mIdentity = 1;
    }
}

// ---- the record of an animation: for each node kind the index of the clip that animates it ----

// the clip table of an animation (0x40-byte entries; the low 16 bits of the last word are the kind they animate)
struct sClipEntry {
  u8 pad_00[0x3C];
  u32 mKind;
};

struct sClipTable {
    u32 count() const { return mCount; }

  u8 pad_00[0x48];
  u32 mCount;
  sClipEntry* mpEntries;
};

struct sClipRecord {
  sClipTable* mpClips;
  s16* mpIndex;                         // for each node of the hierarchy the clip that animates it (-1: none)
};

struct sClipFill {
  sClipRecord* mpRecord;
  sClipTable* mpClips;
  s16 mNext;
};

struct sClipFind {
  u16 mKind;
  u8 mFound;
};

// the slot stored through mNext++
extern "C" void clipTableStoreNodeIndex(sTreeNode* node, sTreeNode*, void* query) {
    sClipRecord* record;
    sClipFill* fill = (sClipFill*)query;
    sClipTable* clips = fill->mpClips;
    record = fill->mpRecord;
    s16 kind = ((cPolynode*)node)->mId;
    s16 found = -1;
    u32 count = clips->count();
    for (s16 i = 0; (u32)i < count; i++) {
        if (kind == (s16)(u16)clips->mpEntries[i].mKind) {
            found = i;
            break;
        }
    }
    record->mpIndex[fill->mNext++] = found;
}

extern "C" int nodeKindFindCallback(sTreeNode* node, sTreeNode*, void* query) {
    sClipFind* find = (sClipFind*)query;
    if (find->mKind == ((cPolynode*)node)->mId) {
        find->mFound = 1;
        return 1;
    }
    return 0;
}

extern "C" void clipRecordBuildNodeIndex(u8* record, cAnimationResource* anim, const cNodeHierarchy* nodes, int heap) {
    sClipRecord* self = (sClipRecord*)record;
    sClipTable* clips = (sClipTable*)anim;
    self->mpClips = clips;
    self->mpIndex = (s16*)heapAlloc(nodeHierarchyCountNodes((cNodeHierarchy*)nodes) * 2, heap, 4);
    sClipFill fill;
    fill.mpRecord = self;
    fill.mpClips = clips;
    fill.mNext = 0;
    treeWalk((sTreeNode*)nodes->mpTree, clipTableStoreNodeIndex, 0, &fill);
    for (s16 i = 0; (u32)i < clips->mCount; i++) {
        u16 kind = clips->mpEntries[i].mKind;
        if (kind == 0) {
            0.0f;  // debug check (compiled out)
        } else {
            sClipFind find;
            find.mFound = 0;
            find.mKind = kind;
            treeWalkUntilNonZero((sTreeNode*)nodes->mpTree, nodeKindFindCallback, 0, &find);
        }
    }
}

// ---- the model object of the world (cSkydome.h) ----

cSkydome::cSkydome(void* resource, int flag) {
    mpResource = 0;
    mpModel = 0;
    mRatio = 1.0f;
    mSize = 101.0f;
    mbHeightAdjust = 0;
    mHeightHorizonPos = 45.0f;
    mHeightFactorUp = 0.5f;
    mHeightFactorDown = 0.5f;
    mOwnsResource = 0;
    attachResource(resource, flag);
}

// gives the object its resource and a plain model made from it
void cSkydome::attachResource(void* resource, int flag) {
    mpResource = (cNodeHierarchy*)resource;
    if (resource) {
        objectSetSize(this, 101.0f);
        cModelInstance* model = new cModelInstance(mpResource, this, 0);
        mpModel = model;
        model->mVisibleFlags |= 0x20;
    }
    mOwnsResource = flag;
}

extern "C" void objectUpdateSizeRatio(cSkydome* object) {
    if (object->mpResource) {
        object->mRatio = object->mSize / object->mpResource->mSize;
    } else {
        object->mRatio = 1.0f;
    }
}

extern "C" void objectSetSize(cSkydome* object, f32 size) {
    object->mSize = size;
    objectUpdateSizeRatio(object);
}

#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/cHardwarePad.h"

extern "C" cSkydome* modelFileLoad(const char* directory, const char* name) {
    int file = openGameFile(directory, name, 1);
    if (file < 0) {
        return 0;
    }
    cChunkHeader header;
    int reader = file;
    gameFileReadChunkHeader(&reader, &header);
    if (header.mTag != 0x4D4F444C) {            // 'MODL'
        return 0;
    }
    cNodeHierarchy* model = new cNodeHierarchy(file, 0, 0);
    closeGameFile(file);
    if (model) {
        strncpy(model->mName, name, 15);
        model->mName[15] = 0;
        if (strchr(model->mName, '.')) {
            *strchr(model->mName, '.') = 0;
        }
        return objectCreateFromResource(model, 1);
    }
    return 0;
}

extern "C" cSkydome* objectCreateFromResource(void* model, int flag) {
    cSkydome* object = new cSkydome(model, flag);
    return object;
}

cSkydome::~cSkydome() {
    if (mpResource) {
        if (mOwnsResource) {
            nodeHierarchyDelete(mpResource, 1);
        }
        mpResource = 0;
    }
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
    }
}

#include "game/cWorld.h"

extern volatile int gFogMode;                   // the fog mode: 0 off, 1 on (volatile: read again at each use)

extern sVector4 gAxisX;

extern sVector4 gAxisZ;

// draws the model in front of the view: its matrix is the view's position with the height scaled about mHeightHorizonPos, mirrored
// the water level when the view is, with fog and the depth update off
void cSkydome::render() {
    if ((int)*(u8*)&gAlphaTestMode != 1 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(1, 0);
    }
    cModelInstance* model = mpModel;
    if (model) {
        sMatrix matrix;
        psCopyVec4(&matrix.mRow[0], &gAxisX);
        psCopyVec4(&matrix.mRow[1], &gAxisY);
        psCopyVec4(&matrix.mRow[2], &gAxisZ);
        sVector4* position = &matrix.mRow[3];
        psCopyVec4(position, (const u8*)gCurrentView + 0x2F0);
        if (mbHeightAdjust) {
            f32 height = position->y - mHeightHorizonPos;
            if (height >= 0.0f) {
                height = height * mHeightFactorUp;
            } else {
                height = height * mHeightFactorDown;
            }
            position->y = height + mHeightHorizonPos;
        }
        if (gCurrentView->mbMirroredAtWater == 1) {
            f32 water = ((cWorld*)gWorldInstance)->mWaterLevel;
            position->y = water - (position->y - water);
        }
        modelPlaceAtMatrixScaled(model, &matrix, mRatio);
        modelPlaceJointsScaled(model, mRatio);
        modelBeginDrawState(0);
        drawStateSetDepthUpdate(0);
        drawStateSetDepthTest(0);
        if (gAlphaLevel != 0xFF) {
            gAlphaLevel = 0xFF;
        }
        u8 blendFlag = gJointViewPlaneTest;
        int fog = gFogMode;
        if (fog) {
            drawStateSetFogMode(0);
        }
        gJointViewPlaneTest = 0;
        modelDrawJoints((cAnimatedModel*)model, 0, 0);
        gJointViewPlaneTest = blendFlag;
        if (fog != gFogMode) {
            drawStateSetFogMode(fog);
        }
        drawStateSetDepthUpdate(1);
        drawStateSetDepthTest(1);
        modelEndDrawState();
    }
}

void* cSkydome::operator new(unsigned long size) {
    return heapAlloc(size, gCurrentMemoryFrame, 10);
}

void cSkydome::operator delete(void*) {}

void* __vt__14cAnimatedModel[12] = {
    0, 0, (void*)animatedModelDestruct, (void*)modelPlaceJoints, (void*)animatedModelGetAnimatedModel, (void*)modelInstanceReturnFalse,
    (void*)animatedModelGetAnim, (void*)animatedModelAdvanceAnimation, (void*)animatedModelStartAnimationDelayed,
    (void*)animatedModelQueueAnimation, (void*)animatedModelStartAnimation, 0,
};
