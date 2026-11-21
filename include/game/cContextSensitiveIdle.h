// Reflected class.
// One idle behaviour of a character (an animation played while it stands around) and the situation it fits: surface,
// health range, idle time, the actions the character may be in (eIdleActionStateFlags).
#ifndef GAME_CCONTEXTSENSITIVEIDLE_H
#define GAME_CCONTEXTSENSITIVEIDLE_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cAnimationResource;
class cNodeHierarchyResource;
class cUnitCarrier;

// The bits of mAllowedActionFlags.
enum {
    IDLE_INWATER = 0x1,
    IDLE_OUTOFWATER = 0x2,
    IDLE_ACTIONWAIT = 0x4,
    IDLE_ACTIONFOLLOW = 0x8,
    IDLE_ACTIONGUARD = 0x10,
    IDLE_ACTIONPOW = 0x20,
    IDLE_PLAYER = 0x40,
    IDLE_VEHICLEDRIVER = 0x100000,
    IDLE_VEHICLEPASSENGER = 0x200000,
    IDLE_VEHICLEGUNNER = 0x400000
};

// What the idle is matched against: the character's current situation.
struct sIdleContext {
  s8 mSurfaceType;
  u8 mHealthPercent;
  u8 mInWater;                     // 1 in water, 0 out of water
  u8 pad_03;
  int mAction;                     // the action state: 1 wait, 9 and 10 follow, 2 14 15 guard, 18 23 in a vehicle, 24 player
  u8 mIsPow;                      // non-zero: needs IDLE_ACTIONPOW
  s8 mSeat;                        // the character's seat in mpVehicle, 0: the driver
  cUnitCarrier* mpVehicle;
};

class cContextSensitiveIdle : public cEntity {
public:
    REFLECT_DECLARE(cContextSensitiveIdle)
    static cTypeList sBaseTypes;

    cContextSensitiveIdle();
    virtual ~cContextSensitiveIdle();
    bool matches(const sIdleContext* context, f32 idleTime);

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  cAnimationResource* mAnim;
  cNodeHierarchyResource* mIncidentalModel;
  f32 mMinIdleTime;
  f32 mMaxIdleTime;                                    // 0: no upper limit
  u8 mProbability;
  int mSurfaceType[4];                                 // -1: any
  u8 mMinHealthPercent;
  u8 mMaxHealthPercent;
  u32 mAllowedActionFlags;
};

#endif
