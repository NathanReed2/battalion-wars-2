// A building that changes its type data with its army.
#ifndef GAME_CMORPHINGBUILDING_H
#define GAME_CMORPHINGBUILDING_H

#include "game/cBuildingImp.h"

class cMorphingBuilding : public cBuildingImp {
public:
    cMorphingBuilding();
    virtual ~cMorphingBuilding();

    // overrides of cBuildingImp's virtuals
    virtual void onLevelLoaded();
    virtual int onUpdate();
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual cUnitBase* getInfo();
    virtual int getUnitSortKey();
    virtual void revive(int);
    virtual cOrder* createDefaultOrder(int);
    virtual cUnitCarrierBase* getCarrierBase();
    virtual cBuildingImpBase* getBase() const;

    REFLECT_DECLARE(cMorphingBuilding)

    void setArmy(int army, int animate);
    void changeBase(cBuildingImpBase* base, int animate);
    void startMorph();
    void finishMorph();
    void applyBase();

    static int getPool();
    static void endCreate();
    static cReflect* create(const cObjectCreateArgs* args);

    static cTypeList sBaseTypes;

  cBuildingImpBase* mBase;                            // the current type data (getBase, getInfo)
  s32 mAllegiance;                                    // eArmy
  s32 mState;
  f32 mTimer;
  cBuildingImpBase* mNextBase;
  cBuildingImpBase* mBaseWF;                          // the type data for each army, mBaseWF .. mBaseAG
  cBuildingImpBase* mBaseXY;
  cBuildingImpBase* mBaseTT;
  cBuildingImpBase* mBaseSE;
  cBuildingImpBase* mBaseUW;
  cBuildingImpBase* mBaseNeutral;
  cBuildingImpBase* mBaseAG;
};

#endif
