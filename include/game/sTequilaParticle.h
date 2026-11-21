// One particle of a Tequila node: the node keeps its particles in a list (prev / next)
// and calls its virtuals with the particle.
#ifndef GAME_STEQUILAPARTICLE_H
#define GAME_STEQUILAPARTICLE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cTequilaNode;
class cTequilaParticleList;
struct sTequilaFrame;

// The object's light colour as one word (cWorldObject::mLightColour); handed to the kind 11 nodes by value
struct sTequilaLight {
    union {
  u32 mColour;
        u8 mChannel[4];                  // red, green, blue, alpha; the mesh node stores them one by one
    };
};

struct sTequilaParticle {
  sTequilaParticle* mpPrev;
  sTequilaParticle* mpNext;
  sVector4 mRow[3];            // the identity at birth
  sVector4 mPosition;          // in the frame of mpFrame
  f32 mVelocityX;                  // the velocity x, y, z
  f32 mVelocityY;
  f32 mVelocityZ;
  f32 mVelocityW;                  // the velocity's fourth word, 0 at birth
  sTequilaFrame* mpFrame;      // the matrix the position is relative to, or 0
  cTequilaNode* mpOwner;       // the node whose list holds the particle
  sTequilaParticle* mpParent; // set by cTequilaPomPom::updateParticle; its mBirthTime counts the children
  cTequilaParticleList* mpChildList;       // made when first needed
  sTequilaParticle* mpListHolder;   // the particle whose list holds this one
  f32 mTimeLeft;                  // 0 by default; the sprite's time-like value
  u32 mbFinished;                  // finished results, ORed in
  s32 mSortChildren;                  // nonzero: the list at mpQuadtreeCell is sorted before it is walked
  sTequilaParticle* mpNextActive;   // the system's running list
  sTequilaParticle* mpPrevActive;   // the running list backwards
  u8 pad_80[4];
  f32 mRadius;
  f32 mAnimFrame;
  f32 mSortKey;                  // the sort key of the lists
  s16 mHeadIndex;                  // cleared at birth
  s16 mStep;
  s32 mCount;
  f32 mRandom;                  // a random number in [0, 1) at birth
  f32 mParentPhase;                  // cleared at birth
  void* mpUserData;           // the frame-of-reference node keeps a cHandleBase here, the trail node its segments
  sTequilaParticle* mpLinked;  // the particle a node of kind 12 refers to (tequilaAreChildrenFinished walks it like a child)
  f32 mBirthTime;
  u8 pad_AC[0x4];
  sVector4 mSpriteCentre;             // the sprite's centre: moved by half the right axis for the stretched mode
  sVector4 mSpriteRight;             // the sprite's two half axes: set by the sprite's orientation mode;
  sVector4 mSpriteUp;             // the particle fades by their length over its distance
  f32 mSpriteU0;
  f32 mSpriteV0;
  f32 mSpriteU1;
  f32 mSpriteV1;
  sTequilaLight mLight;       // tequilaParticleSetLightIfKind11 stores the object's light colour here (kind 11 nodes)
  f32 mSpriteSize;                 // the stretched sprite's axis is divided by it
};

extern "C" sTequilaParticle* __dt__16sTequilaParticleFv(sTequilaParticle* self, int deleteFlag);    // the destructor with the delete flag

#endif
