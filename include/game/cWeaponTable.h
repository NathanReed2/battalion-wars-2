// The weapons of a unit, one slot per weapon seat.
#ifndef GAME_CWEAPONTABLE_H
#define GAME_CWEAPONTABLE_H

#include "game/gtypes.h"
#include "game/sPlainVec4.h"
#include "game/net/cAttachedWeapon.h"

class cUnit;

class cAttachedWeapon;
struct sNetByteList;

class cOrderUnit;
class cReflect;
struct sTargetRef;
struct sActionData;
class cUnitObjectTable;

// What the slot's mount points at (seatHasMaster tests that the seat byte is not negative).
struct sWeaponSlotMount {
  u8 pad_00[0x26];
  s8 mSeat;
};

struct sWeaponSlot {
  cAttachedWeapon* mpWeapon;          // the attached object (unitSelectWeapon) of the seat
  sWeaponSlotMount* mpMount;
  union {
        int mTargetBits;                             // weaponTableFindFirstSlotTarget returns it
        cOrderUnit* mpTarget;                    // the target the slot's weapon aims at (unitAssignTargetToWeaponSlots stores it, weaponTableFireAtTargets fires at it)
    };
  f32 mTargetScore;                      // unitAssignTargetToWeaponSlots: the score of that target
  u32 mShotCount;                      // weaponTableFireAtTargets: shots counted
  u32 mHitCount;                      // counted up by weaponTableIncrementWeaponCounter; weaponTableFireAtTargets divides it by the shot count
  f32 mWaitUntil;                      // weaponSlotIsWaiting compares the game time with it
  u8 mbOpenForTarget;
  u8 pad_1D[3];
  sWeaponSlot* mpLinked;      // weaponTableLinkSlotsToSeats: the slot whose weapon sits in this mount's seat
  u8 mbReloadOverlayStarted;

    sWeaponSlot();
};

class cWeaponTable {
public:
    cWeaponTable(cOrderUnit* owner, int count);
    virtual ~cWeaponTable() { delete[] mpSlots; }
    virtual void updateTargeting();

  cOrderUnit* mpOwner;
  int mCount;
  sWeaponSlot* mpSlots;
  f32 mScanTimer;
  union {
        int mWeaponBits;
        cAttachedWeapon* mpWeapon;                 // the weapon an order uses
    };
  union {
        f32 mTargetTime;                             // compares the game time with it
        int mTargetBits;                         // cleared by the constructor
        cReflect* mpTarget;                     // the order's target
    };
  bool mbAnyTargetClass;                     // stored as !ground
  u8 pad_1D[3];
  int mUsed;                       // slots in use (weaponTableAddWeapon / weaponTableRemoveWeapon)
  u8 mbFiringAllowed;                       // weaponTableBlockAllFiring / weaponTableAllowAllFiring: 0 / 1
  u8 mbAimedThisFrame;
};

extern "C" {
bool weaponSlotIsWaiting(sWeaponSlot* slot);
int weaponTableAddWeapon(cWeaponTable* weapons, cAttachedWeapon* weapon, sWeaponSlotMount* mount);
void weaponTableLinkSlotsToSeats(cWeaponTable* weapons);
void weaponTableRemoveWeapon(cWeaponTable* weapons, cAttachedWeapon* weapon, sWeaponSlotMount* mount);
f32 weaponTableGetLongestRange(cWeaponTable* weapons);
int weaponTableIsWeaponSkippedForRange(cWeaponTable* weapons, cAttachedWeapon* weapon);       // the weapon cannot be used
int weaponTableHasFlagInMask(const cWeaponTable* weapons, sActionData* action, u32 mask);
void weaponTableScanForTargets(cWeaponTable* weapons, f32 weight);
void weaponTableFireAtTargets(cWeaponTable* weapons);
int unitAssignTargetToWeaponSlots(cOrderUnit* unit, cOrderUnit* target, f32 distanceSq);
int weaponTableCanWeaponHitTarget(cWeaponTable* weapons, cAttachedWeapon* weapon, cReflect* target);   // 0 when the weapon is in no slot
cAttachedWeapon* weaponTableSelectWeaponForTarget(cWeaponTable* weapons, cReflect* object);
cOrderUnit* weaponTableFindBestTarget(cWeaponTable* weapons, cUnitObjectTable* objects, sActionData* action, cAttachedWeapon** weapon, sTargetRef* target, bool a, bool b, sPlainVec4 origin);   // finds the target the weapon can fire at (objects: the unit's table of registered objects, unitGetObjectTable)
int weaponsCanAnyTurnToTarget(cWeaponTable* weapons, void* object);
int weaponsAreEffectiveAgainst(cWeaponTable* weapons, void* object);  // cWeaponTable: a weapon of the table is effective against it
void weaponTableIncrementWeaponCounter(cWeaponTable* weapons, int, cAttachedWeapon* weapon);  // cWeaponTable
void weaponTableWriteSlotTargetIds(cWeaponTable* weapons, sNetByteList* targets);
int weaponPlayerMayTarget(cWeaponTable*, cUnit* unit, cAttachedWeapon* weapon, cUnit* other);
}

#endif
