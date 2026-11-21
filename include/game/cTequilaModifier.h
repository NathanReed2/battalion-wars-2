// The Tequila node "Modifier" (short name "MOD", type 3).
#ifndef GAME_CTEQUILAMODIFIER_H
#define GAME_CTEQUILAMODIFIER_H

#include "game/cTequilaNode.h"

class cTequilaModifier : public cTequilaNode {
public:
    cTequilaModifier();
    virtual int getType() { return 3; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}
    virtual void modifyParticle(sTequilaParticle*);

    // members
};

#endif
