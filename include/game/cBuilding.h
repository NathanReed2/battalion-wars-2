// Reflected class: a building with fixed type data.
#ifndef GAME_CBUILDING_H
#define GAME_CBUILDING_H

#include "game/cBuildingImp.h"

class cBuilding : public cBuildingImp {
public:
    cBuilding();
    virtual ~cBuilding();

    // overrides of cBuildingImp's virtuals
    virtual void onLevelLoaded();
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual cUnitBase* getInfo();
    virtual int getUnitSortKey();                                          // (cBuildingImp's word is 0)
    virtual void revive(int);
    virtual cOrder* createDefaultOrder(int);
    virtual cUnitCarrierBase* getCarrierBase();
    virtual cBuildingImpBase* getBase() const;

    REFLECT_DECLARE(cBuilding)

    static int getPool();
    static void endCreate();
    static cReflect* create(const cObjectCreateArgs* args);

    static cTypeList sBaseTypes;

  cBuildingImpBase* mBase;                            // registered "mBase" (the type data of this building)
  u8 pad_614[4];
};

#endif
