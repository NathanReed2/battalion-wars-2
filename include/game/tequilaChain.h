// The functions of tequilaChain.cpp that other files call.
#ifndef GAME_TEQUILACHAIN_H
#define GAME_TEQUILACHAIN_H

#include "game/gtypes.h"

class cTequilaNode;
class cTequilaTextFile;
struct sTequilaNodeChain;

extern "C" {
cTequilaNode* tequilaChainCreateNode(sTequilaNodeChain* list, const char* name, int type, int);
int tequilaChainReadParticleFile(sTequilaNodeChain* list, cTequilaTextFile* file, int flag);
void tequilaChainInsertSorted(sTequilaNodeChain* list, cTequilaNode* node);
}

#endif
