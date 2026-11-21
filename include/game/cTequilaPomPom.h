// The Tequila node "PomPom" (short name "?", type 15).
#ifndef GAME_CTEQUILAPOMPOM_H
#define GAME_CTEQUILAPOMPOM_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaPomPom : public cTequilaNode {
public:
    cTequilaPomPom();
    virtual ~cTequilaPomPom() {}
    virtual int getType() { return 15; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*);
    virtual void finishLoading();

    // members
  sTequilaParam mPomPomLen;
  sTequilaParam mPomPomRadius;
    cTequilaNode* mpPomPomSpawnPd;
    s32 mPomPomNumParticles;
    s32 mPomPomAxis;
    s32 mPomPomLife;
    cTequilaNode* mpPomPomColourRange;
};

#endif
