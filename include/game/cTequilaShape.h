// The Tequila node "Shape".
#ifndef GAME_CTEQUILASHAPE_H
#define GAME_CTEQUILASHAPE_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaShape : public cTequilaNode {
public:
    cTequilaShape();
    virtual int getType() { return 7; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual void convertFromVersion1();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}
    virtual int getNumParticles() { return mNumParticles; }
    virtual void placeParticle(sTequilaParticle*, int, int, f32);

    // members
  s32 mType;
  s32 mRingAxis;
  s32 mHemisphere;
  s32 mNumParticles;
  sTequilaParam mRadius;
  s32 mHollow;
  f32 mfRandomSX;
    f32 mfRandomSY;
    f32 mfRandomSZ;
    sTequilaParam mPosX;
    sTequilaParam mPosY;
    sTequilaParam mPosZ;
};

#endif
