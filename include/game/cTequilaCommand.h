// The Tequila node "Command" (short name "COM", type 14).
#ifndef GAME_CTEQUILACOMMAND_H
#define GAME_CTEQUILACOMMAND_H

#include "game/cTequilaNode.h"

class cTequilaCommand : public cTequilaNode {
public:
    cTequilaCommand();
    virtual int getType() { return 14; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*) {}

    // members
  char mText[0x100];
  s32 mLife;
  s32 mCommand;
};

#endif
