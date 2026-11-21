// The Tequila node "ColourRange" (short name "COL", type 5).
#ifndef GAME_CTEQUILACOLOURRANGE_H
#define GAME_CTEQUILACOLOURRANGE_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

// A colour key of the ColourRange: four channels (r, g, b, a), packed to bytes while none is driven by a node
struct sTequilaColourKey {
    sTequilaColourKey();                    // mUsed 0, mColour -1

  s32 mUsed;
  u32 mColour;
  sTequilaParam mRed;
  sTequilaParam mGreen;
  sTequilaParam mBlue;
  sTequilaParam mAlpha;
};

class cTequilaColourRange : public cTequilaNode {
public:
    cTequilaColourRange();
    virtual int getType() { return 5; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual u32 getDrawFlags() { return 0; }
    virtual void finishLoading();
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*) {}
    virtual void drawParticle(sTequilaParticle*) {}

    // members
  s32 mColourMode;                 // the mode: 1 the constant colour, 2 the first and last key, above 2 the three keys
  u32 mConstantColour;                 // the constant colour of mode 1
  s32 mUseEnd;                 // channels driven by nodes, first and last key
  s32 mUseTransition;                 // channels driven by nodes, three keys
  f32 mfTransitionPoint;                 // where the middle key (mKey2) lies in time
  sTequilaColourKey mKey0;       // three keys
  sTequilaColourKey mKey1;
  sTequilaColourKey mKey2;
};

#endif
