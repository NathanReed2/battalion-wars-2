// The Tequila node "Simple Sprite" (short name "SPR", type 1). The members are named after the parameter names of the
// tags the node reads and writes.
#ifndef GAME_CTEQUILASIMPLESPRITE_H
#define GAME_CTEQUILASIMPLESPRITE_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

extern "C" void tequilaSpriteSetFrameCorners(class cTequilaSimpleSprite*, int, int);       // called with mTextureNumber and mTextureSize once the file is read
extern "C" void tequilaFoldParticleIntoBox(class cTequilaSimpleSprite*, sTequilaParticle*);

class cTequilaSimpleSprite : public cTequilaNode {
public:
    cTequilaSimpleSprite();
    virtual ~cTequilaSimpleSprite() {
        if (mpXImpulse) {
            tequilaFree(mpXImpulse);
        }
        if (mpYImpulse) {
            tequilaFree(mpYImpulse);
        }
    }
    virtual int getType() { return 1; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*);
    virtual void cullParticle(sTequilaParticle*);
    virtual f32 getVelocityYChange(sTequilaParticle*);
    virtual void convertFromVersion1();
    virtual sTequilaNodeList* getNodeList() { return mpTexture; }
    virtual void updateParticles();
    virtual void drawParticles(int);

    // members
  sTequilaParam mRadius;
  sTequilaParam mTexUGenMin;
    sTequilaParam mTexUGenMax;
    sTequilaParam mTexVGenMin;
    sTequilaParam mTexVGenMax;
  f32 mfFinalRadius;
  f32 mfGravityScalar;
  sTequilaNodeList* mpTexture;
  s32 mLife;
  f32 mfLifePct;
  s32 mBounce;
  s32 mFadeCol;
  cTequilaNode* mpModifier;
  cTequilaNode* mpColourRange;
  s32 mBlendMode;
  s32 mTextureNumber;
  s32 mAxisAligned;  // 1 and 2 swap places
  f32 mfVelocityDamp;
  sTequilaParam mLengthParam;
  s32 m2D;
  s32 mPositionFromBottom;
  s32 mAnimType;
  s32 mEndFrame;
  s32 mTextureSize;
  f32 mfAnimSpeed;
  s32 mRandomStartFrame;
  sTequilaParam mRotation;    // its mpNode is the node removeReferenceTo forgets
  f32 mUMin;
  f32 mVMin;
  f32 mUMax;
  f32 mVMax;
  f32 mfLODBias;
    s32 mFadeLargeParticles;
  f32 mLength;                // the length of the effect
  f32 mfWrappingBoxAlphaBand;
  sTequilaParam* mpXImpulse;
    sTequilaParam* mpYImpulse;
  u8 pad_1C0[0x8];
};

#endif
