// The animation library's channel and the blend of up to four channels;
// cTroopAnimationStateMachine keeps three channels and one blend as members.
#ifndef GAME_CANIMCHANNEL_H
#define GAME_CANIMCHANNEL_H

#include "game/gtypes.h"
#include "game/cBlendNode.h"

// What the animation library keeps for a channel.
struct sAnimState {
  int mStatus;
  void* mpTable;                       // animStateInit (cBlendNode) stores its arguments here, the first word is 1
  void* mpChannel;
  u32* mpFlags;
  u32 mClip;                          // the clip playing, -1 when the library's freelist ran full (animStateStartClip)
  void* mpNode;                        // its blend node
  u32 mNextClip;                          // the clip queued behind it and its node (animStatePromoteQueuedClip moves them up)
  void* mpNextNode;
  f32 mWeight;                          // the blend weight, animChannelSetWeightNow / animChannelStepWeightRamp (cBlendNode) ramp it to mTarget
  f32 mTarget;
  f32 mRate;                           // per second, 0 when there is nothing to ramp

    sAnimState()
        : mStatus(0), mpTable(0), mpChannel(0), mpFlags(0), mClip(0), mpNode(0), mNextClip(0), mpNextNode(0), mWeight(0.0f),
          mTarget(0.0f), mRate(0.0f) {}
    int getStatus();
};

// The channel of the blend: what the animation library plays a clip on.
class cAnimChannel : public cBlendSource {
public:
    cAnimChannel() : mpNode(0) {}       // inline in sAnimChannel's constructor
    virtual ~cAnimChannel();
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max);
    static void operator delete(void*);

    // mFlags: 0x10: rests at full weight, 0x20: delete when faded out, 0x40: drop the node (animBlendAdvanceChannels)
  cBlendNode* mpNode;
  sAnimState mState;                   // initialised by animStateInit
};

// One animation channel of the controller: the clip it plays, the
// clip queued behind it and the blend weight. The controller's mAnim / mNextAnim are the second channel's.
// Its destructor is the implicit one.
class sAnimChannel {
public:
    sAnimChannel();
    void init(void* table, void* set, int index, u32* flags);
    void clearNext();
    cBlendNode* getNode();                                    // mObject.mpNode

  cAnimChannel mObject;               // destroyed with flag -1 by the inline destructor
  sAnimState* mpState;                 // &mState
  int mAnim;                           // 0xA2 for none
  int mNextAnim;
  int mQueuedAnim;
  int mNextEntryIndex;
  int mQueuedEntryIndex;
  f32 mWeight;
  f32 mAnimTime;
  f32 mAnimLength;
  f32 mAnimSpeed;
};

// Up to four channels mixed: the clips mixed right now, up to 9 (id, time, weight) entries.
class cAnimBlend : public cBlendSource {
public:
    cAnimBlend();
    virtual ~cAnimBlend();
    virtual void getBlendEntries(u32* count, sBlendEntry* entries, u32 max);
    static void operator delete(void*);

  u32 mCount;
  u32 mIds[9];
  f32 mTimes[9];
  f32 mWeights[9];
  f32 mFractions[9];
  cAnimChannel* mpChannels[4];
};

#endif
