// The reader of a particle file (tequilaChainReadParticleFile; used by tequilaFile): it reads the file line by
// line and keeps where each node reference found in the file has to go until the nodes are all there.
#ifndef GAME_STEQUILAREADER_H
#define GAME_STEQUILAREADER_H

#include "game/gtypes.h"
#include "game/tequilaAlloc.h"

class cTequilaNode;
class cTequilaTextFile;

struct sTequilaReader {
    sTequilaReader(cTequilaTextFile*);
    static void* operator new(unsigned long size) { return tequilaDynamicAlloc(size); }
    static void operator delete(void* block) { tequilaDynamicFree(block); }
  cTequilaTextFile* mpFile;                // readLine is its second virtual
  int mFileState;                          // the file's first virtual (0)
  int mCount;                          // names read, waiting for their nodes
  cTequilaNode** mSlots[10000];        // cleared by tequilaReaderClearSlots; where each node reference goes
  char* mNames[10000];               // the names the slots wait for
};

#endif
