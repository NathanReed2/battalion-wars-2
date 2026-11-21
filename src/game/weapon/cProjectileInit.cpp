// sProjectileBase's reflection and cProjectile's descriptor: the static initialiser.
#include "game/cUnit.h"
#include "game/net/cGame.h"
#include "game/net/cProjectileDodgeMessage.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cPlayerController.h"
#include "game/sProjectileBase.h"
#include "game/sProjectileScanResult.h"
#include "game/cGroundProbe.h"
#include "game/ReflectObject.h"
#include "game/cProjectile.h"
#include "game/cEnumPropertyDef.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSInt16PropertyDef.h"
#include "game/cFlagValue.h"
#include "game/cFlagsDescriptor.h"

// a global constant only cProjectileInit reads (its guided shot's climb wobble)
extern const f32 kGuidedClimbWobble = 17.5f;

f32 kFlameGlanceSpeedDivisor = 1.0f;                                    // the flame's glancing speed divisor, read by cProjectileInit

// ---- static initialiser: the flags type, the class's name, type list, descriptor, "Default" group and
// property definitions of sProjectileBase, then the descriptor of cProjectile ----
// The registrars are split in three: see below.

#define FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sProjectileFlags("eProjectileFlag",
    FLAG("sProjectileBase::BULLETFLAG_GUIDED", sProjectileBase::BULLETFLAG_GUIDED)
    | FLAG("sProjectileBase::BULLETFLAG_SMOKETRAIL", sProjectileBase::BULLETFLAG_SMOKETRAIL)
    | FLAG("sProjectileBase::BULLETFLAG_FALLATENDOFLIFE", sProjectileBase::BULLETFLAG_FALLATENDOFLIFE)
    | FLAG("sProjectileBase::BULLETFLAG_GROUNDIMPACTBURST", sProjectileBase::BULLETFLAG_GROUNDIMPACTBURST)
    | FLAG("sProjectileBase::BULLETFLAG_DOSHM", sProjectileBase::BULLETFLAG_DOSHM)
    | FLAG("sProjectileBase::BULLETFLAG_FLAMETHROWER", sProjectileBase::BULLETFLAG_FLAMETHROWER)
    | FLAG("sProjectileBase::BULLETFLAG_HEAT_DURING_FLIGHT", sProjectileBase::BULLETFLAG_HEAT_DURING_FLIGHT)
    | FLAG("sProjectileBase::BULLETFLAG_GROUNDEXPLOSION", sProjectileBase::BULLETFLAG_GROUNDEXPLOSION)
    | FLAG("sProjectileBase::BULLETFLAG_WATERIMPACTBURST", sProjectileBase::BULLETFLAG_WATERIMPACTBURST)
    | FLAG("sProjectileBase::BULLETFLAG_EXPLODEONMISS", sProjectileBase::BULLETFLAG_EXPLODEONMISS)
    | FLAG("sProjectileBase::BULLETFLAG_BOUNCE", sProjectileBase::BULLETFLAG_BOUNCE)
    | FLAG("sProjectileBase::BULLETFLAG_SHOTGUN_CONE", sProjectileBase::BULLETFLAG_SHOTGUN_CONE)
    | FLAG("sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY", sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY)
    | FLAG("sProjectileBase::BULLETFLAG_UNDERWATER", sProjectileBase::BULLETFLAG_UNDERWATER)
    | FLAG("sProjectileBase::BULLETFLAG_UNDERWATERTRAIL", sProjectileBase::BULLETFLAG_UNDERWATERTRAIL)
    | FLAG("sProjectileBase::BULLETFLAG_DEPTHTRIGGER", sProjectileBase::BULLETFLAG_DEPTHTRIGGER)
    | FLAG("sProjectileBase::BULLETFLAG_RUNNINGDEPTH", sProjectileBase::BULLETFLAG_RUNNINGDEPTH)
    | FLAG("sProjectileBase::BULLETFLAG_MELEEBLOCKABLE", sProjectileBase::BULLETFLAG_MELEEBLOCKABLE)
    | FLAG("sProjectileBase::BULLETFLAG_GUIDEDBOMB", sProjectileBase::BULLETFLAG_GUIDEDBOMB));

cFxString sProjectileBase::sClassName("sProjectileBase");
cTypeList sProjectileBase::sBaseTypes(cTypeLink("cProjectileSoundBase"));
cClassDescriptor sProjectileBase::sClass(cFxString("sProjectileBase"), cFxString("cBase"), sProjectileBase::create,
                                         &sProjectileBase::sBaseTypes, 0);
static cPropertyGroup sProjectileBaseGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &sProjectileBase::sClass);

// the member definitions of the property tables
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define SP_PROPERTY(DefClass, TypeName, Member, Count, ElemSize)     REFLECT_PROPERTY(DefClass, sProjectileBase, TypeName, Member, Count, ElemSize)

REFLECT_REGISTRAR(sProjectileBaseRegistrar, sProjectileBaseRegistrar0)

inline sProjectileBaseRegistrar::sProjectileBaseRegistrar() {
    SP_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mModel, 1, 4);
    SP_PROPERTY(cSUInt32PropertyDef, "sUInt32", mObjFlags, 1, 4);
    static cPropertyGroup sPhysicsGroup(cFxString("physics"), cFxStringBuf("Physics"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mAccel, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mThrustDelay, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mDrag, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mWaterDrag, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mRunningDepth, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mExplodeDepth, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mTurnSpeed, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeToMaxTurnSpeed, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxLifeTime, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mBounceFactor, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mFloatFactor, 1, 4);
    static cPropertyGroupEnd sPhysicsEnd;
    static cPropertyGroup sShmGroup(cFxString("SHM"), cFxStringBuf("set up simple harmonic motion, need to set Do SHM flag to use"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSVector4PropertyDef, "sVector4", mSHMVel, 1, 16);
    SP_PROPERTY(cSVector4PropertyDef, "sVector4", mSHMFactor, 1, 16);
    static cPropertyGroupEnd sShmEnd;
    static cPropertyGroup sCollisionGroup(cFxString("collision"), cFxStringBuf("Collision"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSUInt32PropertyDef, "sUInt32", mCollideWith, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mProximityFuseDistance, 1, 4);
    static cPropertyGroupEnd sCollisionEnd;
    static cPropertyGroup sDodgeGroup(cFxString("dodge_data"), cFxStringBuf("Data to control how units dodge out of way of this projectile type"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mDodgeChance, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeToSendIncomingMessage, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mReactionTime, 1, 4);
    SP_PROPERTY(cSUInt8PropertyDef, "sUInt8", mHeightBasedEvadeChance, 1, 1);
    static cPropertyGroupEnd sDodgeEnd;
}

// More registrars: the property definitions continue.
REFLECT_REGISTRAR_CLASS(sProjectileBaseRegistrar2)
struct sProjectileBaseRegistrar2Object : sProjectileBaseRegistrar2 {};
static sProjectileBaseRegistrar2Object sProjectileBaseRegistrar20;

inline sProjectileBaseRegistrar2::sProjectileBaseRegistrar2() {
    static cPropertyGroup sDamageGroup(cFxString("damage_array"), cFxStringBuf("Damage amount array"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cEnumPropertyDef, "eDamageType", mDamageType, 4, 4);
    SP_PROPERTY(cSInt16PropertyDef, "sInt16", mDamageAmount, 4, 2);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mUnderwaterDamageFactor, 1, 4);
    static cPropertyGroupEnd sDamageEnd;
    static cPropertyGroup sEffectsGroup(cFxString("effect_types"), cFxStringBuf("Effects"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cObjectPropertyDef, "cImpactTableBase", mImpactTable, 1, 4);
    SP_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mTequilaEffect, 1, 4);
    SP_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mTequilaWaterEffect, 1, 4);
    SP_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mHitNoDamageRicochetEffect, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;
    static cPropertyGroup sRicochetGroup(cFxString("Ricochet"), cFxStringBuf("Ricochet Effects"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mRicochetTequilaEffect, 1, 4);
    SP_PROPERTY(cObjectPropertyDef, "cSoundBase", mRicochetSoundBase, 1, 4);
    SP_PROPERTY(cObjectPropertyDef, "cSoundBase", mCoverRicochetSoundBase, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mRicochetChance, 1, 4);
    static cPropertyGroupEnd sRicochetEnd;
}

REFLECT_REGISTRAR_CLASS(sProjectileBaseRegistrar3)
struct sProjectileBaseRegistrar3Object : sProjectileBaseRegistrar3 {};
static sProjectileBaseRegistrar3Object sProjectileBaseRegistrar30;

inline sProjectileBaseRegistrar3::sProjectileBaseRegistrar3() {
    static cPropertyGroup sScatterGroup(cFxString("scatter"), cFxStringBuf("Scatter data"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSUInt8PropertyDef, "sUInt8", mScatterNum, 1, 1);
    SP_PROPERTY(cObjectPropertyDef, "sProjectileBase", mScatterType, 1, 4);
    static cPropertyGroupEnd sScatterEnd;
    static cPropertyGroup sSoundsGroup(cFxString("sounds"), cFxStringBuf("Sounds"), &sProjectileBase::sClass);
    SP_PROPERTY(cObjectPropertyDef, "cProjectileSoundBase", mpSoundBase, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxWarningDistance, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mMinWarningDistance, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeBetweenWarningsAtMinDistance, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mTimeBetweenWarningsAtMaxDistance, 1, 4);
    static cPropertyGroupEnd sSoundsEnd;
    static cPropertyGroup sJetGroup(cFxString("Jet"), cFxStringBuf("set up the jet, need to set Flame Thrower to use"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mJetStartScale, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mJetEndScale, 1, 4);
    static cPropertyGroupEnd sJetEnd;
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mBombDropDistance, 1, 4);
    static cPropertyGroup sBarrelRollGroup(cFxString("BarrelRoll"), cFxStringBuf("Barrel Roll Dodging for aircraft vs guided missiles"),
                                   &sProjectileBase::sClass);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mRollDodgeMax, 1, 4);
    SP_PROPERTY(cSFloatPropertyDef, "sFloat", mRollDodgeMin, 1, 4);
    static cPropertyGroupEnd sBarrelRollEnd;
}

cClassDescriptor cProjectile::sClass(cFxString("cProjectile"), cFxString("cWorldObject"), cProjectile::create,
                                     &cProjectile::sBaseTypes, 1);
cTypeList cProjectile::sBaseTypes(cTypeLink(0));
