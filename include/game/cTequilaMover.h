// The Tequila node "Mover".
#ifndef GAME_CTEQUILAMOVER_H
#define GAME_CTEQUILAMOVER_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaMover : public cTequilaNode {
public:
    cTequilaMover();
    virtual int getType() { return 9; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void convertFromVersion1() {}
    virtual u32 getDrawFlags() { return 0; }
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}
    virtual void moveParticle(sTequilaParticle*, f32);

    // members
  sTequilaParam mGravityPC;
  sTequilaParam mMoverVelocityDamp;
    sTequilaParam mYaw;
    sTequilaParam mPitch;
    sTequilaParam mRoll;
  sTequilaParam mPosX;
  sTequilaParam mPosY;
  sTequilaParam mPosZ;
  s32 mOrientationActive;
  s32 mPosActive;
  s32 mOrientationAdd;
};

#endif
