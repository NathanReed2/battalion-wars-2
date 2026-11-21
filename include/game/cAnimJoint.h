#ifndef GAME_CANIMJOINT_H
#define GAME_CANIMJOINT_H

// The animated joints ("Anim Joints", "FW Anim Joints"), their pose keys and the model's pose records
// (cAnimJoint, cFWAnimJoint, cModelInstance, cAnimatedModel).
#include "game/cJoint.h"
#include "game/sVector4.h"
#include "game/sQuaternion.h"
#include "game/sKeyTrack.h"

class cAnimatedModel;

class cJoint;

// ---- the joint tree (named freelists "Joints", "Anim Joints", "FW Anim Joints") ----

// A key of the stream an animated joint plays. Flags: with the joint's mask (sJointPartA::mKeyMask), (flags & 5) of 1, 4 or 5
// interpolates the rotation, (flags & 0xA) of 2, 8 or 0xA the position.
struct sPoseKey {
  u32 mFlags;
  f32 mTime;
  u32 mTrackFlags;                          // bit 31 marks the last key of a track; a held key (mRest, mKey) takes the first key's word
  u8 pad_0C[4];
  sQuaternion mRotation;
  sVector4 mPosition;
};

// The parts of the animated joint "Anim Joints": two blocks behind the base joint.
struct sJointPartA {
    sJointPartA();
    ~sJointPartA();
    static void operator delete(void*) {}

  sQuaternion mRotation;               // the interpolated rotation, copied to the joint
  sVector4 mPosition;                  // the interpolated position, copied to the joint
  int mKeyMask;
  u8 pad_24[4];
  sPoseKey mRest;                      // the key that holds the pose the joint had when a track was started
  sPoseKey mKey;                       // the key held inside the joint
  sPoseKey* mpNextKey;                    // the key the cursor continues at after mKey
  sPoseKey* mpKeys[2];                 // the key before and the key after the time
  f32 mTimes[2];                       // their times
  u8 pad_9C[4];
  u8 mInterp[0x30];                    // the start of an sQuatInterp
};

struct sJointPartB {
    sJointPartB();
    ~sJointPartB();

  u8 pad_00[0x50];
  u32 mKeyIndices[2];
  u32 mKeyCounts[2];
};

class cAnimJoint : public cJoint {
public:
    cAnimJoint(sContactInfo* def);
    cAnimJoint(cJoint& other);
    virtual ~cAnimJoint();
    static void* operator new(unsigned long);
    static void operator delete(void*);

  sJointPartA mPartA;
  sJointPartB mPartB;
};

// "FW Anim Joints": a joint that follows the definition's two blocks.
class cFWAnimJoint : public cJoint {
public:
    cFWAnimJoint(sContactInfo* def);
    cFWAnimJoint(cJoint& other);
    virtual ~cFWAnimJoint();
    static void* operator new(unsigned long);
    static void operator delete(void*);

  u8* mpBlockA;
  u8* mpBlockB;
  u32 mId;
  u32 mKind;
};

// What a joint walk asks: a filter, the record of the body that has to be enabled (sContactInfo::mRecords) and a byte for the draw call.
struct sJointQuery {
  int (*mpFilter)(cJoint* joint, void* data);
  u32 mFlags;                         // the callers store 0
  void* mpData;
  u8 mRecord;
  u8 mLights;
};

// ---- the animated joints, the second pool ----

// A clip of a pose.
struct sPoseClip {
  u8 pad_00[0x44];
  f32 mLength;                         // used when mpTracks is not 0
  u32 mCount;                          // tracks
  sKeyTrack* mpTracks;
};

// A record of a pose.
struct sPoseRecord {
  sPoseClip* mpClip;
  s16* mpIndex;                        // by joint id: the clip's track that animates the joint
  u8 pad_08[0xC];
};

// The parts of an animated model that a joint reads (header cAnimatedModel.h).
struct sModelPose {
  u8 pad_00[0x04];
  sPoseRecord* mpRecords;              // each starts with a pointer to a clip
  u32 mType;                           // clip count: 1 one clip, 2 a pair, more the multi blend
  int mClipIndices;                          // start of the clip index array
  int mSecondClipIndex;
  u8 pad_14[0x1C];
  f32 mClipTimes;                          // start of the clip time array (times[i])
  f32 mSecondClipTime;
  u8 pad_38[0x44];
  f32 mClipWeights;                          // start of the clip weight array (weights[i - 1] for clip i)
};

struct sModelAnim {
  u32 mFirst;
  u8 pad_04[0x94];
  sModelPose* mpPose;
  u8 pad_9C[4];
  struct sJointPose* mpJoints;         // one per FW joint, by the joint's id
};

// The pose of one FW joint in an animation.
struct sJointPose {
  sMatrix mMatrix;                     // the joint's matrix: rotation rows, position row
  u8 mIdentity;                        // the rotation is the identity
  u8 pad_41[7];
};

// How long the clip of that number plays in a pose: 1 without a clip, 0 for one that is not timed.
static inline f32 poseClipLength(const sModelPose* pose, int count, u32 index) {
    if (index < (u32)count) {
        sPoseClip* clip = pose->mpRecords[index].mpClip;
        if (clip) {
            if (clip->mpTracks == 0) {
                return 0.0f;
            }
            return clip->mLength;
        }
    }
    return 1.0f;
}

extern "C" {
void animJointSeekTime(cAnimJoint* joint, f32 time, f32 offset);
void animJointStartTrack(cJoint* base, int index, f32 start, f32 time, f32 span);
int animJointCreateFreelist(u32 count);
void animJointDestroyFreelist();
void animJointStartCurrentModelTrack(cJoint* base, cAnimatedModel* __restrict model);
void animJointStartModelTrack(cJoint* base, cAnimatedModel* __restrict model);
}

#endif
