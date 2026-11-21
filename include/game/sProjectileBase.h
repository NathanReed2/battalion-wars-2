// Reflected class. Names from the property registrations.
#ifndef GAME_SPROJECTILEBASE_H
#define GAME_SPROJECTILEBASE_H

#include "game/cBase.h"
#include "game/sVector4.h"

class cNodeHierarchy;
class cImpactTableBase;
class cTequilaEffect;
class cSoundBase;
class cProjectileSoundBase;
struct cObjectCreateArgs;

class sProjectileBase : public cBase {
public:
    REFLECT_DECLARE(sProjectileBase)
    virtual ~sProjectileBase();                  // empty
    virtual void onLevelLoaded();                       // after loading: mDrag becomes 1 - mDrag * gFrameTime; mAccel and
                                                 // mTurnSpeed are multiplied by gFrameTime; mObjFlags gets 2 / 0x4000 for a Tequila effect / water effect; the thrust distance sums the
                                                 // speed over mThrustDelay..mMaxLifeTime (steps of gFrameTime); mRicochetChance times 0.01

    static cReflect* create(const cObjectCreateArgs* args);       // factory
    static int getPool();
    static void endCreate();                     // empty
    inline sProjectileBase();                    // the defaults below

    // eProjectileFlag: the strings of the flags type are "sProjectileBase::BULLETFLAG_..."
    enum {
        BULLETFLAG_GUIDED = 0x1,
        BULLETFLAG_SMOKETRAIL = 0x2,
        BULLETFLAG_FALLATENDOFLIFE = 0x4,
        BULLETFLAG_GROUNDIMPACTBURST = 0x8,
        BULLETFLAG_DOSHM = 0x10,
        BULLETFLAG_FLAMETHROWER = 0x20,
        BULLETFLAG_HEAT_DURING_FLIGHT = 0x40,
        BULLETFLAG_GROUNDEXPLOSION = 0x80,
        BULLETFLAG_WATERIMPACTBURST = 0x100,
        BULLETFLAG_EXPLODEONMISS = 0x200,
        BULLETFLAG_BOUNCE = 0x400,
        BULLETFLAG_SHOTGUN_CONE = 0x800,
        BULLETFLAG_BALLISTIC_TRAJECTORY = 0x1000,
        BULLETFLAG_UNDERWATER = 0x2000,
        BULLETFLAG_UNDERWATERTRAIL = 0x4000,
        BULLETFLAG_DEPTHTRIGGER = 0x8000,
        BULLETFLAG_RUNNINGDEPTH = 0x10000,
        BULLETFLAG_MELEEBLOCKABLE = 0x20000,
        BULLETFLAG_GUIDEDBOMB = 0x40000
    };

    static cTypeList sBaseTypes;

    // members, as registered
  cNodeHierarchy* mModel;
  f32 mAccel;
  f32 mThrustDelay;
  f32 mDrag;
  f32 mWaterDrag;
  f32 mRunningDepth;
  f32 mExplodeDepth;
  f32 mTurnSpeed;
  f32 mTimeToMaxTurnSpeed;
  f32 mMaxLifeTime;
  f32 mBounceFactor;
  sVector4 mSHMVel;
  sVector4 mSHMFactor;
  f32 mProximityFuseDistance;
  f32 mTimeToSendIncomingMessage;
  f32 mReactionTime;
  f32 mMaxWarningDistance;
  f32 mTimeBetweenWarningsAtMaxDistance;
  f32 mMinWarningDistance;
  f32 mTimeBetweenWarningsAtMinDistance;
  u32 mCollideWith;
  f32 mDodgeChance;
  u32 mObjFlags;
  s32 mDamageType[4];               // eDamageType
  s16 mDamageAmount[4];
  f32 mUnderwaterDamageFactor;
  cImpactTableBase* mImpactTable;
  cTequilaEffect* mTequilaEffect;
  cTequilaEffect* mTequilaWaterEffect;
  cTequilaEffect* mHitNoDamageRicochetEffect;
  u8 mScatterNum;
  sProjectileBase* mScatterType;
  f32 mJetStartScale;
  f32 mJetEndScale;
  cProjectileSoundBase* mpSoundBase;
  f32 mThrustDistance;                      // not registered; adds it to the reach of an accelerating bullet (mAccel > 0)
  cTequilaEffect* mRicochetTequilaEffect;
  cSoundBase* mRicochetSoundBase;
  cSoundBase* mCoverRicochetSoundBase;
  f32 mRicochetChance;
  f32 mBombDropDistance;
  f32 mFloatFactor;
  f32 mRollDodgeMax;
  f32 mRollDodgeMin;
  u8 mHeightBasedEvadeChance;
};

// The defaults
inline sProjectileBase::sProjectileBase()
    : mModel(0), mAccel(0.0f), mThrustDelay(0.0f), mDrag(1.0f), mWaterDrag(1.0f), mRunningDepth(0.0f), mExplodeDepth(1.0f),
      mTurnSpeed(0.0f), mTimeToMaxTurnSpeed(1.0f), mMaxLifeTime(1.0f), mBounceFactor(0.5f), mSHMVel(gOrigin),
      mSHMFactor(gOrigin), mProximityFuseDistance(0.0f), mTimeToSendIncomingMessage(1.0f), mReactionTime(0.0f),
      mMaxWarningDistance(50.0f), mTimeBetweenWarningsAtMaxDistance(0.2f), mMinWarningDistance(1.0f),
      mTimeBetweenWarningsAtMinDistance(0.05f), mCollideWith(0), mDodgeChance(0.0f), mObjFlags(0),
      mUnderwaterDamageFactor(1.0f), mImpactTable(0), mTequilaEffect(0), mTequilaWaterEffect(0),
      mHitNoDamageRicochetEffect(0), mScatterNum(0), mScatterType(0), mJetStartScale(1.0f), mJetEndScale(1.0f),
      mpSoundBase(0), mThrustDistance(0.0f), mRicochetTequilaEffect(0), mRicochetSoundBase(0), mCoverRicochetSoundBase(0),
      mRicochetChance(50.0f), mBombDropDistance(30.0f), mFloatFactor(0.0f), mRollDodgeMax(100.0f),
      mRollDodgeMin(0.0f), mHeightBasedEvadeChance(50) {
    for (int i = 0; i < 4; i++) {
        mDamageType[i] = 0;
        mDamageAmount[i] = 0;
    }
}

extern "C" {
bool bulletFallsAtEndOfLife(sProjectileBase* bullet);      // BULLETFLAG_FALLATENDOFLIFE with a life under 0.01 s
f32 bulletDamageFactor(sProjectileBase* bullet, int reversed, const s32* types, const f32* factors, int count, f32 defaultFactor);
int bulletHasDamageType(sProjectileBase* bullet, int type);  // one of the four damage types with a nonzero amount
}

#endif
