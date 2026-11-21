// The Tequila node "Function" (short name "FN", type 10).
#ifndef GAME_CTEQUILAFUNCTION_H
#define GAME_CTEQUILAFUNCTION_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaFunction : public cTequilaNode {
public:
    cTequilaFunction();
    virtual int getType() { return 10; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}

    // members
  sTequilaParam mParamA;
  sTequilaParam mParamB;
    sTequilaParam mParamC;
    sTequilaParam mParamD;
    s32 mParamFunction;                 // the kind: 1 square, 2 exp, 3 sin, 4 cos, 5 reciprocal, 6 log, 7 random, 8 the particle's random number
    s32 mClip;                 // the wrap: 0 clamps to [-1, 1], 1 folds back and forth
};

#endif
