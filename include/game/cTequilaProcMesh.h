// The Tequila node "Proc. Mesh" (short name "PMESH", type 13).
#ifndef GAME_CTEQUILAPROCMESH_H
#define GAME_CTEQUILAPROCMESH_H

#include "game/cTequilaNode.h"
#include "game/sTequilaParam.h"

class cTequilaProcMesh : public cTequilaNode {
public:
    cTequilaProcMesh();
    virtual ~cTequilaProcMesh() {}
    virtual int getType() { return 13; }
    virtual const char* getTypeName();
    virtual const char* getTypeShortName();
    virtual void removeReferenceTo(cTequilaNode*);
    virtual cTequilaNode* getReferencedNode(int);
    virtual int readProperties(sTequilaReader*);
    virtual void writeProperties(sTequilaWriter*);
    virtual void startParticle(sTequilaParticle*);
    virtual int updateParticle(sTequilaParticle*);
    virtual void drawParticle(sTequilaParticle*);
    virtual int getPointCount(sTequilaParticle*);
    virtual sTequilaNodeList* getNodeList() { return mpTexture; }

    // members
  s32 mType;
  s32 mLife;
  sTequilaNodeList* mpTexture;
  s32 mBlendMode;
  cTequilaNode* mpColourRange;      // property 0x12
  cTequilaNode* mpColourRange2;      // property 0x98
  sTequilaParam mTileU;
    sTequilaParam mTileV;
    sTequilaParam mScrollU;
    sTequilaParam mScrollV;
  s32 mCylinderNumPtsAxial;
  s32 mCylinderNumPtsRadial;
  sTequilaParam mCylinderRadius;
  sTequilaParam mCylinderRadius2;
  sTequilaParam mCylinderLength;
  s32 mCylinderCentre;
  s32 mSphereNumPtsAx;
  s32 mSphereNumPtsRad;
  s32 mSeed;
  sTequilaParam mSphereLatitudeStart;
  sTequilaParam mSphereLatitudeEnd;
  sTequilaParam mSphereLongitudeStart;
  sTequilaParam mSphereLongitudeEnd;
  sTequilaParam mSphereRadiusTime;
};

#endif
