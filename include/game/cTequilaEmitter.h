// The Tequila node "Emitter" (short name "EMIT", type 2).
#ifndef GAME_CTEQUILAEMITTER_H
#define GAME_CTEQUILAEMITTER_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaEmitter : public cTequilaNode {
public:
    cTequilaEmitter();
    virtual int getType() { return 2; }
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
    virtual void convertFromVersion1();

    // members
  sTequilaParam mEmitPerTurn;
  s32 mLife;
  cTequilaNode* mpParticleDescriptor;
  sTequilaParam mInitialVelocityX;
    sTequilaParam mInitialVelocityY;
    sTequilaParam mInitialVelocityZ;
    sTequilaParam mVelocityRandomness;
  s32 mTransmitLife;
  s32 mTransmitFoR;
  sTequilaParam mTransmitVelocity;
  s32 mInterpolatedEmission;
  sTequilaParam mTransmitFoRVelocity;    // its mpNode is the node removeReferenceTo forgets
  cTequilaNode* mpShape;
  s32 mPassNumParticles;
  sTequilaParam mOutwardVelocity;
  cTequilaNode* mpMover;
  f32 mfEmitPerMetre;
  s32 mSnapToWater;
};

#endif
