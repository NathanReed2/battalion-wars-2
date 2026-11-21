// Animation blending: a tree of blend nodes that yields (clip, time, weight) entries (five pooled node classes),
// the channels and blends, and the animation state.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
class cBlendNode;
struct sAnimPose;
struct sItemList;

// Two small track records; their records are 0x14 bytes each.
struct sTrackHeader {
  void* mpVtable;
  u32 mFlags;
  u32 mCount;
  void* mpRecords;
};

struct sItemList;

// The entry of the animation table that makes a clip's blend node (vtable; 'table' is the list the entries are in, 'pose' the
// controller's sAnimPose that holds the clip set).
class cAnimClipEntry {
public:
    virtual cBlendNode* createBlendNode(int* cursor, f32* values, f32 time, sAnimPose* pose, sItemList* table);                // plays the clip
    virtual cBlendNode* createStretchedBlendNode(int* cursor, f32* values, f32 time, f32 stretch, sAnimPose* pose, sItemList* table);   // stretched
    static void* operator new(unsigned long size);   // defined after the headers

  u32 mFlags;
  u32 mCount;
  void* mpRecords;
  f32 mDuration;
  int mAnimId;
};

// The entry that blends the nodes of two other entries
class cAnimBlendEntry {
public:
    virtual cBlendNode* createBlendNode(int* cursor, f32* values, f32 time, sAnimPose* pose, sItemList* table);
    static void* operator new(unsigned long size);   // defined after the headers

  u32 mFlags;
  u32 mCount;
  void* mpRecords;
  u32 mFirst;                          // the table indices of the two entries
  u32 mSecond;
  f32 mStart;
};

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

inline void* cAnimClipEntry::operator new(unsigned long size) {
    return heapAlloc(size, gCurrentMemoryFrame, 4);
}

inline void* cAnimBlendEntry::operator new(unsigned long size) {
    return heapAlloc(size, gCurrentMemoryFrame, 4);
}

extern cLog* gActiveLog;                  // active log

// The animation table's entries make the blend node of a clip.
class sAnimTableEntry {
public:
    virtual cBlendNode* createBlendNode(int* cursor, f32* values, f32 time, sAnimPose* pose, sItemList* table);
    virtual cBlendNode* createStretchedBlendNode(int* cursor, f32* values, f32 time, f32 stretch, sAnimPose* pose, sItemList* table);
};

// A list of words with its length.
struct sItemList {
  u8 pad_00[4];
  u32 mCount;
  u32* mpItems;
};

// The clip a play request names (animClipPlayInit).
struct sClipPlay {
  u32 mFlags;
  int mNext;
  f32 mBlend;
  f32 mStart;
  f32 mEnd;
};

void blendNodeCreateFreelists(u32 a, u32 b, u32 c, u32 d, u32 e) {
    blendAnimationCreateFreelist(a);
    animationStretchBlendCreateFreelist(a);
    blend2NodesStretchContinuousCreateFreelist(b);
    blend2NodesContinuousCreateFreelist(c);
    blendTransitionCreateFreelist(d);
    blendTransitionStretchCreateFreelist(e);
}

void blendNodeDestroyFreelists() {
    blendAnimationDestroyFreelist();
    animationStretchBlendDestroyFreelist();
    blend2NodesStretchContinuousDestroyFreelist();
    blend2NodesContinuousDestroyFreelist();
    blendTransitionDestroyFreelist();
    blendTransitionStretchDestroyFreelist();
}

extern "C" f32 weightsCalcSum(u32 count, const f32* weights) {
    f32 sum = 0.0f;
    for (u32 i = 0; i < count; i++) {
        sum += weights[i];
    }
    return sum;
}

extern "C" void weightsCalcPrefixFractions(u32 count, const f32* weights, f32* fractions) {
    if (count > 1) {
        for (u32 i = count - 1; i != 0; i--) {
            fractions[i - 1] = weights[i - 1] / weightsCalcSum(i, weights);
        }
        fractions[0] = 1.0f;
    }
    fractions[count - 1] = weights[count - 1];
}

extern "C" bool blendEntriesFind(void*, u32* index, const sBlendEntry* needle, const sBlendEntry* list, u32 count) {
    for (u32 i = 0; i < count; i++) {
        if (needle->mId == list->mId && std::fabs(list->mTime - needle->mTime) < 0.001f) {
            *index = i;
            return true;
        }
        list++;
    }
    return false;
}

extern "C" void blendEntriesMergeAdd(void* self, u32* count, sBlendEntry* out, u32 inCount, sBlendEntry* entries, u32 max) {
    for (u32 i = 0; i < inCount; i++) {
        u32 index;
        sBlendEntry* in = &entries[i];
        if (blendEntriesFind(self, &index, in, out, *count)) {
            out[index].mWeight += in->mWeight;
            if (out[index].mWeight > 1.0f) {
                out[index].mWeight = 1.0f;
            }
        } else if (*count < max) {
            sBlendEntry* entry = out + *count;
            entry->mId = in->mId;
            entry->mTime = in->mTime;
            entry->mWeight = in->mWeight;
            (*count)++;
        }
    }
}

extern "C" u32 blendEntriesMix(void* self, u32* count, sBlendEntry* entries, u32 n, sBlendEntry* in, f32 weightIn, f32 weightOut, u32 max) {
    if (weightOut == 0.0f) {
        *count = 0;
    }
    if (weightIn == 0.0f) {
        return *count;
    }
    for (u32 i = 0; i < *count; i++) {
        entries[i].mWeight *= weightOut;
    }
    for (u32 i = 0; i < n; i++) {
        in[i].mWeight *= weightIn;
    }
    blendEntriesMergeAdd(self, count, entries, n, in, max);
    return *count;
}

// ---- cBlendAnimation: the pool of its nodes (named freelist "cBlendAnimation", 0x24 bytes each) ----

u32 gBlendAnimationPoolSize;                                   // nodes the pool was made for

cFreelist* gBlendAnimationPool;

u32 gBlendAnimationInUse;                                   // nodes in use

void* cBlendAnimation::operator new(unsigned long) {
    void* node = 0;
    if (gBlendAnimationPool) {
        node = freelistTake(gBlendAnimationPool, 0);
    }
    if (node) {
        gBlendAnimationInUse++;
        return node;
    }
    gActiveLog->print("Animation freelist is full, all %d items allocated, cannot allocate item", gBlendAnimationPoolSize);
    return 0;
}

void cBlendAnimation::operator delete(void* node) {
    gBlendAnimationInUse--;
    freelistRelease(gBlendAnimationPool, node);
}

// one entry: the clip at its time, weight 1
void cBlendAnimation::getBlendEntries(u32* count, sBlendEntry* entries, u32) {
    *count = 1;
    entries[0].mId = mAnimId;
    entries[0].mTime = mAnimTime;
    entries[0].mWeight = 1.0f;
}

extern "C" void blendAnimationCreateFreelist(u32 count) {
    gBlendAnimationPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x24, count, gCurrentMemoryFrame, "cBlendAnimation", 10);
    }
    gBlendAnimationPool = pool;
}

extern "C" void blendAnimationDestroyFreelist() {
    if (gBlendAnimationPool) {
        freelistDestroy(gBlendAnimationPool, 1);
        gBlendAnimationPool = 0;
    }
    gBlendAnimationPoolSize = 0;
}

extern "C" void blendAnimationInit(cBlendAnimation* node, int animId, f32 duration, f32 phase, f32 maxTime, u32 flags) {
    node->mDuration = duration;
    node->mInvDuration = 1.0f / node->mDuration;
    node->mAnimId = animId;
    node->mFlags |= flags;
    node->mMaxTime = maxTime;
    node->setPhase(phase);
}

// by seconds
void cBlendAnimation::setTimeSeconds(f32 seconds) {
    setPhase(seconds * mInvDuration);
}

// to the phase (0 to 1, more loops or stops at the end); the clip's time runs backwards with flag 1
void cBlendAnimation::setPhase(f32 phase) {
    if (mDuration == 0.0f) {
        mPhase = 0.0f;
        mTime = 0.0f;
    } else if (phase > 1.0f) {
        if (mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            mPhase = wrapped;
            mTime = wrapped * mDuration;
        } else {
            mPhase = 1.0f;
            mTime = mDuration;
        }
    } else {
        mPhase = phase;
        mTime = mPhase * mDuration;
    }
    if (mFlags & 1) {
        mAnimTime = mDuration - mTime;
    } else {
        mAnimTime = mTime;
    }
    if (mAnimTime > mMaxTime) {
        mAnimTime = mMaxTime;
    }
    if (mAnimTime < 0.0f) {
        mAnimTime = 0.0f;
    }
}

void cBlendAnimation::advancePhase(f32 delta) {
    setPhase(mPhase + delta);
}

void cBlendAnimation::advanceSeconds(f32 seconds) {
    advancePhase(seconds * mInvDuration);
}

// the two-node base (deletes its nodes)
cBlend2Nodes::~cBlend2Nodes() {
    releaseNodes();
}

// both nodes: the first as it is, the second mixed in with its weight
void cBlend2Nodes::getBlendEntries(u32* count, sBlendEntry* entries, u32 max) {
    *count = 0;
    if (mpNodeA) {
        mpNodeA->getBlendEntries(count, entries, max);
    }
    if (mpNodeB) {
        u32 n;
        sBlendEntry mixed[9];
        mpNodeB->getBlendEntries(&n, mixed, 9);
        blendEntriesMix(this, count, entries, n, mixed, mWeightB, mWeightA, max);
    }
}

cBlendNode* cBlend2Nodes::getChild(u32 index) {
    if (index == 0) {
        return mpNodeA;
    }
    if (index == 1) {
        return mpNodeB;
    }
    return 0;
}

void cBlend2Nodes::setChild(u32 index, cBlendNode* node) {
    if (index == 0) {
        mpNodeA = node;
    }
    if (index == 1) {
        mpNodeB = node;
    }
}

// both nodes are replaced by what they return
cBlendNode* cBlend2Nodes::collapse() {
    if (mpNodeA) {
        mpNodeA = mpNodeA->collapse();
    }
    if (mpNodeB) {
        mpNodeB = mpNodeB->collapse();
    }
    return this;
}

cBlendNode* cBlendNode::collapse() {
    return this;
}

f32 cBlend2Nodes::getWeightA() {
    return mWeightA;
}

f32 cBlend2Nodes::getWeightB() {
    return mWeightB;
}

// ---- cBlend2NodesStretchContinuous ("cBlend2NodesStretchContinuous", 0x28 bytes) ----

u32 gBlend2NodesStretchContinuousPoolSize;

cFreelist* gBlend2NodesStretchContinuousPool;

u32 gBlend2NodesStretchContinuousInUse;

cBlend2NodesStretchContinuous::~cBlend2NodesStretchContinuous() {
    releaseNodes();
}

void* cBlend2NodesStretchContinuous::operator new(unsigned long) {
    void* node = freelistTake(gBlend2NodesStretchContinuousPool, 0);
    if (node) {
        gBlend2NodesStretchContinuousInUse++;
        return node;
    }
    gActiveLog->print("Animation freelist is full, all %d items allocated, cannot allocate item", gBlend2NodesStretchContinuousPoolSize);
    return 0;
}

void cBlend2NodesStretchContinuous::operator delete(void* node) {
    gBlend2NodesStretchContinuousInUse--;
    freelistRelease(gBlend2NodesStretchContinuousPool, node);
}

extern "C" void blend2NodesStretchContinuousCreateFreelist(u32 count) {
    gBlend2NodesStretchContinuousPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x28, count, gCurrentMemoryFrame, "cBlend2NodesStretchContinuous", 10);
    }
    gBlend2NodesStretchContinuousPool = pool;
}

extern "C" void blend2NodesStretchContinuousDestroyFreelist() {
    gBlend2NodesStretchContinuousPoolSize = 0;
    if (gBlend2NodesStretchContinuousPool) {
        freelistDestroy(gBlend2NodesStretchContinuousPool, 1);
        gBlend2NodesStretchContinuousPool = 0;
    }
}

extern "C" void blend2NodesStretchContinuousInit(cBlend2NodesStretchContinuous* node, f32 blend, f32 phase, cBlendNode* a, cBlendNode* b, u32 flags) {
    node->mFlags |= flags;
    node->mWeightB = blend;
    node->mpNodeA = a;
    node->mpNodeB = b;
    node->mWeightA = 1.0f - node->mWeightB;
    f32 duration = node->mWeightB * (b->mDuration - a->mDuration) + a->mDuration;
    node->mDuration = duration;
    node->mInvDuration = 1.0f / duration;
    node->setPhase(phase);
}

void cBlend2NodesStretchContinuous::setTimeSeconds(f32 seconds) {
    setPhase(seconds * mInvDuration);
}

// to the phase; both nodes follow
void cBlend2NodesStretchContinuous::setPhase(f32 phase) {
    if (phase > 1.0f) {
        if (mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            mPhase = wrapped;
            mTime = wrapped * mDuration;
            mpNodeA->setPhase(phase);
            mpNodeB->setPhase(phase);
        } else {
            mPhase = 1.0f;
            mTime = mDuration;
            mpNodeA->setPhase(1.0f);
            mpNodeB->setPhase(1.0f);
        }
    } else {
        mPhase = phase;
        mTime = mPhase * mDuration;
        mpNodeA->setPhase(mPhase);
        mpNodeB->setPhase(mPhase);
    }
}

void cBlendNode::setPhase(f32) {}

// the phase moves on; both nodes follow
void cBlend2NodesStretchContinuous::advancePhase(f32 delta) {
    f32 phase = mPhase + delta;
    mPhase = phase;
    if (phase > 1.0f) {
        if (mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            mPhase = wrapped;
            mTime = mDuration * wrapped;
            mpNodeA->advancePhase(delta);
            mpNodeB->advancePhase(delta);
        } else {
            mPhase = 1.0f;
            mTime = mDuration;
            mpNodeA->setPhase(1.0f);
            mpNodeB->setPhase(1.0f);
        }
    } else {
        mTime = mDuration * phase;
        mpNodeA->advancePhase(delta);
        mpNodeB->advancePhase(delta);
    }
}

void cBlendNode::advancePhase(f32) {}

void cBlend2NodesStretchContinuous::advanceSeconds(f32 seconds) {
    advancePhase(seconds * mInvDuration);
}

// ---- cBlend2NodesContinuous ("cBlend2NodesContinuous", 0x30 bytes) ----

u32 gBlend2NodesContinuousPoolSize;

cFreelist* gBlend2NodesContinuousPool;

u32 gBlend2NodesContinuousInUse;

cBlend2NodesContinuous::~cBlend2NodesContinuous() {
    releaseNodes();
}

void* cBlend2NodesContinuous::operator new(unsigned long) {
    void* node = freelistTake(gBlend2NodesContinuousPool, 0);
    if (node) {
        gBlend2NodesContinuousInUse++;
        return node;
    }
    gActiveLog->print("Animation freelist is full, all %d items allocated, cannot allocate item", gBlend2NodesContinuousPoolSize);
    return 0;
}

void cBlend2NodesContinuous::operator delete(void* node) {
    gBlend2NodesContinuousInUse--;
    freelistRelease(gBlend2NodesContinuousPool, node);
}

extern "C" void blend2NodesContinuousCreateFreelist(u32 count) {
    gBlend2NodesContinuousPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x30, count, gCurrentMemoryFrame, "cBlend2NodesContinuous", 10);
    }
    gBlend2NodesContinuousPool = pool;
}

extern "C" void blend2NodesContinuousDestroyFreelist() {
    gBlend2NodesContinuousPoolSize = 0;
    if (gBlend2NodesContinuousPool) {
        freelistDestroy(gBlend2NodesContinuousPool, 1);
        gBlend2NodesContinuousPool = 0;
    }
}

extern "C" void blend2NodesContinuousInit(cBlend2NodesContinuous* node, f32 blend, f32 phase, f32 start, cBlendNode* a, cBlendNode* b, u32 flags) {
    node->mpNodeA = a;
    node->mpNodeB = b;
    node->mFlags |= flags;
    node->mWeightA = blend;
    node->mWeightB = 1.0f - node->mWeightA;
    node->mDuration = a->mDuration;
    node->mInvDuration = a->mInvDuration;
    if (b->mDuration == 0.0f) {
        node->mRatio = 0.0f;
    } else {
        node->mRatio = a->mDuration / b->mDuration;
    }
    if (node->mpNodeA->mDuration == 0.0f) {
        node->mNodeBPhaseOffset = 0.0f;
        node->mDuration = node->mpNodeB->mDuration;
        node->mInvDuration = node->mpNodeB->mInvDuration;
    } else {
        node->mNodeBPhaseOffset = start;
    }
    node->setPhase(phase);
}

void cBlend2NodesContinuous::setTimeSeconds(f32 seconds) {
    setPhase(seconds * mInvDuration);
}

// to the phase; node A follows, node B at the ratio of the durations (a node without duration is set by the other)
void cBlend2NodesContinuous::setPhase(f32 phase) {
    if (mDuration == 0.0f) {
        mPhase = 0.0f;
        mTime = 0.0f;
    } else if (mpNodeA->mDuration == 0.0f) {
        blendNodeSetPhaseAndChild(this, mpNodeB, phase);
    } else if (mpNodeB->mDuration == 0.0f) {
        blendNodeSetPhaseAndChild(this, mpNodeA, phase);
    } else if (phase > 1.0f) {
        if (mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            mPhase = wrapped;
            mTime = wrapped * mDuration;
            mpNodeA->setPhase(phase);
            blend2NodesContinuousSetNodeBPhase(this, phase);
        } else {
            mPhase = 1.0f;
            mTime = mDuration;
            mpNodeA->setPhase(1.0f);
            blend2NodesContinuousSetNodeBPhase(this, 1.0f);
        }
    } else {
        mPhase = phase;
        mTime = mPhase * mDuration;
        mpNodeA->setPhase(mPhase);
        blend2NodesContinuousSetNodeBPhase(this, mPhase);
    }
}

extern "C" void blendNodeSetPhaseAndChild(cBlendNode* node, cBlendNode* child, f32 phase) {
    if (phase > 1.0f) {
        if (node->mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            node->mPhase = wrapped;
            node->mTime = wrapped * node->mDuration;
            child->setPhase(phase);
        } else {
            node->mPhase = 1.0f;
            node->mTime = node->mDuration;
            child->setPhase(1.0f);
        }
    } else {
        node->mPhase = phase;
        node->mTime = node->mPhase * node->mDuration;
        child->setPhase(node->mPhase);
    }
}

void blend2NodesContinuousSetNodeBPhase(cBlend2NodesContinuous* node, f32 phase) {
    f32 offset = node->mNodeBPhaseOffset;
    f32 ratio = node->mRatio;
    f32 t = phase * ratio - offset * ratio;
    if (t < 0.0f) {
        t = 1.0f + (f32)fmod(t, 1.0);
    }
    node->mpNodeB->setPhase(t);
}

extern "C" void blend2NodesContinuousAdvanceNodeB(cBlend2NodesContinuous* node, f32 delta) {
    f32 ratio = node->mRatio;
    node->mpNodeB->advancePhase(delta * ratio);
}

// the phase moves on by 'delta'
void cBlend2NodesContinuous::advancePhase(f32 delta) {
    f32 phase;
    f32 zero = 0.0f;
    if (zero != mDuration) {
        phase = mPhase + delta;
        mPhase = phase;
        if (mpNodeA->mDuration == 0.0f) {
            blendNodeWrapPhaseAndAdvanceChild(this, mpNodeB, delta);
        } else if (mpNodeB->mDuration == 0.0f) {
            blendNodeWrapPhaseAndAdvanceChild(this, mpNodeA, delta);
        } else if (phase > 1.0f) {
            if (mFlags & 2) {
                f32 wrapped = (f32)fmod(phase, 1.0);
                mPhase = wrapped;
                mTime = mDuration * wrapped;
                mpNodeA->advancePhase(delta);
                blend2NodesContinuousAdvanceNodeB(this, delta);
            } else {
                mPhase = 1.0f;
                mTime = mDuration;
                mpNodeA->setPhase(1.0f);
                blend2NodesContinuousSetNodeBPhase(this, 1.0f);
            }
        } else {
            mTime = mDuration * phase;
            mpNodeA->advancePhase(delta);
            blend2NodesContinuousAdvanceNodeB(this, delta);
        }
    }
}

extern "C" void blendNodeWrapPhaseAndAdvanceChild(cBlendNode* node, cBlendNode* child, f32 delta) {
    f32 phase = node->mPhase;
    if (phase > 1.0f) {
        if (node->mFlags & 2) {
            f32 wrapped = (f32)fmod(phase, 1.0);
            node->mPhase = wrapped;
            node->mTime = node->mDuration * wrapped;
            child->advancePhase(delta);
        } else {
            node->mPhase = 1.0f;
            node->mTime = node->mDuration;
            child->setPhase(1.0f);
        }
    } else {
        node->mTime = node->mDuration * phase;
        child->advancePhase(delta);
    }
}

void cBlend2NodesContinuous::advanceSeconds(f32 seconds) {
    advancePhase(seconds * mInvDuration);
}

// ---- cBlendTransition ("cBlendTransition", 0x30 bytes) ----

u32 gBlendTransitionPoolSize;

cFreelist* gBlendTransitionPool;

u32 gBlendTransitionInUse;

cBlendTransition::~cBlendTransition() {
    releaseNodes();
}

void* cBlendTransition::operator new(unsigned long) {
    void* node = freelistTake(gBlendTransitionPool, 0);
    if (node) {
        gBlendTransitionInUse++;
        return node;
    }
    gActiveLog->print("Animation freelist is full, all %d items allocated, cannot allocate item", gBlendTransitionPoolSize);
    return 0;
}

void cBlendTransition::operator delete(void* node) {
    gBlendTransitionInUse--;
    freelistRelease(gBlendTransitionPool, node);
}

// node A until the transition is over (flag 8), node B once it has started (flag 4), mixed
void cBlendTransition::getBlendEntries(u32* count, sBlendEntry* entries, u32 max) {
    *count = 0;
    if (mpNodeA && !(mFlags & 8)) {
        mpNodeA->getBlendEntries(count, entries, max);
    }
    if (mpNodeB && (mFlags & 4)) {
        u32 n;
        sBlendEntry mixed[9];
        mpNodeB->getBlendEntries(&n, mixed, 9);
        blendEntriesMix(this, count, entries, n, mixed, mWeightB, mWeightA, max);
    }
}

// B takes over (flag 8): the transition is deleted and B is returned
cBlendNode* cBlendTransition::collapse() {
    mpNodeB = mpNodeB->collapse();
    if (mFlags & 8) {
        cBlendNode* b = mpNodeB;
        mpNodeB = 0;
        delete this;
        return b;
    }
    mpNodeA = mpNodeA->collapse();
    return this;
}

extern "C" void blendTransitionCreateFreelist(u32 count) {
    gBlendTransitionPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x30, count, gCurrentMemoryFrame, "cBlendTransition", 10);
    }
    gBlendTransitionPool = pool;
}

extern "C" void blendTransitionDestroyFreelist() {
    gBlendTransitionPoolSize = 0;
    if (gBlendTransitionPool) {
        freelistDestroy(gBlendTransitionPool, 1);
        gBlendTransitionPool = 0;
    }
}

extern "C" void blendTransitionInit(cBlendTransition* node, f32 rate, f32 duration, cBlendNode* a, cBlendNode* b, u32 flags) {
    node->mTime = 0.0f;
    node->mFlags |= flags;
    node->mpNodeA = a;
    node->mpNodeB = b;
    node->mDuration = duration;
    node->mInvDuration = 1.0f / node->mDuration;
    node->mTransitionFraction = rate;
    node->mWeightA = 1.0f;
    node->mWeightB = 0.0f;
    node->mTransitionPoint = node->mTransitionFraction * a->mDuration;
    if (node->mTransitionPoint > a->mDuration) {
        node->mTransitionPoint = a->mDuration;
    }
}

// time passes; A plays until the transition point (mTransitionPoint in A), then B starts and fades in (flag 4); flag 8: over
void cBlendTransition::advanceSeconds(f32 seconds) {
    if (!(mFlags & 4)) {
        if (mFlags & 0x400) {
            mFlags |= 4;
            return;
        }
        cBlendNode* a = mpNodeA;
        f32 next = a->mTime + seconds;
        if (next > a->mDuration) {
            next -= a->mDuration;
        }
        if ((next < a->mTime && a->mTime <= mTransitionPoint) || (next >= mTransitionPoint && a->mTime <= mTransitionPoint)) {
            mFlags |= 4;
            if (next > mTransitionPoint) {
                mTime = next - mTransitionPoint;
            } else {
                mTime = next + (mpNodeA->mDuration - mTransitionPoint);
            }
            mpNodeB->setTimeSeconds(0.0f);
        } else {
            a->advanceSeconds(seconds);
            return;
        }
    } else {
        mTime += seconds;
    }
    if (mTime >= mDuration) {
        mTime = mDuration;
        mFlags |= 8;
    }
    mWeightB = mTime * mInvDuration;
    if (mWeightB > 1.0f) {
        mWeightB = 1.0f;
    }
    mWeightA = 1.0f - mWeightB;
    if (!(mFlags & 0x400)) {
        mpNodeA->advanceSeconds(seconds);
    }
    if (!(mFlags & 0x400)) {
        mpNodeB->advanceSeconds(seconds);
    } else {
        mpNodeB->setTimeSeconds(0.0f);
    }
}

void cBlendNode::setTimeSeconds(f32) {}

void cBlendNode::advanceSeconds(f32) {}

cBlendTransitionStretch::~cBlendTransitionStretch() {
    releaseNodes();
}

// ---- cBlendTransitionStretch ("cBlendTransitionStretch", 0x40 bytes) ----

u32 gBlendTransitionStretchPoolSize;

cFreelist* gBlendTransitionStretchPool;

u32 gBlendTransitionStretchInUse;

void* cBlendTransitionStretch::operator new(unsigned long) {
    void* node = freelistTake(gBlendTransitionStretchPool, 0);
    if (node) {
        gBlendTransitionStretchInUse++;
        return node;
    }
    gActiveLog->print("Animation freelist is full, all %d items allocated, cannot allocate item", gBlendTransitionStretchPoolSize);
    return 0;
}

void cBlendTransitionStretch::operator delete(void* node) {
    gBlendTransitionStretchInUse--;
    freelistRelease(gBlendTransitionStretchPool, node);
}

extern "C" void blendTransitionStretchCreateFreelist(u32 count) {
    gBlendTransitionStretchPoolSize = count;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0x40, count, gCurrentMemoryFrame, "cBlendTransitionStretch", 10);
    }
    gBlendTransitionStretchPool = pool;
}

extern "C" void blendTransitionStretchDestroyFreelist() {
    gBlendTransitionStretchPoolSize = 0;
    if (gBlendTransitionStretchPool) {
        freelistDestroy(gBlendTransitionStretchPool, 1);
        gBlendTransitionStretchPool = 0;
    }
}

extern "C" void blendTransitionStretchInit(cBlendTransitionStretch* node, f32 rate, f32 duration, cBlendNode* a, cBlendNode* b) {
    node->mTime = 0.0f;
    node->mpNodeA = a;
    node->mpNodeB = b;
    node->mDurationRatio = b->mDuration / a->mDuration;
    node->mDuration = duration;
    node->mInvDuration = 1.0f / node->mDuration;
    node->mTransitionFraction = rate;
    node->mWeightA = 1.0f;
    node->mWeightB = 0.0f;
    node->mTransitionPoint = node->mTransitionFraction * a->mDuration;
    if (node->mTransitionPoint > a->mDuration) {
        node->mTransitionPoint = a->mDuration;
    }
    f32 ratio = node->mDurationRatio;
    f32 start = node->mTransitionPoint;
    f32 inverse = 1.0f / ratio;
    inverse -= 1.0f;
    node->mNodeBStartTime = start * ratio;
    node->mSpeedSlope = inverse / node->mDuration;
}

// a value read again through a reference
template <class T> static inline T valueOf(const T& value) { return value; }

// as cBlendTransition::advanceSeconds, B is started at mNodeBStartTime and runs at the ratio mSpeedSlope of the durations
void cBlendTransitionStretch::advanceSeconds(f32 seconds) {
    f32 carry = 0.0f;
    f32 overshoot = 0.0f;
    if (!(mFlags & 4)) {
        cBlendNode* a = mpNodeA;
        f32 next = a->mTime + seconds;
        if (next > a->mDuration) {
            next -= a->mDuration;
        }
        if ((next < a->mTime && a->mTime <= mTransitionPoint) || (next >= mTransitionPoint && a->mTime <= mTransitionPoint)) {
            mFlags |= 4;
            if (next > mTransitionPoint) {
                mTime = next - mTransitionPoint;
            } else {
                mTime = next + (mpNodeA->mDuration - mTransitionPoint);
            }
            carry = seconds - mTime;
            if (carry < 0.0f) {
                carry = 0.0f;
            }
            mpNodeB->setTimeSeconds(mNodeBStartTime);
        } else {
            a->advanceSeconds(seconds);
            return;
        }
    } else {
        mTime += seconds;
    }
    if (mTime >= mDuration) {
        overshoot = mTime - mDuration;
        mTime = mDuration;
        mFlags |= 8;
    }
    mWeightB = mTime * mInvDuration;
    if (mWeightB > 1.0f) {
        mWeightB = 1.0f;
    }
    mWeightA = 1.0f - mWeightB;
    f32 slope = mSpeedSlope * mTime + 1.0f;
    f32 eased = 0.5f * (1.0f + slope) * mTime;
    f32 stepA = carry + (eased - mLastEased);
    if (!(mFlags & 8)) {
        mpNodeA->advanceSeconds(stepA);
    }
    mpNodeB->advanceSeconds(mDurationRatio * (eased - valueOf(mLastEased)) + overshoot);
    mLastEased = eased;
}

// ---- the channel of the blend ----

cAnimChannel::~cAnimChannel() {
    animStateClear(&mState);
    if (mpNode) {
        delete mpNode;
        mpNode = 0;
    }
}

cFreelist* gAnimChannelPool;

u32 gAnimChannelInUse;

cFreelist* gAnimBlendPool;

u32 gAnimBlendInUse[2];

void cAnimChannel::operator delete(void* channel) {
    gAnimChannelInUse--;
    if (gAnimChannelPool) {
        freelistRelease(gAnimChannelPool, channel);
    }
}

// the node's entries
void cAnimChannel::getBlendEntries(u32* count, sBlendEntry* entries, u32 max) {
    if (mpNode) {
        mpNode->getBlendEntries(count, entries, max);
    } else {
        *count = 0;
    }
}

extern "C" void animChannelDropNode(cAnimChannel* channel) {
    if (channel->mpNode) {
        delete channel->mpNode;
        channel->mpNode = 0;
    }
}

extern "C" void animChannelAdvance(cAnimChannel* channel, f32 seconds) {
    animChannelStepWeightRamp((sAnimChannel*)channel, seconds);
    if (channel->mpNode) {
        channel->mpNode->advanceSeconds(seconds);
        channel->mpNode = channel->mpNode->collapse();
    }
    animStatePromoteQueuedClip(&channel->mState);
}

extern "C" void animChannelSetNode(cAnimChannel* channel, cBlendNode* node) {
    channel->mpNode = node;
}

extern "C" void animChannelSetTransitionNode(cAnimChannel* channel, cBlendNode* node) {
    channel->mpNode = node;
}

extern "C" void animChannelSetWeightNow(sAnimChannel* channel, f32 weight) {
    channel->mObject.mState.mWeight = weight;
    channel->mObject.mState.mTarget = weight;
    channel->mObject.mState.mRate = 0.0f;
}

extern "C" void animChannelRampWeight(sAnimChannel* channel, f32 weight, f32 seconds) {
    channel->mObject.mState.mTarget = weight;
    if (seconds > 1.0e-4f) {
        channel->mObject.mState.mRate = (channel->mObject.mState.mTarget - channel->mObject.mState.mWeight) / seconds;
    } else {
        animChannelSetWeightNow(channel, weight);
    }
}

extern "C" void animChannelStepWeightRamp(sAnimChannel* channel, f32 seconds) {
    if (channel->mObject.mState.mRate != 0.0f) {
        f32 before = channel->mObject.mState.mWeight - channel->mObject.mState.mTarget;
        channel->mObject.mState.mWeight += channel->mObject.mState.mRate * seconds;
        f32 after = channel->mObject.mState.mWeight - channel->mObject.mState.mTarget;
        if (before * after <= 0.0f) {
            channel->mObject.mState.mWeight = channel->mObject.mState.mTarget;
            channel->mObject.mState.mRate = 0.0f;
        }
    }
}

// ---- the four-channel blend ----

cAnimBlend::cAnimBlend() {
    mpChannels[0] = 0;
    mpChannels[1] = 0;
    mpChannels[2] = 0;
    mpChannels[3] = 0;
}

// the implicit destructor, frees with the pool
cAnimBlend::~cAnimBlend() {}

void cAnimBlend::operator delete(void* blend) {
    gAnimBlendInUse[0]--;
    freelistRelease(gAnimBlendPool, blend);
}

extern "C" void animBlendEvaluate(cAnimBlend* blend) {
    sBlendEntry entries[9];
    blend->getBlendEntries(&blend->mCount, entries, 9);
    for (u32 i = 0; i < blend->mCount; i++) {
        blend->mIds[i] = entries[i].mId;
        blend->mTimes[i] = entries[i].mTime;
        blend->mWeights[i] = entries[i].mWeight;
    }
    weightsCalcPrefixFractions(blend->mCount, blend->mWeights, blend->mFractions);
}

// each channel's entries, mixed in by the channel's weight (flag 0x80: added up instead)
void cAnimBlend::getBlendEntries(u32* count, sBlendEntry* entries, u32 max) {
    *count = 0;
    for (u32 i = 0; i < 4; i++) {
        cAnimChannel* channel = mpChannels[i];
        if (channel) {
            u32 n;
            sBlendEntry mixed[9];
            channel->getBlendEntries(&n, mixed, 9);
            if (n != 0) {
                if (mFlags & 0x80) {
                    blendEntriesMergeAdd(this, count, entries, n, mixed, max);
                } else {
                    f32 weight = mpChannels[i]->mState.mWeight;
                    blendEntriesMix(this, count, entries, n, mixed, weight, 1.0f - weight, max);
                }
            }
        }
    }
}

// whether the channel's weight rests at 'weight' (goal and current) and it has the flag
static inline bool restsAt(const cAnimChannel* channel, f32 weight, u32 flag) {
    if (weight == channel->mState.mTarget && weight == channel->mState.mWeight && (channel->mFlags & flag)) {
        return true;
    }
    return false;
}

extern "C" void animBlendAdvanceChannels(cAnimBlend* blend, f32 seconds) {
    for (u32 i = 0; i < 4; i++) {
        if (blend->mpChannels[i]) {
            animChannelAdvance(blend->mpChannels[i], seconds);
            if (restsAt(blend->mpChannels[i], 1.0f, 0x10)) {
                for (u32 j = 0; j < i; j++) {
                    if (blend->mpChannels[j]) {
                        delete blend->mpChannels[j];
                        blend->mpChannels[j] = 0;
                    }
                }
                blend->mpChannels[0] = blend->mpChannels[i];
                blend->mpChannels[i] = 0;
                i = 0;
            }
            if (restsAt(blend->mpChannels[i], 0.0f, 0x20)) {
                delete blend->mpChannels[i];
                blend->mpChannels[i] = 0;
            }
            if (restsAt(blend->mpChannels[i], 0.0f, 0x40)) {
                animChannelDropNode(blend->mpChannels[i]);
                blend->mpChannels[i] = 0;
            }
        }
    }
}

extern "C" void animBlendSetChannel(void* set, int index, sAnimChannel* channel) {
    cAnimBlend* blend = (cAnimBlend*)set;
    cAnimChannel* old = blend->mpChannels[index];
    if (old) {
        delete old;
    }
    blend->mpChannels[index] = (cAnimChannel*)channel;
}

f32 cBlendNode::getWeightA() {
    return 0.0f;
}

void cBlendNode::setChild(u32, cBlendNode*) {}

cBlendNode* cBlendNode::getChild(u32) {
    return 0;
}

struct sBlendAnimationHolder {
    sBlendAnimationHolder();

    cBlendAnimation mAnimation;
};

sBlendAnimationHolder::sBlendAnimationHolder() {}

extern "C" void animEntryAllocRecords(sTrackHeader* track, u32 count) {
    track->mCount = count;
    if (count == 0) {
        track->mpRecords = 0;
    } else {
        track->mpRecords = heapAlloc(count * 0x14, gCurrentMemoryFrame, 4);
    }
}

extern "C" cAnimClipEntry* animClipEntryCreate(int animId, u32 flags, u32 count, f32 duration) {
    cAnimClipEntry* track = new cAnimClipEntry;
    if (track) {
        track->mFlags = flags;
        track->mDuration = duration;
        track->mAnimId = animId;
        animEntryAllocRecords((sTrackHeader*)track, count);
    }
    return track;
}

// the length of the clip of animation 'id' in the set, 1 when there is none (as cTroopAnimationStateMachine::getAnimLength)
static inline f32 clipLength(u32 id, const sAnimClipSet* set) {
    if (id < set->mCount) {
        sAnimClip* clip = set->mpSlots[id].mpClip;
        if (clip) {
            return clip->mHasLength == 0 ? 0.0f : clip->mLength;
        }
    }
    return 1.0f;
}

cBlendNode* cAnimClipEntry::createBlendNode(int*, f32*, f32 time, sAnimPose* pose, sItemList*) {
    cBlendAnimation* node = new cBlendAnimation;
    f32 limit = 0.0f;
    if (pose) {
        limit = clipLength(mAnimId, pose->mpClips);
    }
    if (node) {
        blendAnimationInit(node, mAnimId, mDuration, time, limit, mFlags);
    }
    return node;
}

cBlendNode* cAnimClipEntry::createStretchedBlendNode(int*, f32*, f32 time, f32 stretch, sAnimPose* pose, sItemList*) {
    cAnimationStretchBlend* node = new cAnimationStretchBlend;
    f32 limit = clipLength(mAnimId, pose->mpClips);
    if (node) {
        animationStretchBlendInit(node, mDuration, time, limit, stretch, mAnimId, mFlags);
    }
    return node;
}

extern "C" cAnimBlendEntry* animBlendEntryCreate(u32 first, u32 second, f32 start, u32 flags, u32 count) {
    cAnimBlendEntry* track = new cAnimBlendEntry;
    if (track) {
        track->mFlags = flags;
        track->mFirst = first;
        track->mSecond = second;
        track->mStart = start;
        animEntryAllocRecords((sTrackHeader*)track, count);
    }
    return track;
}

// the two entries make their nodes (each takes the next value of 'values'), blended by this entry's value
cBlendNode* cAnimBlendEntry::createBlendNode(int* cursor, f32* values, f32 time, sAnimPose* pose, sItemList* table) {
    sAnimTableEntry* first = (sAnimTableEntry*)table->mpItems[mFirst];
    sAnimTableEntry* second = (sAnimTableEntry*)table->mpItems[mSecond];
    f32 mix = values[*cursor];
    *cursor = *cursor + 1;
    cBlendNode* a = first->createBlendNode(cursor, values, time, pose, table);
    cBlendNode* b = second->createBlendNode(cursor, values, time, pose, table);
    if (a == 0 || b == 0) {
        return 0;
    }
    cBlendNode* node;
    if (mFlags & 0x200) {
        cBlend2NodesStretchContinuous* stretch = new cBlend2NodesStretchContinuous;
        if (stretch) {
            blend2NodesStretchContinuousInit(stretch, mix, time, a, b, mFlags);
        }
        node = stretch;
    } else {
        cBlend2NodesContinuous* continuous = new cBlend2NodesContinuous;
        if (continuous) {
            blend2NodesContinuousInit(continuous, mix, time, mStart, a, b, mFlags);
        }
        node = continuous;
    }
    return node;
}

extern "C" void animClipPlayInit(void* handle, int flags, int next, f32 blend, f32 start, f32 end) {
    sClipPlay* play = (sClipPlay*)handle;
    play->mFlags = flags;
    play->mNext = next;
    play->mBlend = blend;
    play->mStart = start;
    play->mEnd = end;
}

extern "C" void itemListAllocItems(sItemList* list, u32 count) {
    list->mCount = count;
    list->mpItems = (u32*)heapAlloc(count * 4, gCurrentMemoryFrame, 10);
}

extern "C" void itemListSetItem(sItemList* list, u32 index, u32 value) {
    list->mpItems[index] = value;
}

extern "C" void animStateInit(sAnimState* state, void* table, u32* flags, sAnimChannel* channel) {
    state->mStatus = 1;
    state->mpTable = table;
    state->mpChannel = channel;
    state->mpFlags = flags;
    state->mClip = 0;
    state->mpNode = 0;
    state->mNextClip = 0;
    state->mpNextNode = 0;
}

extern "C" void animStateClear(sAnimState* state) {
    state->mStatus = 0;
    state->mpTable = 0;
    state->mpChannel = 0;
    state->mpFlags = 0;
    state->mClip = 0;
    state->mpNode = 0;
    state->mNextClip = 0;
    state->mpNextNode = 0;
}

extern "C" void animStateStartClip(sAnimState* state, int anim, f32* weight, f32 time) {
    int result = 0;
    animChannelDropNode((cAnimChannel*)state->mpChannel);
    sAnimTableEntry* entry = (sAnimTableEntry*)((sItemList*)state->mpTable)->mpItems[anim];
    cBlendNode* node = entry->createBlendNode(&result, weight, time, (sAnimPose*)state->mpFlags, (sItemList*)state->mpTable);
    if (node == 0) {
        state->mpNode = 0;
        state->mClip = -1;
    } else {
        animChannelSetNode((cAnimChannel*)state->mpChannel, node);
        state->mClip = anim;
        state->mStatus = 2;
        state->mpNode = node;
        state->mpNextNode = 0;
    }
}

extern "C" void animStatePromoteQueuedClip(sAnimState* state) {
    if (state->mStatus == 3 && ((cAnimChannel*)state->mpChannel)->mpNode == state->mpNextNode) {
        state->mStatus = 2;
        state->mClip = state->mNextClip;
        state->mpNode = state->mpNextNode;
        state->mpNextNode = 0;
    }
}

extern "C" void animStateStartTransition(sAnimState* state, int record, f32* weights, int keepPhase, f32 time) {
    sItemList* table = (sItemList*)state->mpTable;
    sTrackHeader* header = (sTrackHeader*)table->mpItems[state->mClip];
    if (header == 0) {
        state->mClip = -1;
        return;
    }
    sClipPlay* play = (sClipPlay*)header->mpRecords + record;
    if (play == 0) {
        state->mClip = -1;
        return;
    }
    f32 phase;
    if (play->mFlags & 0x100) {
        phase = play->mStart;
    } else if (keepPhase) {
        phase = ((cAnimChannel*)state->mpChannel)->mpNode->mPhase;
    } else {
        phase = time;
    }
    sAnimTableEntry* next = (sAnimTableEntry*)table->mpItems[play->mNext];
    if (next == 0) {
        gActiveLog->print("destination node is NULL, please tell dom!");
    }
    f32 stretch = play->mEnd;
    int cursor = 0;
    cBlendNode* node;
    if (stretch == 1.0f) {
        node = next->createBlendNode(&cursor, weights, 0.0f, (sAnimPose*)state->mpFlags, (sItemList*)state->mpTable);
    } else {
        node = next->createStretchedBlendNode(&cursor, weights, 0.0f, stretch, (sAnimPose*)state->mpFlags, (sItemList*)state->mpTable);
    }
    if (node == 0) {
        state->mClip = -1;
        return;
    }
    cBlendNode* blend;
    if (play->mFlags & 0x200) {
        cBlendTransitionStretch* stretched = new cBlendTransitionStretch;
        if (stretched) {
            blendTransitionStretchInit(stretched, phase, play->mBlend, ((cAnimChannel*)state->mpChannel)->mpNode, node);
        } else {
            state->mClip = -1;
        }
        blend = stretched;
    } else {
        cBlendTransition* fade = new cBlendTransition;
        blend = fade;
        if (fade) {
            blendTransitionInit(fade, phase, play->mBlend, ((cAnimChannel*)state->mpChannel)->mpNode, node, (play->mFlags & 0x400) ? 0x400 : 0);
        } else {
            state->mClip = -1;
        }
    }
    if (blend) {
        animChannelSetTransitionNode((cAnimChannel*)state->mpChannel, blend);
    }
    state->mStatus = 3;
    state->mNextClip = play->mNext;
    state->mpNextNode = node;
}
