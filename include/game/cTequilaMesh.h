// The Tequila node "Mesh" (short name "MESH", type 11).
#ifndef GAME_CTEQUILAMESH_H
#define GAME_CTEQUILAMESH_H

#include "game/cTequilaNode.h"
#include "game/cTequilaModel.h"

class cTequilaMesh : public cTequilaNode {
public:
    cTequilaMesh();
    virtual ~cTequilaMesh();
    virtual int getType() { return 11; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*);

    // members
  cTequilaModel* mpMesh;
  s32 mGravity;
  s32 mLife;
  s32 mBounce;
  s32 mTransmitFoR;
  f32 mfAngularMomentum;
  s32 mAutoCentre;
  cTequilaNode* mpImpactSpawnee;
};

#endif
