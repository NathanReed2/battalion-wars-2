// The Tequila node "Frame of Reference" (short name "FoR", type 12).
#ifndef GAME_CTEQUILAFRAMEOFREFERENCE_H
#define GAME_CTEQUILAFRAMEOFREFERENCE_H

#include "game/cTequilaNode.h"

class cTequilaFrameOfReference : public cTequilaNode {
public:
    cTequilaFrameOfReference();
    virtual int getType() { return 12; }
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
    virtual int releaseUserData(sTequilaParticle*);

    // members
  cTequilaNode* mpInitial;
  cTequilaNode* mpDeath;
  cTequilaNode* mpMover;
};

#endif
