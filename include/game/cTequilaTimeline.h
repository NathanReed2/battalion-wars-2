// The Tequila node "Timeline" (short name "TIME", type 6).
#ifndef GAME_CTEQUILATIMELINE_H
#define GAME_CTEQUILATIMELINE_H

#include "game/cTequilaNode.h"

struct sTequilaTimelineEntry {
    sTequilaTimelineEntry();                // mpNode 0, mTime -1, mTransmitFoR 1

  cTequilaNode* mpNode;
  s32 mTime;
  s32 mTransmitFoR;
};

class cTequilaTimeline : public cTequilaNode {
public:
    cTequilaTimeline();
    virtual int getType() { return 6; }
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
    virtual void finishLoading();

    // members
  s32 mCount;  // entries in use
  sTequilaTimelineEntry mEntries[10];
    s32 mRenderInReflection;
};

#endif
