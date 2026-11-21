// The object instances ("Object Instances") and the model's joints, lights and detail level.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimChannel.h"
#include "game/cWorld.h"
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
#include "game/cFWAnimJoint.h"
#include "game/cModelInstance.h"
#include "game/cNodeHierarchy.h"
#include "game/drawState.h"
#include "game/cWorldQuadtree.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleRig.h"
#include "game/cDestroyableObject.h"

// defined in the other animation files
extern u32 gAnimJointIdCounter;

extern cViewer* gCurrentView;                  // the current view

u8 sForcedDetailLevel = -1;

extern u8 gAlphaLevel;

cFreelist* gObjectInstancePool;

u8 gModelLodLevel;

f32 gModelLodDistance;

f32 gModelLodLevelDistance;

extern sVector4 gZeroVector4;

// ---- the animated model base ----

extern u8 gDrawPass;

extern u8 gAlphaLevel;

extern cFreelist* gObjectInstancePool;                     // "Object Instances"

extern void* __vt__14cModelInstance[12];              // the vtable of cModelInstance (defined at the end of the file)

extern sVector4 gZeroVector4;

extern "C" {
void quadtreeRemoveObject(void* object);
void quadtreeStoreObjectData(void* object);
}

void* cModelInstance::operator new(unsigned long) {
    return freelistTake(gObjectInstancePool, 0);
}

extern "C" void objectInstanceRelease(void* model) {
    freelistRelease(gObjectInstancePool, model);
}

// the identity through psCopyMtx44
cModelInstance::cModelInstance(void* owner) {
    mpNode = 0;
    mVisibleFlags = 0;
    mVisibleCode = 2;
    psCopyVec4(&pad_40[0], &gZeroVector4);
    mpOwner = owner;
    mpResource = 0;
    memset(mWorldEntry, 0, 0x20);
    memset(&mDetailLevelView0, 0, 4);
    mDetailLevelBias = 0;
    psCopyMtx44(mMatrix, &gIdentityMatrix);
    mpLights[0] = 0;
    mpLights[1] = 0;
    mpFirstJoint = (cModelNode*)modelFindFirstKindJoint(this);
}

cModelInstance::cModelInstance(const cNodeHierarchy* resource, void* owner, int flag) {
    mVisibleFlags = 0;
    mVisibleCode = 2;
    sContactInfo* tree = reinterpret_cast<sContactInfo*>(resource->mpTree);
    gAnimJointIdCounter = 0;
    mpNode = (cModelNode*)jointTreeCreateFromDefinition(tree, flag);
    int found = jointFindByKind((cJoint*)mpNode, 0x20, 0) != 0;
    if (found) {
        mVisibleFlags |= 1;
    } else {
        mVisibleFlags &= ~1;
    }
    psCopyVec4HiFirst(&pad_40[0], resource);
    mpOwner = owner;
    mpResource = 0;
    modelSetResourceOnce(this, (cNodeHierarchy*)resource);
    memset(mWorldEntry, 0, 0x20);
    memset(&mDetailLevelView0, 0, 4);
    mDetailLevelBias = 0;
    psCopyMtx44(mMatrix, &gIdentityMatrix);
    mpLights[0] = 0;
    mpLights[1] = 0;
    mpFirstJoint = (cModelNode*)modelFindFirstKindJoint(this);
}

// the identity through psCopyMtx44, the sphere psCopyVec4HiFirst
// The node is __restrict
cModelInstance::cModelInstance(const cJoint* __restrict node, void* owner) {
    int found;
    mVisibleFlags = 0;
    mVisibleCode = 2;
    sContactInfo* info = node->mpInfo;
    sVector4& box = *reinterpret_cast<sVector4*>(pad_40);
    if (info) {
        psCopyVec4HiFirst(&box, &info->pad_40[0]);
    } else {
        box.x = box.y = box.z = box.w = 0.0f;
    }
    mpOwner = owner;
    mpResource = 0;
    switch (node->mJointType) {
    case 0:                                         // the copy constructors take the joint non-const
        mpNode = (cModelNode*)new cJoint(*const_cast<cJoint*>(node));
        break;
    case 1:
        mpNode = (cModelNode*)new cAnimJoint(*const_cast<cJoint*>(node));
        break;
    case 2:
        mpNode = (cModelNode*)new cFWAnimJoint(*const_cast<cJoint*>(node));
        break;
    default:
        mpNode = 0;
        break;
    }
    found = 0;
    if (mpNode && jointFindByKind((cJoint*)mpNode, 0x20, 0)) {
        found = 1;
    }
    if (found) {
        mVisibleFlags |= 1;
    } else {
        mVisibleFlags &= ~1;
    }
    memset(mWorldEntry, 0, 0x20);
    memset(&mDetailLevelView0, 0, 4);
    mDetailLevelBias = 0;
    psCopyMtx44(mMatrix, &gIdentityMatrix);
    mpLights[0] = 0;
    mpLights[1] = 0;
    mpFirstJoint = (cModelNode*)modelFindFirstKindJoint(this);
}

// the destructor, delete flag in 'flag'
extern "C" cModelInstance* objectInstanceDestruct(cModelInstance* model, int flag) {
    if (model) {
        // vptr by hand: the destructor is still a C function (objectInstanceDestruct)
        *(void**)((u8*)model + 0x90) = __vt__14cModelInstance;
        quadtreeRemoveObject(model->mWorldEntry);
        if (model->mpNode) {
            cModelNode* node = model->mpNode;
            model->mpNode = 0;
            model->mpFirstJoint = 0;
            jointTreeUnlinkAndDelete((cJoint*)node, 0);
        }
        if (flag > 0) {
            objectInstanceRelease(model);
        }
    }
    return model;
}

extern "C" int modelSetResourceOnce(cModelInstance* model, cNodeHierarchy* resource) {
    if (model->mpResource == 0) {
        model->mpResource = resource;
        if (resource && resource->mbTranslucent) {
            model->mVisibleFlags |= 4;
        } else {
            model->mVisibleFlags &= ~4;
        }
        return 1;
    }
    model->mVisibleFlags &= ~4;
    return 0;
}

extern "C" void modelDeleteJointTree(cModelInstance* model) {
    delete (cJoint*)model->mpNode;
    model->mpNode = 0;
    model->mpFirstJoint = 0;
}

extern "C" sContactNode* modelFindFirstKindJoint(cModelInstance* model) {
    u16 kind;
    if (model->mpNode) {
        return contactNodeFindFirstJoint((sContactNode*)model->mpNode, &kind);
    }
    return 0;
}

extern "C" sContactNode* collisionShapeGetTree(sCollisionShape* shape, u16* kind) {
    sContactNode* joint = shape->mpTree;
    if (joint) {
        sContactInfo* def = joint->mpInfo;
        if (def) {
            *kind = def->mKind;
        }
    }
    return shape->mpTree;
}

extern "C" int objectInstanceCreateFreelist(u32 count) {
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x98, count, 1, "Object Instances", 10);
    }
    gObjectInstancePool = pool;
    if (pool) {
        return 1;
    }
    return 0;
}

extern "C" void objectInstanceDeleteCallback(cModelInstance* model) {
    delete model;
}

extern "C" void objectInstanceDestroyFreelist() {
    if (gObjectInstancePool) {
        freelistForEach(gObjectInstancePool, (cFreelistVisitor)objectInstanceDeleteCallback, 0);
        freelistDestroy(gObjectInstancePool, 1);
        gObjectInstancePool = 0;
    }
    drawQueueReset();
}

extern "C" void modelPlaceJointsLimited(cModelInstance* model, u32 limit) {
    u32 counter = 0;
    if (model->mpNode) {
        int type = ((cJoint*)model->mpNode)->mJointType;
        if (type == 2 && model->getModelAnim()) {
            jointTreePlaceFromAnimPoseLimited((cJoint*)model->mpNode, model, model->getModelAnim(), limit, &counter);
        } else {
            jointTreePlaceLimited((cJoint*)model->mpNode, model, limit, &counter);
        }
    }
}

// slot 4 of the base (none)
extern "C" sModelAnim* modelInstanceGetAnim(cModelInstance*) {
    return 0;
}

// slot 1
extern "C" void modelPlaceJoints(cModelInstance* model) {
    if (model->mpNode) {
        int type = ((cJoint*)model->mpNode)->mJointType;
        if (type == 2 && model->getModelAnim()) {
            jointTreePlaceFromAnimPose((cJoint*)model->mpNode, model, model->getModelAnim());
        } else {
            jointTreePlace((cJoint*)model->mpNode, model);
        }
    }
}

extern "C" void modelPlaceJointsScaled(cModelInstance* model, f32 scale) {
    if (model->mpNode) {
        jointTreePlaceScaled((cJoint*)model->mpNode, model, scale);
    }
}

// the offset through psXformPoint
extern "C" void modelPlaceAtMatrix(cModelInstance* model, const sMatrix* matrix) {
    psCopyMtx44(model->mMatrix, matrix);
    if (model->mLocalRadius > 0.0f) {
        psXformPoint(model->mWorldEntry, model->pad_40, matrix);
        model->mBoundingRadius = model->mLocalRadius;
    } else {
        psCopyVec4(model->mWorldEntry, &matrix->mRow[3]);
        model->mBoundingRadius = 0.0f;
    }
}

// the three rows and the radius are scaled
extern "C" void modelPlaceAtMatrixScaled(cModelInstance* model, const sMatrix* matrix, f32 scale) {
    psCopyScaleXformPoint(model->mWorldEntry, model->pad_40, model->mMatrix, matrix, scale);
}

extern "C" void modelSetShapeFlags(cModelInstance* model, u32 flags) {
    model->mShapeFlags = flags;
    if (model->mpQuadtreeCell) {
        quadtreeStoreObjectData(model->mWorldEntry);
        quadtreeCellUpdateMask(model->mpQuadtreeCell);
    }
}

// the queue's value is the query's address with the submit mode in its two low bits
extern "C" void jointSubmitQueueCallback(void* a, const sJointQuery* query) {
    u32 mode = (u32)query & 3;
    query = reinterpret_cast<const sJointQuery*>((u32)query & ~3);
    jointSubmit(static_cast<cJoint*>(a), query, mode, 0);
}

// the draw alpha read through a reference
static inline u8 alphaOf(const u8& alpha) { return alpha; }

// whether the draw is on and partly transparent (alpha neither 0 nor 0xFF); returns the on byte
extern "C" int drawIsPartlyTransparent() {
    u8 on = gDrawPass;
    if (on == 0) {
        return on;
    }
    int alpha = gAlphaLevel;
    u8 opacity = alphaOf(gAlphaLevel);
    if (alpha != 0 && opacity != 0xFF) {
        return on;
    }
    return 0;
}

extern u8 gDrawLevel;

extern u8 gDrawQueueDrawing;

extern u8 sForcedDetailLevel;

extern u8 gModelLodLevel;

extern f32 gModelLodDistance;

extern f32 gModelLodLevelDistance;

extern "C" void jointTreeQueueByViewDepth(cBucketSortQueue* queue, void (*callback)(cReflect*, int), cJoint* joint, int user, f32 bias) {
    for (; joint; joint = joint->next()) {
        if (joint->mpInfo) {
            if (!(joint->mpInfo->mAnimFlags & 1)) {
                cViewer* view = gCurrentView;
                sVector4 offset = psSub3(joint->mSphere, view->mAttach.mPosition);
                queue->add(reinterpret_cast<cReflect*>(joint), psDot3(&offset, &view->mAttach.mForward) + joint->mSphere.w * bias, user);
            } else {
                callback(reinterpret_cast<cReflect*>(joint), user);
            }
        }
        jointTreeQueueByViewDepth(queue, callback, joint->child(), user, bias);
    }
}

// the view's zoom factor and detail bias
static inline f32 zoomInverseOf(const cViewer* view) { return view->mZoomInverse; }
static inline f32 lodBiasOf(const cViewer* view) { return view->mLodBias; }
#pragma opt_propagation off
extern "C" int modelCalcDetailLevel(cAnimatedModel* model) {
    int id;
    cViewer* view;
    int level = 0;
    if (model->mpResource) {
        view = gCurrentView;
        sVector4 centre = *(sVector4*)model->mWorldEntry;
        psSubVec3From(&centre, &view->mAttach.mPosition);
        f32 distance = zoomInverseOf(view) * psDot3BzEarly(&centre, &view->mAttach.mForward);
        id = view->mId;
        while (level < 3 && distance > model->mpResource->mLodDistance[level]) {
            level++;
        }
        level += model->mDetailLevelBias;
        level += lodBiasOf(view);
        if ((s8)sForcedDetailLevel >= 0) {
            level = sForcedDetailLevel;
        }
        level = level < model->mpResource->mMaxLod ? level : model->mpResource->mMaxLod;
        level = level > 0 ? level : 0;
        (&model->mDetailLevelView0)[id] = level;
        gModelLodLevel = level;
        gModelLodDistance = distance;
        gModelLodLevelDistance = model->mpResource->mLodDistance[level];
    }
    return level;
}
#pragma opt_propagation reset

// The frustum test of the model's sphere in the view being drawn; a view whose mode is 0 does not see the model.
static inline int modelSeenInView(cAnimatedModel* model, sLockedCache* cache) {
    u32 flags = model->mFlags;
    int view = cache->getView();
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view))) {
        u32 code = flags >> (view * 2);
        code &= 3;
        if (!code) {
            return code;
        }
        return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
    }
    return frustumClassifySphere(cache->getFrustum(), (const sVector4*)model->mWorldEntry);
}

// a model without a resource box test or with bit 5 of its flags is queued by instead
extern "C" void modelDrawJoints(cAnimatedModel* model, int (*filter)(cJoint*, void*), void* data) {
    u8 flags = model->mVisibleFlags;
    if (!(flags & 0x20) && !gDrawQueueDrawing && ((flags & 4) || gAlphaLevel != 0xFF)) {
        modelQueueDrawRecord(model, filter, data, (s8)gDrawLevel);
    } else if (model->mpNode) {
        sLockedCache* cache = (sLockedCache*)OS_CACHE_BASE;
        int seen;
        if (flags & 0x10) {
            seen = model->mVisibleCode;
        } else {
            seen = modelSeenInView(model, cache);
            model->mVisibleCode = seen;
            if (!seen) {
                return;
            }
        }
        u32 savedNext;
        u32 saved;
        int level = modelCalcDetailLevel(model);
        int lights = modelApplyLights(model);
        sJointQuery* query = reinterpret_cast<sJointQuery*>(cache->mJointQuery);
        query->mpFilter = filter;
        query->mFlags = 0;
        query->mpData = data;
        query->mRecord = level;
        query->mLights = lights;
        if (drawIsPartlyTransparent()) {
            saved = gxSetColorUpdateCached(0);
            savedNext = gxSetAlphaUpdateCached(0);
            jointTreeSubmit((cJoint*)model->mpNode, query, seen, model);
            gxSetColorUpdateCached(saved);
            gxSetAlphaUpdateCached(savedNext);
        }
        jointTreeSubmit((cJoint*)model->mpNode, query, seen, model);
    }
}

extern u8 gDrawQueueDrawing;

extern "C" void modelDrawJointsDepthSortedAutoDetail(cAnimatedModel* model, int (*filter)(cJoint*, void*), void* data, f32 scale) {
    modelDrawJointsDepthSorted(model, modelCalcDetailLevel(model), filter, data, scale);
}

// a model whose root joint has bit 6 is drawn elsewhere; with the overlay on, the pass runs twice
extern "C" void modelDrawJointsDepthSorted(cAnimatedModel* model, int level, int (*filter)(cJoint*, void*), void* data, f32 scale) {
    sJointQuery query;
    cJoint* root = (cJoint*)model->mpNode;
    if (!root) {
        return;
    }
    sContactInfo* info = root->mpInfo;
    if (info && (info->mAnimFlags & 0x40)) {
        modelDrawJoints(model, filter, data);
        return;
    }
    int seen = frustumClassifySphere(&gCurrentView->mFrustum, (const sVector4*)model->mWorldEntry);
    if (seen != 0 && seen >= 0 && seen < 3) {
        sVector4 offset = psSub3(*(const sVector4*)model->mWorldEntry, gCurrentView->mAttach.mPosition);
        f32 depth = psDot3(&offset, &gCurrentView->mAttach.mForward);
        f32 nearest = depth - 1.5f * model->mBoundingRadius;
        f32 farthest = depth + 1.5f * model->mBoundingRadius;
        cBucketSortQueue* queue = new cBucketSortQueue(1, (void (*)(cReflect*, int))jointSubmitQueueCallback, 0x40, nearest, farthest);
        if (queue) {
            int lights = modelApplyLights(model);
            query.mpFilter = filter;
            query.mFlags = 0;
            query.mpData = data;
            query.mRecord = level;
            query.mLights = lights;
            int user = (int)&query | seen;
            int overlay = drawIsPartlyTransparent();
            u32 saved = 1;
            u32 savedNext = 1;
            if (overlay) {
                saved = gxSetColorUpdateCached(0);
                savedNext = gxSetAlphaUpdateCached(0);
            }
            jointTreeQueueByViewDepth(queue, (void (*)(cReflect*, int))jointSubmitQueueCallback, (cJoint*)model->mpNode, user, scale);
            queue->flush(1);
            if (overlay) {
                gxSetColorUpdateCached(saved);
                gxSetAlphaUpdateCached(savedNext);
                queue->mpBuckets = 0;
                queue->takeBuckets();
                jointTreeQueueByViewDepth(queue, (void (*)(cReflect*, int))jointSubmitQueueCallback, (cJoint*)model->mpNode, user, scale);
                queue->flush(1);
            }
            queue->mpBuckets = 0;
            delete queue;
        }
    }
}

extern "C" int modelApplyLights(cAnimatedModel* model) {
    int index = 2;
    for (u32 i = 0; i < 2; i++) {
        sPointLight* light = model->mpLights[i];
        if (light) {
            int on = 0;
            if (light->mOn && light->mRange != 0.0f) {
                on = 1;
            }
            if (on) {
                pointLightLoadToGX(light, (u8)index++);
            } else {
                model->mpLights[i] = 0;
            }
        }
    }
    return index;
}

extern "C" int modelAddLight(cAnimatedModel* model, sPointLight* light) {
    for (int i = 0; i < 2; i++) {
        sPointLight* held = model->mpLights[i];
        if (held == 0 || held == light) {
            model->mpLights[i] = light;
            return 1;
        }
    }
    int worst = 0;
    f32 value = pointLightCalcReachMinusDistance(model->mpLights[0], &model->mMatrix[3]);
    f32 other = pointLightCalcReachMinusDistance(model->mpLights[1], &model->mMatrix[3]);
    if (other < value) {
        worst = 1;
        value = other;
    }
    if (pointLightCalcReachMinusDistance(light, &model->mMatrix[3]) > value) {
        model->mpLights[worst] = light;
        return 1;
    }
    return 0;
}

extern "C" int modelUpdateBelowHeightFlag(cAnimatedModel* model, int other, f32 margin) {
    const cNodeHierarchy* resource = model->mpResource;
    const sVector4* box = reinterpret_cast<const sVector4*>((const u8*)resource + 0x10);
    cAnimatedModel* object = model;
    if (other) {
        object = (cAnimatedModel*)other;
    }
    int hidden = worldIsBoxAboveWater(gWorldInstance, reinterpret_cast<const sVector4*>(object), box, resource, margin) == 0;
    if (hidden) {
        model->mVisibleFlags |= 2;
    } else {
        model->mVisibleFlags &= ~2;
    }
    return hidden;
}

// empty; its callers pass (model, value, 0)
extern "C" void modelFinishDraw(cAnimatedModel* model, f32 value, int zero) {}

// slot 3 of the base (none)
extern "C" int modelInstanceReturnFalse(cModelInstance*) {
    return 0;
}

// The C vtables of the animated model base and of cAnimatedModel, which the constructors store:
// slot 0 the destructor, then the slots cAnimatedModel.h lists.
extern "C" void modelInstanceGetAnimatedModel();                      // slot 2 of the base (scriptBindings)

extern "C" void advanceAnimation__14cModelInstanceFf();          // slot 5 of the base (cSurfaceVehicle)

void* __vt__14cModelInstance[12] = {
    0, 0, (void*)objectInstanceDestruct, (void*)modelPlaceJoints, (void*)modelInstanceGetAnimatedModel, (void*)modelInstanceReturnFalse,
    (void*)modelInstanceGetAnim, (void*)advanceAnimation__14cModelInstanceFf, (void*)modelInstanceStartAnimationDelayed, (void*)modelInstanceQueueAnimation, (void*)modelInstanceStartAnimation, 0,
};
