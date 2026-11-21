// The Tequila node "Selector".
#ifndef GAME_CTEQUILASELECTOR_H
#define GAME_CTEQUILASELECTOR_H

#include "game/cTequilaNode.h"

class cTequilaSelector : public cTequilaNode {
public:
    cTequilaSelector();
    virtual int getType() { return 4; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual u32 getDrawFlags();
    virtual void setMode(int);
    virtual void markRenderInReflection();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}
    virtual cTequilaNode* pickChild();

    // members
  cTequilaNode* mpChildren[4];
  s32 mChildWeights[4];
};

#endif
