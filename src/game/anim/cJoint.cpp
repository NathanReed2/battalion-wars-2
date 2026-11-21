// The joint tree and its pools "Joints": cJoint. Its own file: __vt__6cJoint comes before the
// derived __vt__10cAnimJoint, base first, which one file cannot give; cAnimJoint is game/anim/cAnimJoint.cpp.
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
#include "game/cWeapon.h"
#include "game/cDestroyableObject.h"
#include "game/fxMath.h"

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

// ---- the joints ----

cFreelist* gJointFreelists[4];                         // the freelists of the three joint classes

u32 gJointIdCounter;                                   // joints made since the pool was built (each joint's id)

u32 gAnimJointIdCounter;                                   // "FW Anim Joints" made so far (each joint's id)

extern u8 gAlphaCompareReference;

cFreelist* freelistGetByIndex(int index) {
    return gJointFreelists[index];
}

void* cJoint::operator new(unsigned long) {
    return freelistTake(gJointFreelists[0], 0);
}

void cJoint::operator delete(void* joint) {
    freelistRelease(gJointFreelists[0], joint);
}

extern "C" void quaternionToRotationMatrix(sVector4* m, const sQuaternion* q);

extern "C" void jointPlaceAgainstParent(cJoint* joint, const void* parent) {
    const sMatrix* parentMatrix = static_cast<const sMatrix*>(parent);
    joint->mLocalPosition.w = 1.0f;
    if (joint->mRotationW == 1.0f) {
        psCopyRows3XformRowZwFirst(&joint->mTransform, &joint->mLocalPosition, parentMatrix);
    } else {
        sMatrix local;
        quaternionToRotationMatrix(local.mRow, reinterpret_cast<const sQuaternion*>(&joint->mRotationX));
        psCopyVec4(&local.mRow[3], &joint->mLocalPosition);
        matrixMultiply(&joint->mTransform, &local, parentMatrix);
    }
}

// the offset through psXformPoint
extern "C" void jointUpdateWorldSphere(cJoint* joint) {
    sContactInfo* info = joint->mpInfo;
    if (info && info->mSphereRadius > 0.0f) {
        psXformPoint(&joint->mSphere, info->pad_40, &joint->mTransform);
        joint->mSphere.w = info->mSphereRadius;
    } else {
        psCopyVec4(&joint->mSphere, &joint->mTransform.mRow[3]);
        joint->mSphere.w = 0.0f;
    }
}

// places the joint against its parent's matrix
void cJoint::placeAgainstParent(const void* parent) {
    jointPlaceAgainstParent(this, parent);
    jointUpdateWorldSphere(this);
}

// scales the joint's radius when the joint has a definition
extern "C" void jointPlaceAgainstParentScaled(cJoint* joint, const void* parent, f32 scale) {
    jointPlaceAgainstParent(joint, parent);
    jointUpdateWorldSphere(joint);
    if (joint->mpInfo) {
        f32 weight = joint->mSphere.w;
        if (weight > 0.0f) {
            joint->mSphere.w = weight * scale;
        }
    }
}

extern "C" void jointTreePlace(cJoint* joint, const void* parent) {
    for (cJoint* j = joint; j; j = j->next()) {
        j->placeAgainstParent(parent);
        if (j->child()) {
            jointTreePlace(j->child(), &j->mTransform);
        }
    }
}

// 'counter' counts the joints placed
extern "C" void jointTreePlaceLimited(cJoint* joint, const void* parent, u32 limit, u32* counter) {
    for (cJoint* j = joint; j && *counter < limit; j = j->next()) {
        (*counter)++;
        j->placeAgainstParent(parent);
        if (j->child()) {
            jointTreePlaceLimited(j->child(), &j->mTransform, limit, counter);
        }
    }
}

extern "C" void jointTreePlaceScaled(cJoint* joint, const void* parent, f32 scale) {
    for (cJoint* j = joint; j; j = j->next()) {
        jointPlaceAgainstParentScaled(j, parent, scale);
        if (j->child()) {
            jointTreePlaceScaled(j->child(), &j->mTransform, scale);
        }
    }
}

extern "C" void polynodeDrawBlock(sContactInfo* info, const sMatrix* matrix, const cAnimatedModel* model, u32 packed);   // cNodeHierarchy: draws the body (record index in the top byte of packed)

extern u8 gJointViewPlaneTest;

// n . p over xyz for a plane's normal and a point: the xy pairs by psDotXyPairs, the z product in C
static inline f32 planeNormalDot(const f32* plane, const sVector4* point) {
    f32 bz, az;
    az = plane[2];
    bz = point->z;
    return az * bz + psDotXyPairs(psLoadPair(plane), psLoadPair(point));
}

// the draw call for one joint with a body: the filter, the enabled record, the frustum (mode 1) and the plane of the view decide; bit 2 of the
// word marks a joint behind the plane of the view or of a model with bit 1 of mVisibleFlags
static inline void submitJoint(cJoint* joint, const sJointQuery* query, u32 mode, const cAnimatedModel* model, int noModel) {
    if (joint->mpInfo) {
        u32 bits = 0;
        if (!query->mpFilter || query->mpFilter(joint, query->mpData)) {
            if (joint->mpInfo->mRecords[query->mRecord].mEnabled) {
                if (mode != 1 || frustumClassifySphere(((sLockedCache*)OS_CACHE_BASE)->getFrustum(), &joint->mSphere)) {
                    if (gJointViewPlaneTest) {
                        int hidden = noModel ? 0 : (model->mVisibleFlags >> 1) & 1;
                        if (hidden || (planeNormalDot(gCurrentView->mPlane, &joint->mSphere) - gCurrentView->mPlane[3] - joint->mSphere.w > 0.0f) == 0) {
                            bits |= 4;
                        }
                    }
                    u32 word = query->mRecord << 24;
                    word |= bits;
                    word |= query->mLights << 16;
                    polynodeDrawBlock(joint->mpInfo, &joint->mTransform, model, word);
                }
            }
        }
    }
}

extern "C" void jointTreeSubmit(cJoint* joint, const sJointQuery* query, u32 mode, const cAnimatedModel* model) {
    int noModel = model == 0;
    for (cJoint* j = joint; j; j = j->next()) {
        if (j->mpInfo) {
            submitJoint(j, query, mode, model, noModel);
        }
        jointTreeSubmit(j->child(), query, mode, model);
    }
}

extern "C" sContactNode* contactNodeFindFirstJoint(sContactNode* root, u16* kind) {
    *kind = 0;
    for (cJoint* joint = static_cast<cJoint*>(root->mpSecond); joint; joint = joint->next()) {
        if (joint->mpInfo) {
            u16 type = joint->mpInfo->mKind;
            if (type == 1 || type == 0x96 || type == 0x97 || type == 0x1F) {
                *kind = type;
                return joint;
            }
        }
    }
    return 0;
}

extern "C" void jointTreeSetVisible(cJoint* head, int show, int recurse) {
    cJoint* joint = head;
    while (joint) {
        if (show) {
            joint->mFlags = head->mFlags & ~1;
        } else {
            joint->mFlags = head->mFlags | 1;
        }
        if (recurse) {
            if (joint->child()) {
                jointTreeSetVisible(joint->child(), show, recurse);
            }
            joint = joint->next();
        } else {
            joint = 0;
        }
    }
}

// skip = matches in the child subtrees to pass over first
extern "C" cJoint* jointFindByKind(cJoint* joint, u32 kind, u8 skip) {
    for (cJoint* j = joint; j; j = j->next()) {
        if (j->mpInfo && kind == j->mpInfo->mKind) {
            return j;
        }
        if (j->child()) {
            cJoint* found = jointFindByKind(j->child(), kind, 0);
            if (found) {
                if (skip == 0) {
                    return found;
                }
                skip--;
            }
        }
    }
    return 0;
}

extern "C" cJoint* jointTreeFindByKind(cJoint* joint, u32 kind, u32 count, u8* counter) {
    cJoint* j = joint;
    u8 local;
    if (counter == 0) {
        local = 0;
        counter = &local;
    }
    for (; j; j = j->next()) {
        if (j->mpInfo && kind == j->mpInfo->mKind) {
            if (*counter >= count) {
                return j;
            }
            (*counter)++;
        }
        if (j->child()) {
            cJoint* found = jointTreeFindByKind(j->child(), kind, count, counter);
            if (found) {
                return found;
            }
        }
    }
    return 0;
}

extern "C" cJoint* jointFindChildByKind(cJoint* parent, u32 kind) {
    for (cJoint* joint = parent->child(); joint; joint = joint->next()) {
        if (kind == joint->mpInfo->mKind) {
            return joint;
        }
    }
    return 0;
}

extern "C" sContactInfo* jointReplaceByDefinition(cJoint* joint, cJoint* parent, sContactInfo* def) {
    sContactInfo* old = 0;
    if (joint->child()) {
        delete joint->child();
    }
    cJoint* made = new cJoint(def);
    if (made) {
        old = joint->mpInfo;
        joint->mpInfo = made->mpInfo;
        joint->mpSecond = made->mpSecond;
        made->mpSecond = 0;
        delete made;
    }
    joint->placeAgainstParent(&parent->mTransform);
    return old;
}

extern const sQuaternion kQuaternionIdentity;

extern sVector4 gZeroVector4;

extern sVector4 gAxisW;

// the matrix and sphere copies psCopyMtx44 / psCopyVec4HiFirst
// a joint for a definition (or the neutral one: no rotation, the origin, an empty sphere)
cJoint::cJoint(sContactInfo* def) {
    mSerial = gJointIdCounter++;
    if (gJointIdCounter > 0xD0000000) {
        gJointIdCounter = 0;
    }
    psCopyMtx44(&mTransform, &gIdentityMatrix);
    mpInfo = def;
    mUserIndex = 0xFF;
    if (def) {
        const f32* rotation = reinterpret_cast<const f32*>(def->mBlockA);       // the definition's four rotation floats
        mRotationX = rotation[0];
        mRotationY = rotation[1];
        mRotationZ = rotation[2];
        mRotationW = rotation[3];
        psCopyVec4(&mLocalPosition, &def->mOffset);
        psCopyVec4HiFirst(&mSphere, def->pad_40);
        mLocalPosition.w = 1.0f;
    } else {
        mRotationX = kQuaternionIdentity.x;
        mRotationY = kQuaternionIdentity.y;
        mRotationZ = kQuaternionIdentity.z;
        mRotationW = kQuaternionIdentity.w;
        psCopyVec4(&mLocalPosition, &gAxisW);
        psCopyVec4(&mSphere, &gZeroVector4);
    }
    mJointType = 0;
    mFlags = 0;
}

// copy of a joint
cJoint::cJoint(cJoint& other) {
    mSerial = gJointIdCounter++;
    if (gJointIdCounter > 0xD0000000) {
        gJointIdCounter = 0;
    }
    mUserIndex = other.mUserIndex;
    psCopyMtx44(&mTransform, &other.mTransform);
    mpInfo = other.mpInfo;
    mRotationX = other.mRotationX;
    mRotationY = other.mRotationY;
    mRotationZ = other.mRotationZ;
    mRotationW = other.mRotationW;
    psCopyVec4(&mLocalPosition, &other.mLocalPosition);
    psCopyVec4HiFirst(&mSphere, &other.mSphere);
    mLocalPosition.w = 1.0f;
    mJointType = 0;
    mFlags = 0;
}

extern "C" cJoint* jointTreeCreateFromDefinition(sContactInfo* def, int follow) {
    cJoint* joint = 0;
    if (follow) {
        joint = new cFWAnimJoint(def);
    }
    if (!joint && !def->mTrackCount) {
        joint = new cJoint(def);
    }
    if (!joint) {
        joint = new cAnimJoint(def);
    }
    if (joint) {
        for (sContactInfo* record = def->mpNext; record; record = record->mpSibling) {
            cJoint* child = jointTreeCreateFromDefinition(record, follow);
            if (!child) {
                break;
            }
            if (!joint->mpSecond) {
                joint->mpSecond = child;
            } else {
                sContactNode* last = joint->mpSecond;
                while (last->mpFirst) {
                    last = last->mpFirst;
                }
                last->mpFirst = child;
            }
            child->mpFirst = 0;
        }
    }
    return joint;
}

extern "C" void jointTreeUnlinkAndDelete(cJoint* joint, cJoint* parent) {
    cJoint* child = joint->child();
    while (child) {
        cJoint* next = child->next();
        jointTreeUnlinkAndDelete(child, joint);
        child = next;
    }
    if (parent) {
        cJoint* it = parent->child();
        if (it == joint) {
            parent->mpSecond = it->mpFirst;
            joint->mpFirst = 0;
        } else {
            while (it) {
                cJoint* next = it->next();
                if (next == joint) {
                    it->mpFirst = joint->mpFirst;
                    joint->mpFirst = 0;
                    break;
                }
                it = next;
            }
        }
    }
    delete joint;
}

// marks the memory as freed
cJoint::~cJoint() {
    if (&mSerial) {
        mSerial = 0xDEADBEEF;
    }
}

extern "C" int jointCreateFreelist(u32 count) {
    gJointIdCounter = 0;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x90, count, 1, "Joints", 10);
    }
    gJointFreelists[0] = pool;
    if (pool) {
        return 1;
    }
    return 0;
}

extern "C" void jointDeleteCallback(cJoint* joint) {
    delete joint;
}

extern "C" void jointDestroyFreelist() {
    if (gJointFreelists[0]) {
        freelistForEach(gJointFreelists[0], (cFreelistVisitor)jointDeleteCallback, 0);
        freelistDestroy(gJointFreelists[0], 1);
        gJointFreelists[0] = 0;
    }
}

extern "C" void jointSubmit(cJoint* joint, const sJointQuery* query, u32 mode, const cAnimatedModel* model) {
    submitJoint(joint, query, mode, model, model == 0);
}
