// The animation blend tree: nodes that yield (clip, time, weight) entries. cBlendNode defines them (five pooled
// classes, freelists named after them) and cAnimationStretchBlend; the channels and the blend of
// cAnimChannel.h share their base, and the troop animation code holds nodes through the channels (cAnimChannel::mpNode).
#ifndef GAME_CBLENDNODE_H
#define GAME_CBLENDNODE_H

#include "types.h"

class cAnimBlend;

class cAnimChannel;
class sAnimChannel;
struct sAnimState;

// One entry of a blend: the clip, its time and its weight.
struct sBlendEntry {
  u32 mId;
  f32 mTime;
  f32 mWeight;
};

// What yields blend entries (getBlendEntries): the base of the nodes, the channel and the blend.
class cBlendSource {
public:
    cBlendSource() {
        mFlags = 0;
    }
    virtual ~cBlendSource() {}
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max) {}

  u32 mFlags;
};

// Base of the blend nodes: setTimeSeconds .. advanceSeconds move it in time.
class cBlendNode : public cBlendSource {
public:
    cBlendNode() {
        mDuration = 0.0f;
        mInvDuration = 0.0f;
        mTime = 0.0f;
        mPhase = 0.0f;
    }
    virtual ~cBlendNode() {}
    virtual void setTimeSeconds(f32);
    virtual void setPhase(f32);
    virtual void advancePhase(f32);
    virtual void advanceSeconds(f32);
    virtual cBlendNode* getChild(u32 index);                               // the child of that index
    virtual void setChild(u32 index, cBlendNode* node);
    virtual cBlendNode* collapse();
    virtual f32 getWeightA();
    virtual f32 getWeightB() { return 0.0f; }

  f32 mDuration;
  f32 mInvDuration;
  f32 mTime;
  f32 mPhase;
};

// A blend node that plays one clip.
class cBlendAnimation : public cBlendNode {
public:
    cBlendAnimation() {
        mAnimId = 0;
        mAnimTime = 0.0f;
        mMaxTime = 0.0f;
    }
    virtual ~cBlendAnimation() {}               // nothing to do
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max);
    virtual void setTimeSeconds(f32 seconds);
    virtual void setPhase(f32 phase);
    virtual void advancePhase(f32 delta);
    virtual void advanceSeconds(f32 seconds);
    static void* operator new(unsigned long);
    static void operator delete(void*);

  int mAnimId;
  f32 mAnimTime;
  f32 mMaxTime;
};

// "cAnimationStretchBlend": cBlendAnimation whose steps are stretched.
class cAnimationStretchBlend : public cBlendAnimation {
public:
    virtual ~cAnimationStretchBlend();
    virtual void advancePhase(f32 delta);
    static void* operator new(unsigned long);
    static void operator delete(void*);

  f32 mStretch;
};

// A node that mixes two others: the base of the cBlend2Nodes* and cBlendTransition* nodes.
class cBlend2Nodes : public cBlendNode {
public:
    cBlend2Nodes() {
        mpNodeA = 0;
        mpNodeB = 0;
        mWeightA = 0.0f;
        mWeightB = 0.0f;
    }
    virtual ~cBlend2Nodes();
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max);
    virtual cBlendNode* getChild(u32 index);
    virtual void setChild(u32 index, cBlendNode* node);
    virtual cBlendNode* collapse();
    virtual f32 getWeightA();
    virtual f32 getWeightB();

    // both nodes are deleted together
    void releaseNodes() {
        if (mpNodeA) {
            delete mpNodeA;
            mpNodeA = 0;
        }
        if (mpNodeB) {
            delete mpNodeB;
            mpNodeB = 0;
        }
    }

  cBlendNode* mpNodeA;
  cBlendNode* mpNodeB;
  f32 mWeightA;
  f32 mWeightB;
};

// "cBlend2NodesStretchContinuous"
class cBlend2NodesStretchContinuous : public cBlend2Nodes {
public:
    virtual ~cBlend2NodesStretchContinuous();
    virtual void setTimeSeconds(f32 seconds);
    virtual void setPhase(f32 phase);
    virtual void advancePhase(f32 delta);
    virtual void advanceSeconds(f32 seconds);
    static void* operator new(unsigned long);
    static void operator delete(void*);
};

// "cBlend2NodesContinuous"
class cBlend2NodesContinuous : public cBlend2Nodes {
public:
    virtual ~cBlend2NodesContinuous();
    virtual void setTimeSeconds(f32 seconds);
    virtual void setPhase(f32 phase);
    virtual void advancePhase(f32 delta);
    virtual void advanceSeconds(f32 seconds);
    static void* operator new(unsigned long);
    static void operator delete(void*);

  f32 mRatio;
  f32 mNodeBPhaseOffset;
};

// "cBlendTransition": fades from node A to node B
class cBlendTransition : public cBlend2Nodes {
public:
    cBlendTransition() {
        mTransitionFraction = 0.0f;
        mTransitionPoint = 0.0f;
    }
    virtual ~cBlendTransition();
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max);
    virtual void advanceSeconds(f32 seconds);
    virtual cBlendNode* collapse();
    static void* operator new(unsigned long);
    static void operator delete(void*);

  f32 mTransitionFraction;
  f32 mTransitionPoint;
};

// "cBlendTransitionStretch"
class cBlendTransitionStretch : public cBlendTransition {
public:
    cBlendTransitionStretch() {
        mDurationRatio = 0.0f;
        mSpeedSlope = 0.0f;
        mLastEased = 0.0f;
        mNodeBStartTime = 0.0f;
    }
    virtual ~cBlendTransitionStretch();
    virtual void advanceSeconds(f32 seconds);
    static void* operator new(unsigned long);
    static void operator delete(void*);

  f32 mDurationRatio;
  f32 mSpeedSlope;
  f32 mLastEased;
  f32 mNodeBStartTime;
};

extern "C" {
void animChannelSetNode(cAnimChannel* channel, cBlendNode* node);
void animChannelStepWeightRamp(sAnimChannel* channel, f32 seconds);
void animStateClear(sAnimState* state);
void animStatePromoteQueuedClip(sAnimState* state);
void blend2NodesContinuousCreateFreelist(u32 count);
void blend2NodesContinuousDestroyFreelist();
void blend2NodesStretchContinuousCreateFreelist(u32 count);
void blend2NodesStretchContinuousDestroyFreelist();
void blendAnimationCreateFreelist(u32 count);
void blendAnimationDestroyFreelist();
void blendAnimationInit(cBlendAnimation* node, int animId, f32 duration, f32 phase, f32 maxTime, u32 flags);
void blendNodeSetPhaseAndChild(cBlendNode* node, cBlendNode* child, f32 phase);
void blendNodeWrapPhaseAndAdvanceChild(cBlendNode* node, cBlendNode* child, f32 delta);
void blendTransitionCreateFreelist(u32 count);
void blendTransitionDestroyFreelist();
void blendTransitionStretchCreateFreelist(u32 count);
void blendTransitionStretchDestroyFreelist();
void blend2NodesContinuousSetNodeBPhase(cBlend2NodesContinuous* node, f32 phase);
void animClipPlayInit(void* handle, int flags, int next, f32 blend, f32 start, f32 end);
void animBlendAdvanceChannels(cAnimBlend* blend, f32 seconds);
void animBlendEvaluate(cAnimBlend* blend);
void animBlendSetChannel(void* set, int index, sAnimChannel* channel);
void animChannelRampWeight(sAnimChannel* channel, f32 weight, f32 seconds);
void animChannelSetWeightNow(sAnimChannel* channel, f32 weight);
void animStateInit(sAnimState* state, void* table, u32* flags, sAnimChannel* channel);
void animStateStartClip(sAnimState* state, int anim, f32* weight, f32 time);
void animStateStartTransition(sAnimState* state, int record, f32* weights, int keepPhase, f32 time);
void blendNodeCreateFreelists(u32 a, u32 b, u32 c, u32 d, u32 e);  // pool sizes from the sizes
void blendNodeDestroyFreelists();
}

#endif
