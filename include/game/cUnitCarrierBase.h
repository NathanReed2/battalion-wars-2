// Reflected class.
// The type data of units that carry others: ten seats and the burning values.
#ifndef GAME_CUNITCARRIERBASE_H
#define GAME_CUNITCARRIERBASE_H

#include "game/cUnitBase.h"

class cObjectCreateArgs;
class cTypeList;

class cSeatBase;

class cUnitCarrierBase : public cUnitBase {
public:
    REFLECT_DECLARE(cUnitCarrierBase)
    REFLECT_DECLARE_SUPER(cUnitCarrierBase)

    cUnitCarrierBase();
#ifdef CAIRVEHICLE_COPIES_LATE
    virtual ~cUnitCarrierBase();
#endif
    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;
    virtual void onLevelLoaded();

  cSeatBase* mSeatData[10];           // 0 after construction
  u8 mCatchFireHealth;
  u8 pad_279[0x3];
  f32 mBurnToDeathTime;
  u32 mSeatDataCount;                        // 0 after construction; not a registered property
  u8 pad_284[0x4];
};

#endif
