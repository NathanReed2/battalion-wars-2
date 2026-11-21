// The Tequila node "Trail" (short name "TRL", type 8).
#ifndef GAME_CTEQUILATRAIL_H
#define GAME_CTEQUILATRAIL_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaTrail : public cTequilaNode {
public:
    cTequilaTrail();
    virtual ~cTequilaTrail() {}
    virtual int getType() { return 8; }
    virtual sTequilaNodeList* getNodeList() { return mpTexture; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual u32 getDrawFlags();
    virtual void setMode(int);
    virtual void markRenderInReflection();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*);
    virtual void addPoint(sTequilaParticle*, const sVector4*, const sVector4*, f32);
    virtual void dropOldestPoint(sTequilaParticle*);
    virtual void stopParticle(sTequilaParticle*);
    virtual int getPointCount(sTequilaParticle*);

    // members
  sTequilaNodeList* mpTexture;
  s32 mBlendMode;
  s32 mNumPoints;
  f32 mfWidth;
  f32 mfStartWidth;
  cTequilaNode* mpColourRange;
  f32 mfWiggleFactor;
  f32 mfDisperseRate;
  s32 mGravity;
  s32 mLife;
  s32 mTaperStart;
  s32 mWidthWithLife;
  s32 mType;
  cTequilaNode* mpImpactSpawnee;
    s32 mTransmitFoR;
    s32 mFadePoint;
    s32 mUseSegmentLength;
    f32 mfSegmentLength;
    s32 mManualWiggleEnabled;
    sTequilaParam mWiggleLength;
    sTequilaParam mYawLength;
    s32 mFlat;
    s32 mFadeTail;
    s32 mTrailTile;
  s32 mXFrameNum;
  s32 mXFrameStart;
  s32 mXFrameCount;
  s32 mYFrameNum;
  s32 mYFrameStart;
  s32 mYFrameCount;
  f32 mfAnimSpeed;
  f32 mfUStart;
  f32 mfVStart;
  f32 mfUEnd;
  f32 mfVEnd;
  f32 mfInvYFrameNum;
};

#endif
