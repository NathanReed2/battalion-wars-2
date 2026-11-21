// The animated model a world object keeps (cWorldObject::getModel). Partial: the members the buildings use.
#ifndef GAME_CANIMATEDMODEL_H
#define GAME_CANIMATEDMODEL_H

#include "game/gtypes.h"
#include "game/cNodeHierarchy.h"
#include "game/sVector4.h"
#include "game/sQuaternion.h"

class cAnimationResource;
class cNodeHierarchy;
class cSkydome;

struct sPointLight;
class cAnimatedModel;
class cJoint;

// A node of the model's tree.
struct cModelNode {
  cModelNode* mpNext;              // sibling
  cModelNode* mpChild;             // first child
  u8 pad_08[5];
  u8 mJointFlags;                  // bit 0: / clear the joint's bone matrices instead of placing them
  u8 mMuzzleIndex;                       // copies it into the shot message (cNetProjectileShotMessage)
  u8 pad_0F;
  void* mpPolynode;
  u8 pad_14[0x4];
  sVector4 mRight;
  sVector4 mUp;
  sVector4 mForward;               // copies it to the cover slot's direction
  sVector4 mPosition;              // and this to its position
  sQuaternion mRotation;           // the joint's local rotation
  sVector4 mLocalPosition;                 // cIncidental's node constructor sets it to gOrigin
  sVector4 mBindPosition;                  // capturePointFindFlagPosition takes the flag's place from it
  u8 pad_88[0x10];
  int mNodeId;                      // returns it
  u8 pad_9C[0xA2 - 0x9C];
  u8 mHasSprite;                   // modelNodeCollectSprite (cSurfaceVehicle): a node with a sprite
  u8 pad_A3;
  struct sNodeSpriteRef* mpSprite;
};

// What a node's sprite pointer points to: the sprite and two parts of it (modelNodeCollectSprite wants one of them set).
struct sNodeSpriteRef {
  struct sSprite* mpSprite;
  void* mpFirstPart;
  void* mpSecondPart;
};

// mFlags, per view v (the number of the local view being drawn, sLockedCache::getView): bit 31 says the per-view
// fields are in use, bit 30 - v that view v has one, and the two bits at 2 * v are its mode (0: the view does not see the model).
#define MODEL_PER_VIEW (1u << 31)
#define MODEL_VIEW_FIRST (1 << 30)            // an int: the shift by the view is arithmetic

struct cAnimatedModelBase {
  sVector4 mMatrix[4];             // the placement matrix: a world object copies its own here
  u8 pad_40[0xC];
  f32 mLocalRadius;                      // hands it to cDestroyableObject's fade object
  f32 mWorldEntry[3];              // the part the world takes the model out with (worldRemoveEntry, modelSetShapeFlags pass its address); its first three floats are a position, a sphere with mBoundingRadius
  f32 mBoundingRadius;                      // cBuildingImp adds half of it to the aim height
  u8 pad_60[0x4];
  void* mpQuadtreeCell;                   // its quadtree entry is refreshed when the shape flags are set
  u32 mFlags;                      // tested by the buildings' draw state; the per-view bits below
  u32 mShapeFlags;                 // the collision shape's flags (cPhysicsObject.h sCollisionShape::mFlags; collisionSegmentVsShape takes the ray test for bit 8); modelSetShapeFlags or-s 0x40000 for an object with a cover or link flag
  void* mpOwner;                   // stores its second argument
  cModelNode* mpNode;
  cModelNode* mpFirstJoint;        // the first joint of the tree that takes part
  cNodeHierarchy* mpResource;
  u8 mDetailLevelView0;                       // (cWorldObject::getLodLevel) reads it when the flags have 0xC, else uses 100
  u8 mDetailLevelView1;                       // and this one for 0x30; the smaller of the two is the answer
  u8 pad_82[0x2];
  s8 mDetailLevelBias;                       // -1 or 0
  u8 mVisibleFlags;                // or-s 0x10 when the frustum test passes
  u8 mVisibleCode;                 // and stores the test's result here
  u8 pad_87[0x01];
  sPointLight* mpLights[2];        // the two lights placed on the model
};

struct sModelAnim;
struct sModelPose;

// The base of cAnimatedModel (freelist "Object Instances").
// getAnimatedModel, hasAnimations, advanceAnimation and playAnimationAt return 0 here, playAnimation and queueAnimation are empty.
class cModelInstance : public cAnimatedModelBase {
public:
    static void* operator new(unsigned long);   // an "Object Instances" element
    cModelInstance(void* owner);                  // no node, no resource
    cModelInstance(const cNodeHierarchy* resource, void* owner, int flag);
    cModelInstance(const cJoint* node, void* owner);   // a copy of node's joint tree
    virtual ~cModelInstance();
    virtual void placeJoints();                       // places the joints against the model's matrix
    virtual cAnimatedModel* getAnimatedModel();            // (scriptBindings); the model that plays the animation
    virtual int hasAnimations();
    virtual sModelAnim* getModelAnim();                // returns 0 (cAnimatedModel returns its animation)
    virtual int advanceAnimation(f32 time);                // (cSurfaceVehicle)
    virtual void playAnimation(int animation, f32 time);   // (cAirVehicle), empty
    virtual void queueAnimation(int animation, f32 time);   // empty
    virtual int playAnimationAt(u16, int, f32, f32);      // (cDestroyableObject); starts the animation UseAnim at AnimPos (animation, unused, position, blend)

  f32 mAnimTime;
};

// The animated model (freelist "Object Anim Instances"). placeJoints and hasAnimations
// are the base's. The bodies are the extern "C" functions of cModelInstance.
class cAnimatedModel : public cModelInstance {
public:
    virtual ~cAnimatedModel();
    virtual cAnimatedModel* getAnimatedModel();            // returns this
    virtual sModelAnim* getModelAnim();                // returns mpAnim; reads the animation state of the model it returns
    virtual int advanceAnimation(f32 time);                // advances the model's time and moves the joints; returns event bits
    virtual void playAnimation(int animation, f32 time);   // starts the animation (DestroyablePlayAnim passes 0 as the blend)
    virtual void queueAnimation(int animation, f32 time);   // starts the animation with that blend (DestroyablePlayAnim's next animation passes 1.0)
    virtual int playAnimationAt(u16, int, f32, f32);      // starts the animation UseAnim at AnimPos (animation, unused, position, blend)

  f32 mClipOffset;                      // the model's time is mClipOffset - mWindowStart
  f32 mWindowStart;
  f32 mWindowEnd;
  f32 mQueuedWindowStart;
  f32 mQueuedWindowEnd;
  u16 mAnimationState;
  u16 mQueuedAnimIndex;
  f32 mBlendTime;
  u8 pad_B4[0x4];
  int mPlayState;
  sModelAnim* mpAnim;              // getModelAnim returns it
    sModelPose* mpPose;
    f32 mQueuedOffset;
    f32 mQueuedStartTime;
    int mPoseClipCount;                      // (state 5) hands these four on as its pose arguments: the clip count,
    int* mpPoseClipIndices;                     // the clip indices, the clip times
    f32* mpPoseClipTimes;
    f32* mpPoseClipWeights;                     // and the clip weights
    u8 pad_DC[0x4];
};

extern "C" void modelSetShapeFlags(cModelInstance* model, u32 flags);

extern "C" {
void animJointPoseBlendClips(sModelAnim* anim, u32 id, u32 count, const int* indices, const f32* times, const f32* weights, u32 first, u8* blockA, u8* blockB);
void animJointPoseBlendClipsSkipMissing(sModelAnim* anim, u32 id, u32 count, const int* indices, const f32* times, const f32* weights, u32 first, u8* blockA, u8* blockB);
void animJointPoseBlendTwoClips(sModelAnim* anim, u32 id, int a, int b, f32 x, f32 y, f32 z, u32 first, u8* blockA, u8* blockB);
void animJointPoseBlendTwoClipsKeepFirst(sModelAnim* anim, u32 id, int a, int b, f32 x, f32 y, f32 z, u32 first, u8* blockA, u8* blockB);
void clipRecordBuildNodeIndex(u8* record, cAnimationResource* anim, const cNodeHierarchy* nodes, int heap);
void drawQueueReset();
void gxStateResetFog();
void gxStateResetIndirect();
void gxCacheInvalidate();
void modelQueueDrawRecord(cAnimatedModel* model, int (*filter)(cJoint*, void*), void* data, int layer);
void objectSetSize(cSkydome* object, f32 size);
void objectUpdateSizeRatio(cSkydome* object);
void tevStageSetInputsForMode(int stage, int mode);
void* animatedModelAllocate(unsigned long);
void gxStateSetDefaults();
void gxSetTevIndirectTriple(int stage, int indStage, int matrix);
void* recordTableClear(void* object);
void modelDrawQueued(s8 layer);
void drawQueueAllocTables(int count);
cSkydome* modelFileLoad(const char* directory, const char* name);
cSkydome* objectCreateFromResource(void* model, int flag);
int objectAnimInstanceCreateFreelist(u32 count);
void modelPoseFirstThreeJointsFromClip(cAnimatedModel* model);
void modelPoseFwAnimJoints(cAnimatedModel* model, int flag);
void objectAnimInstanceDestroyFreelist();
}

#endif
