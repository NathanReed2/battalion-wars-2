// The particle engine behind cParticleInterface ("Particle Interface"): the definitions it loads from the ParticleSets folder (cTequilaNode
// and its leaf classes), the particles it runs and the lists between them.
#ifndef GAME_TEQUILA_H
#define GAME_TEQUILA_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/tequilaAlloc.h"
#include "game/cTequilaNode.h"
#include "game/sTequilaParticle.h"
#include "game/sTequilaFrame.h"

// A link of the circular list cTequilaParticleList (the list's own link is mEnd)
struct sTequilaLink {
  sTequilaLink* mpPrev;
  sTequilaLink* mpNext;
  sTequilaParticle* mpParticle;
};

// A 16-byte circular list of particles
class cTequilaParticleList {
public:
    cTequilaParticleList();
    ~cTequilaParticleList();
    static void* operator new(unsigned long size) { return tequilaDynamicAlloc(size); }     // the engine's dynamic allocation
  u32 mCount;
  sTequilaLink mEnd;                           // the link the walk stops at; mEnd.mpNext is the first
};

// The chain of definitions sorted by name, through cTequilaNode::mpNext
struct sTequilaNodeChain {
    ~sTequilaNodeChain() {}
  cTequilaNode* mpHead;
  int mCount;
};

// A list of definitions drawn together
struct sTequilaNodeList {
  char mName[0xC8];
  char mFileName[0xC8];                         // both hold "***DUMMY***" in the empty list
  sTequilaNodeList* mpNext;
  cTequilaNode* mpFirst;
  cTequilaNode* mpLast;
  cTequilaNode* mpIter;
  class cTequilaVertexBuffer* mpDevice;
  int mBufferLocked;
  int mBufferSize;
  int mVertexCount;
  int mPendingCount;
  class cTequilaTexture* mpTexture;
  int mBlendMode;
  int mbVisible;
};

// The particle system: the running particles, their free list and the five lists
class cTequilaParticleSystem;
struct sTequilaBlock;
class cTequilaParticleSystem {
public:
    cTequilaParticleSystem();
    ~cTequilaParticleSystem();
    void drawParticles();

  sTequilaParticle* mpActive;                  // particles running, through mpNextActive
  int mFrame;                                  // counted up by the interface each frame
  sTequilaParticle* mpFree;
  struct sTequilaBlock* mpBlocks;
  u32 mBlockCount;
  u32 mAllocatedCount;
  f32 mStep;                                   // the time step of the last update, 0..1
  int mFlag;
  f32 mTime;
  int mLive;                                   // the particles still running after the last update
  sVector4 mViewRight;                           // the view's right axis
  sVector4 mViewUp;
  int mCapacity;
  cTequilaParticleList mLists[5];
  int mDrawnCount;                                  // never read here
};

// A block of particles (a new[] array with a link)
struct sTequilaBlock {
  sTequilaParticle* mpInstances;
  sTequilaBlock* mpNext;
};

class cEffectHandle;
// The functions of the particle engine that other parts of it call
extern "C" {
void tequilaChainDeleteNodes(sTequilaNodeChain*);
int tequilaChainCountNodes(sTequilaNodeChain*);
cTequilaNode* tequilaChainFindNode(sTequilaNodeChain*, const char*);
cTequilaNode* tequilaChainGetFirstNode(sTequilaNodeChain*);
int tequilaChainLoadParticleFile(sTequilaNodeChain*, const char*, int);
void tequilaFreeSets();
int tequilaUpdateSystem(cTequilaParticleSystem*, f32, int);
sTequilaParticle* tequilaStartParticle(cTequilaParticleSystem*, cTequilaNode*, cEffectHandle*, const sVector4*, int, int, sTequilaParticle*);   // (system, definition, handle, position, a, force, parent)
void tequilaSortParticleLists(cTequilaParticleSystem*);
void tequilaParticleComputeWorldPosition(sTequilaParticle*, sVector4*);
sTequilaBlock* __ct__13sTequilaBlockFv(sTequilaBlock*);   // the block's constructor
sTequilaBlock* tequilaBlockFree(sTequilaBlock*, int);
void tequilaSystemInterpolateHandles(cTequilaParticleSystem*);
void tequilaRunNonMeshNodeParticles(cTequilaParticleSystem*);
void tequilaClearSystem(cTequilaParticleSystem*);
}
extern "C" {
void tequilaSortParticleList(cTequilaParticleList*);
int tequilaIsSecondLinkAbove(sTequilaLink*, sTequilaLink*);
int tequilaListAddParticle(cTequilaParticleList*, sTequilaParticle*);
void tequilaListRemoveParticle(cTequilaParticleList*, sTequilaParticle*);
void tequilaListClear(cTequilaParticleList*);
}
extern cTequilaParticleList gTequilaFreeParticleLinks;                           // the free links (cTequilaParticleList)
extern cTequilaParticleSystem gTequilaParticleSystem;
extern sTequilaNodeChain gTequilaNodeChain;

#endif
