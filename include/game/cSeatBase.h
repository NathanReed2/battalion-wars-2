// A seat of a unit type (cUnitCarrierBase::mSeatData); the seat's weapon instance lives in the unit
// (sSeat::mpData).
#ifndef GAME_CSEATBASE_H
#define GAME_CSEATBASE_H

#include "game/cBase.h"

class cObjectCreateArgs;
class cTypeList;

class sWeaponBase;

class cSeatBase : public cBase {
public:
    REFLECT_DECLARE(cSeatBase)
    cSeatBase() : WeaponType(0), PlayerWeaponType(0), SeatFlags(0), DisplayType(3), MasterSeatIndex(-1) {}

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  sWeaponBase* WeaponType;             // default 0
  sWeaponBase* PlayerWeaponType;       // default 0
  u32 SeatFlags;                       // default 0
  s32 DisplayType;                     // eSeatDisplayType, default 3
  s8 MasterSeatIndex;                  // default -1
  u8 pad_25[0x3];
};

#endif
